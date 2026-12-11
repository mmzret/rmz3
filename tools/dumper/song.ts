#!/usr/bin/env -S deno run --allow-read --allow-write --allow-run

import { Command } from '@cliffy/command';
import { BASE, ROM_PATH } from '../common/index.ts';

// ROM の曲データを, mid2agb で元のバイト列に戻せる .mid に変換するスクリプト
// 作った .mid は mid2agb に通して ROM とバイト比較し, 一致したものだけを書き出す
// mid2agb のオプション (-G, -P, -R, -V, -E, -N) と拍子は曲データから決める

const SONG_TABLE = 0x0810F810;
const SONG_COUNT = 336;
const MID2AGB = 'tools/mid2agb/mid2agb';
const SYM_PATH = 'rmz3.sym';

// m4a の W00..W96 と N01..N96 の長さ
const CLOCK = [
  ...Array.from({ length: 25 }, (_, i) => i),
  28, 30, 32, 36, 40, 42, 44, 48, 52, 54, 56, 60, 64, 66, 68, 72, 76, 78, 80, 84, 88, 90, 92, 96,
];

const rom = Deno.readFileSync(ROM_PATH);
const u8 = (a: number) => rom[a - BASE];
const u32 = (a: number) => (rom[a - BASE] | (rom[a - BASE + 1] << 8) | (rom[a - BASE + 2] << 16) | (rom[a - BASE + 3] << 24)) >>> 0;

class SongError extends Error {}

type Ev =
  | { t: number; k: 'voice' | 'vol' | 'pan' | 'bend' | 'bendr' | 'lfos' | 'lfodl' | 'mod' | 'modt' | 'tune' | 'prio' | 'tempo' | 'keysh'; v: number }
  | { t: number; k: 'xcmd'; sub: number; v: number }
  | { t: number; k: 'note'; key: number; vel: number; dur: number | null; gtp: number }
  | { t: number; k: 'eot'; key: number };

type Track = { events: Ev[]; end: number; loop: { start: number; end: number } | null; start: number; last: number };

type Song = { header: number; pri: number; rev: number; vg: number; tracks: Track[] };

const ARG1: Record<number, Ev['k']> = {
  0xBA: 'prio',
  0xBB: 'tempo',
  0xBC: 'keysh',
  0xBD: 'voice',
  0xBE: 'vol',
  0xBF: 'pan',
  0xC0: 'bend',
  0xC1: 'bendr',
  0xC2: 'lfos',
  0xC3: 'lfodl',
  0xC4: 'mod',
  0xC5: 'modt',
  0xC8: 'tune',
};

// m4a のトラックの読み方に沿って, 絶対時刻つきのイベント列にする (PATT は展開する)
const decodeTrack = (start: number): Track => {
  const events: Ev[] = [];
  const tickAt = new Map<number, number>();
  let pc = start;
  let t = 0;
  let running = 0;
  let key = 0;
  let vel = 0;
  let ret = -1;
  let loop: Track['loop'] = null;
  let last = start;

  for (let guard = 0; guard < 1_000_000; guard++) {
    if (ret < 0) tickAt.set(pc, t);
    let c = u8(pc);
    if (c < 0x80) {
      c = running;
    } else {
      pc++;
      if (c >= 0xBD) running = c;
    }
    last = Math.max(last, pc);

    if (c >= 0x80 && c <= 0xB0) {
      t += CLOCK[c - 0x80];
      continue;
    }
    if (c >= 0xCF) {
      const dur = c === 0xCF ? null : CLOCK[c - 0xCF];
      let gtp = 0;
      if (u8(pc) < 0x80) {
        key = u8(pc++);
        if (u8(pc) < 0x80) {
          vel = u8(pc++);
          if (u8(pc) < 0x80) gtp = u8(pc++);
        }
      }
      events.push({ t, k: 'note', key, vel, dur, gtp });
      last = Math.max(last, pc);
      continue;
    }
    switch (c) {
      case 0xB1:
        return { events, end: t, loop, start, last: Math.max(last, pc) };
      case 0xB2: {
        const target = u32(pc);
        pc += 4;
        const s = tickAt.get(target);
        if (s === undefined) throw new SongError(`GOTO の飛び先 ${target.toString(16)} がトラックの途中ではない`);
        if (loop) throw new SongError('GOTO が 2 つある');
        loop = { start: s, end: t };
        break;
      }
      case 0xB3:
        if (ret >= 0) throw new SongError('PATT の中の PATT');
        ret = pc + 4;
        pc = u32(pc);
        break;
      case 0xB4:
        if (ret >= 0) {
          pc = ret;
          ret = -1;
        }
        break;
      case 0xCD: {
        const sub = u8(pc++);
        const v = u8(pc++);
        events.push({ t, k: 'xcmd', sub, v });
        break;
      }
      case 0xCE:
        if (u8(pc) < 0x80) key = u8(pc++);
        events.push({ t, k: 'eot', key });
        break;
      default: {
        const k = ARG1[c];
        if (!k) throw new SongError(`未対応のコマンド 0x${c.toString(16)}`);
        events.push({ t, k, v: u8(pc++) } as Ev);
      }
    }
    last = Math.max(last, pc);
  }
  throw new SongError('FINE が見つからない');
};

const decodeSong = (header: number): Song => {
  const n = u8(header);
  const tracks: Track[] = [];
  for (let i = 0; i < n; i++) tracks.push(decodeTrack(u32(header + 8 + 4 * i)));
  return { header, pri: u8(header + 2), rev: u8(header + 3), vg: u32(header + 4), tracks };
};

// ---------------- MIDI ----------------

const vlq = (n: number): number[] => {
  const out = [n & 0x7F];
  n >>>= 7;
  while (n > 0) {
    out.unshift((n & 0x7F) | 0x80);
    n >>>= 7;
  }
  return out;
};

type MidiEv = { t: number; order: number; bytes: number[] };

const chunk = (evs: MidiEv[], end: number): number[] => {
  evs.sort((a, b) => a.t - b.t || a.order - b.order);
  const data: number[] = [];
  let now = 0;
  for (const e of evs) {
    data.push(...vlq(e.t - now), ...e.bytes);
    now = e.t;
  }
  data.push(...vlq(Math.max(end - now, 0)), 0xFF, 0x2F, 0x00);
  const len = data.length;
  return [0x4D, 0x54, 0x72, 0x6B, (len >>> 24) & 0xFF, (len >>> 16) & 0xFF, (len >>> 8) & 0xFF, len & 0xFF, ...data];
};

const text = (s: string) => [0xFF, 0x06, s.length, ...[...s].map((c) => c.charCodeAt(0))];

// 小節の長さが変わる所の一覧, mid2agb はここで区切った小節単位で PATT にまとめ, 待ちも小節の頭で分ける
type Grid = { t: number; len: number }[];
// hidden: トラックごとの, 小節の頭に置く出力に現れないコントローラ (番号, 値)
type Opts = { grid: Grid; mvl: number; hidden?: Map<number, [number, number]>[] };

// 小節の頭の時刻を並べる
const measureStarts = (grid: Grid, end: number): number[] => {
  const out: number[] = [];
  grid.forEach((g, i) => {
    const until = grid[i + 1]?.t ?? end;
    for (let t = g.t; t < until; t += g.len) out.push(t);
  });
  return out;
};

// mid2agb は出力に現れないコントローラも PATT にまとめるかの判定に数えるので, 元の曲が持っていたこの種のイベントを再現する
// 元の曲で同じパターンになっている小節には同じ値を, パターンでない小節にはほかと被らない値を置く
const hiddenEvents = (song: Song, grid: Grid): Map<number, [number, number]>[] => {
  let id = 0;
  return song.tracks.map((tr) => {
    const tickAt = new Map<number, number>();
    const calls = new Map<number, number>();
    let pc = tr.start;
    let t = 0;
    let running = 0;
    let ret = -1;
    for (let guard = 0; guard < 1_000_000; guard++) {
      if (ret < 0) tickAt.set(pc, t);
      let c = u8(pc);
      if (c < 0x80) {
        c = running;
      } else {
        pc++;
        if (c >= 0xBD) running = c;
      }
      if (c >= 0x80 && c <= 0xB0) {
        t += CLOCK[c - 0x80];
        continue;
      }
      if (c === 0xB1) break;
      if (c >= 0xCF) {
        if (u8(pc) < 0x80 && u8(++pc) < 0x80 && u8(++pc) < 0x80) pc++;
        continue;
      }
      if (c === 0xB3) {
        calls.set(t, u32(pc));
        ret = pc + 4;
        pc = u32(pc);
        continue;
      }
      if (c === 0xB4) {
        if (ret >= 0) {
          pc = ret;
          ret = -1;
        }
        continue;
      }
      pc += c === 0xB2 ? 4 : c === 0xCD ? 2 : c === 0xCE ? (u8(pc) < 0x80 ? 1 : 0) : 1;
    }
    const patternId = new Map<number, number>();
    const idOf = (target: number) => {
      if (!patternId.has(target)) patternId.set(target, id++);
      return patternId.get(target)!;
    };
    const defs = new Map<number, number>();
    for (const target of calls.values()) defs.set(tickAt.get(target)!, target);
    const out = new Map<number, [number, number]>();
    for (const m of measureStarts(grid, tr.end)) {
      const target = calls.get(m) ?? defs.get(m);
      const k = target !== undefined ? idOf(target) : id++;
      out.set(m, [0x50 + ((k >> 7) & 0xF), k & 0x7F]);
    }
    return out;
  });
};

// mid2agb は 拍子 nn/2^dd を 96 * nn / 2^dd の長さの小節にする
const timeSig = (len: number): [number, number] => {
  for (let dd = 2; dd < 16; dd++) {
    for (let nn = 1; nn < 256; nn++) {
      if (Math.floor((96 * nn) / (1 << dd)) === len) return [nn, dd];
    }
  }
  throw new SongError(`小節の長さ ${len} を拍子で表せない`);
};

// 待ちの長さを mid2agb の W00..W96 に切り捨てる
const floorClock = (d: number) => CLOCK.filter((c) => c <= d).pop()!;

// 小節の区切りが無いときに mid2agb が待ちをどう分けるか
const splitWait = (sum: number): number[] => {
  const out: number[] = [];
  while (sum > 96) {
    out.push(96);
    sum -= 96;
  }
  const head = floorClock(sum);
  out.push(head);
  if (sum > head) out.push(sum - head);
  return out;
};

// 曲データから小節の頭と分かる時刻を集め, 小節の並びを推定する
// 分かるのは PATT を呼んだ所, パターンの定義の頭, 区切りが無ければ 1 つにまとまるはずの待ちが分かれている所
const inferGrid = (song: Song): Grid => {
  const marks = new Set<number>([0]);
  for (const tr of song.tracks) {
    let pc = tr.start;
    let t = 0;
    let running = 0;
    let ret = -1;
    let waits: number[] = [];
    const tickAt = new Map<number, number>();
    const targets: number[] = [];
    const flush = () => {
      if (waits.length < 2) {
        waits = [];
        return;
      }
      // waits を splitWait の形の区間に分ける, 区間の数が一番少ない分け方を選ぶ
      const n = waits.length;
      const best: { cost: number; prev: number }[] = Array.from({ length: n + 1 }, () => ({ cost: Infinity, prev: -1 }));
      best[0].cost = 0;
      for (let j = 1; j <= n; j++) {
        for (let i = 0; i < j; i++) {
          const seg = waits.slice(i, j);
          const want = splitWait(seg.reduce((a, b) => a + b, 0));
          if (want.length === seg.length && want.every((w, k) => w === seg[k]) && best[i].cost + 1 < best[j].cost) best[j] = { cost: best[i].cost + 1, prev: i };
        }
      }
      if (best[n].cost !== Infinity) {
        let start = t - waits.reduce((a, b) => a + b, 0);
        const cuts: number[] = [];
        for (let j = n; j > 0; j = best[j].prev) cuts.push(best[j].prev);
        for (const i of cuts) if (i > 0) marks.add(start + waits.slice(0, i).reduce((a, b) => a + b, 0));
      }
      waits = [];
    };
    for (let guard = 0; guard < 1_000_000; guard++) {
      if (ret < 0) tickAt.set(pc, t);
      let c = u8(pc);
      if (c < 0x80) {
        c = running;
      } else {
        pc++;
        if (c >= 0xBD) running = c;
      }
      if (c >= 0x80 && c <= 0xB0) {
        waits.push(CLOCK[c - 0x80]);
        t += CLOCK[c - 0x80];
        continue;
      }
      flush();
      if (c === 0xB1) break;
      if (c >= 0xCF) {
        if (u8(pc) < 0x80 && u8(++pc) < 0x80 && u8(++pc) < 0x80) pc++;
        continue;
      }
      switch (c) {
        case 0xB2:
          pc += 4;
          break;
        case 0xB3:
          marks.add(t);
          targets.push(u32(pc));
          ret = pc + 4;
          pc = u32(pc);
          break;
        case 0xB4:
          if (ret >= 0) {
            pc = ret;
            ret = -1;
          }
          break;
        case 0xCD:
          pc += 2;
          break;
        case 0xCE:
          if (u8(pc) < 0x80) pc++;
          break;
        default:
          pc++;
      }
    }
    for (const target of targets) marks.add(tickAt.get(target)!);
  }

  // 分かっている区切りの間を, 直前と同じ長さか 96 で割り切れればその長さの小節で埋め, 割り切れなければ 1 小節とみなす
  const sorted = [...marks].sort((a, b) => a - b);
  const grid: Grid = [];
  let len = 96;
  for (let i = 0; i + 1 < sorted.length; i++) {
    const gap = sorted[i + 1] - sorted[i];
    const next = gap % len === 0 ? len : gap % 96 === 0 ? 96 : gap;
    if (next !== len || grid.length === 0) grid.push({ t: sorted[i], len: next });
    len = next;
  }
  if (grid.length === 0) grid.push({ t: 0, len: 96 });
  return grid;
};

const CC: Partial<Record<Ev['k'], number>> = { mod: 0x01, vol: 0x07, pan: 0x0A, bendr: 0x14, lfos: 0x15, modt: 0x16, tune: 0x18, lfodl: 0x1A, prio: 0x21 };

// mid2agb が足す先頭の VOL と KEYSH を取り除いたイベント列を返す
const stripPrologue = (tr: Track): { events: Ev[]; autoVol: number | null } => {
  const events = [...tr.events];
  let autoVol: number | null = null;
  if (events[0]?.k === 'vol' && events[0].t === 0 && events[1]?.k === 'keysh') {
    autoVol = events[0].v;
    events.shift();
  }
  const ks = events.shift();
  if (ks?.k !== 'keysh' || ks.v !== 0) throw new SongError('トラックが KEYSH 0 で始まらない');
  if (events.some((e) => e.k === 'keysh')) throw new SongError('途中に KEYSH がある');
  return { events, autoVol };
};

const buildMidi = (song: Song, opts: Opts): Uint8Array => {
  const tracks = song.tracks.map(stripPrologue);
  const seq: MidiEv[] = [];
  let seqEnd = 0;

  for (const g of opts.grid) {
    if (g.t === 0 && g.len === 96) continue;
    const [nn, dd] = timeSig(g.len);
    seq.push({ t: g.t, order: 0, bytes: [0xFF, 0x58, 0x04, nn, dd, 24, 8] });
    seqEnd = Math.max(seqEnd, g.t);
  }

  const loops = song.tracks.map((t) => t.loop);
  const loop = loops.find((l) => l);
  if (loop) {
    if (loops.some((l) => !l || l.start !== loop.start || l.end !== loop.end)) throw new SongError('トラックごとにループの位置が違う');
    seq.push({ t: loop.start, order: 1, bytes: text('[') });
    seq.push({ t: loop.end, order: 2, bytes: text(']') });
    seqEnd = loop.end;
  }

  const chunks: number[][] = [];
  tracks.forEach(({ events }, i) => {
    const ch = i;
    if (ch >= 16) throw new SongError('トラックが 16 を超える');
    const evs: MidiEv[] = [];
    const ties = new Map<number, number[]>();
    let order = 1;
    let hasNote = false;
    const push = (t: number, bytes: number[]) => evs.push({ t, order: order++, bytes });
    const off = (t: number, key: number) => evs.push({ t, order: 0, bytes: [0x80 | ch, key, 0] });

    for (const [t, [cc, v]] of opts.hidden?.[i] ?? []) push(t, [0xB0 | ch, cc, v]);
    order = 1000000;
    for (const e of events) {
      switch (e.k) {
        case 'note': {
          if (e.vel === 0) throw new SongError('ベロシティ 0 の音');
          hasNote = true;
          push(e.t, [0x90 | ch, e.key, e.vel]);
          if (e.dur === null) {
            ties.set(e.key, [...(ties.get(e.key) ?? []), e.t]);
          } else {
            off(e.t + e.dur + e.gtp, e.key);
          }
          break;
        }
        case 'eot': {
          const open = ties.get(e.key);
          if (!open?.length) throw new SongError('対応する TIE が無い EOT');
          open.shift();
          off(e.t, e.key);
          break;
        }
        case 'tempo':
          if (i !== 0) throw new SongError('最初のトラック以外に TEMPO がある');
          {
            const us = Math.round(60000000 / (e.v * 2));
            seq.push({ t: e.t, order: 3, bytes: [0xFF, 0x51, 0x03, (us >> 16) & 0xFF, (us >> 8) & 0xFF, us & 0xFF] });
            seqEnd = Math.max(seqEnd, e.t);
          }
          break;
        case 'voice':
          push(e.t, [0xC0 | ch, e.v]);
          break;
        case 'bend':
          push(e.t, [0xE0 | ch, 0, e.v]);
          break;
        case 'xcmd':
          if (e.sub !== 0x08 && e.sub !== 0x09) throw new SongError(`未対応の XCMD ${e.sub}`);
          push(e.t, [0xB0 | ch, 0x1E, e.sub]);
          push(e.t, [0xB0 | ch, 0x1D, e.v]);
          break;
        case 'vol': {
          // VOL は v * mvl / 127 で書かれる
          let v = 0;
          while (v <= 127 && Math.floor((v * opts.mvl) / 127) !== e.v) v++;
          if (v > 127) throw new SongError(`VOL ${e.v} をマスター音量 ${opts.mvl} で作れない`);
          push(e.t, [0xB0 | ch, 0x07, v]);
          break;
        }
        case 'keysh':
          break;
        default:
          push(e.t, [0xB0 | ch, CC[e.k]!, e.v]);
      }
    }
    if ([...ties.values()].some((v) => v.length)) throw new SongError('EOT の無い TIE');
    if (!hasNote) throw new SongError('音の無いトラック');
    const end = song.tracks[i].end;
    if (evs.some((e) => e.t > end)) throw new SongError('音が FINE より後まで鳴る');
    chunks.push(chunk(evs, end));
  });

  const minEnd = Math.min(...song.tracks.map((t) => t.end));
  if (seqEnd > minEnd) throw new SongError('TEMPO かループが一番短いトラックより後にある');
  const head = [0x4D, 0x54, 0x68, 0x64, 0, 0, 0, 6, 0, 1, 0, tracks.length + 1, 0, 24];
  return new Uint8Array([...head, ...chunk(seq, seqEnd), ...chunks.flat()]);
};

// ---------------- 確認 ----------------

const run = (cmd: string, args: string[]) => {
  const r = new Deno.Command(cmd, { args, stdout: 'piped', stderr: 'piped' }).outputSync();
  if (!r.success) throw new SongError(`${cmd} が失敗: ${new TextDecoder().decode(r.stderr).trim().split('\n')[0]}`);
};

const loadSymbols = (): Map<number, string> => {
  const map = new Map<number, string>();
  for (const line of Deno.readTextFileSync(SYM_PATH).split('\n')) {
    const [a, , name] = line.split(' ');
    if (name) map.set(parseInt(a, 16), name);
  }
  return map;
};

const symbols = loadSymbols();
const voicegroups = [...symbols].filter(([, n]) => /^voicegroup\d{3}$/.test(n));

const flagsOf = (song: Song, e: boolean, n: boolean, mvl: number): string[] => {
  const vg = voicegroups.find(([a]) => a === song.vg);
  if (!vg) throw new SongError(`voicegroup が見つからない ${song.vg.toString(16)}`);
  const f = [];
  if (e) f.push('-E');
  if (n) f.push('-N');
  f.push(`-G${vg[1].slice(10)}`);
  f.push(`-P${String(song.pri).padStart(3, '0')}`);
  if (song.rev) f.push(`-R${String(song.rev - 0x80).padStart(3, '0')}`);
  if (mvl !== 127) f.push(`-V${String(mvl).padStart(3, '0')}`);
  return f;
};

// mid2agb の出力をアセンブルして ROM の同じ場所に置き, 元のバイト列と比べる
const verify = (song: Song, name: string, mid: Uint8Array, flags: string[], dir: string): boolean => {
  const start = Math.min(...song.tracks.map((t) => t.start));
  const end = song.header + 8 + 4 * song.tracks.length;
  Deno.writeFileSync(`${dir}/${name}.mid`, mid);
  run(MID2AGB, [`${dir}/${name}.mid`, `${dir}/${name}.s`, ...flags]);
  run('arm-none-eabi-as', ['-mcpu=arm7tdmi', '-I', 'src/sound', '-o', `${dir}/${name}.o`, `${dir}/${name}.s`]);
  const defs = voicegroups.map(([a, n]) => `--defsym=${n}=0x${a.toString(16)}`);
  run('arm-none-eabi-ld', ['-e', '0', `--section-start=.rodata=0x${start.toString(16)}`, ...defs, '-o', `${dir}/${name}.elf`, `${dir}/${name}.o`]);
  run('arm-none-eabi-objcopy', ['-O', 'binary', '-j', '.rodata', `${dir}/${name}.elf`, `${dir}/${name}.bin`]);
  const built = Deno.readFileSync(`${dir}/${name}.bin`);
  if (built.length !== end - start) return false;
  return built.every((b, i) => b === rom[start - BASE + i]);
};



const convert = (index: number, dir: string): { name: string; ok: boolean; flags?: string[]; reason?: string } => {
  const header = u32(SONG_TABLE + 8 * index);
  const name = symbols.get(header) ?? `song_${index}`;
  try {
    if (u8(header) === 0) return { name, ok: false, reason: "トラックが無い (曲テーブルの空きを埋める 4 バイト)" };
    const song = decodeSong(header);
    const gtp = song.tracks.some((t) => t.events.some((e) => e.k === 'note' && e.gtp > 0));
    const autoVols = song.tracks.map((t) => stripPrologue(t).autoVol).filter((v) => v !== null);
    const mvl = autoVols[0] ?? 127;
    // 4/4 拍子, 推定した拍子, 推定した拍子に出力に現れないコントローラを足したもの, の順に試す
    const grid = inferGrid(song);
    const tries: [string, Grid, boolean][] = [['', [{ t: 0, len: 96 }], false], ['(拍子を推定)', grid, false], ['(拍子を推定, 隠れたイベントあり)', grid, true]];
    for (const [label, g, withHidden] of tries) {
      for (const n of [false, true]) {
        const mid = buildMidi(song, { grid: g, mvl, hidden: withHidden ? hiddenEvents(song, g) : undefined });
        const flags = flagsOf(song, gtp, n, mvl);
        if (verify(song, name, mid, flags, dir)) return { name, ok: true, flags: label ? [...flags, label] : flags };
      }
    }
    return { name, ok: false, reason: '一致しない' };
  } catch (e) {
    if (e instanceof SongError) return { name, ok: false, reason: e.message };
    throw e;
  }
};

const main = async () => {
  const { args, options } = await new Command()
    .name('song.ts')
    .description('ROM の曲データを mid2agb で戻せる .mid に変換する')
    .argument('[indices...:number]', '曲番号 (gSongTable の添字), 省略すると全曲')
    .option('-o, --out <dir:string>', '一致した .mid の出力先', { default: '' })
    .parse(Deno.args);

  const indices = (args as unknown[]).flat().length ? (args as unknown[]).flat() as number[] : Array.from({ length: SONG_COUNT }, (_, i) => i);
  const work = Deno.makeTempDirSync();
  const seen = new Set<number>();
  for (const i of indices) {
    const header = u32(SONG_TABLE + 8 * i);
    if (seen.has(header)) continue;
    seen.add(header);
    const r = convert(i, work);
    console.log([i, r.name, r.ok ? 'OK' : 'NG', r.ok ? r.flags!.join(' ') : r.reason].join('\t'));
    if (r.ok && options.out) Deno.copyFileSync(`${work}/${r.name}.mid`, `${options.out}/${r.name}.mid`);
  }
  Deno.removeSync(work, { recursive: true });
};

await main();
