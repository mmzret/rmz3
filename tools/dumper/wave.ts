#!/usr/bin/env -S deno run --allow-read --allow-write --allow-run

import { Command } from '@cliffy/command';

// m4a の波形データ (WaveData のヘッダ + 符号付き 8bit のサンプル) を, wav2agb -b で元のバイト列に戻せる .wav に変換するスクリプト
// 作った .wav は wav2agb に通して元の .bin とバイト比較し, 一致したものだけを書き出す
//
// WaveData は ヘッダの size の後ろにもう 1 サンプル (ループ開始位置のサンプルの写し) を持ち, 4 バイト境界まで 0 で埋められている
// そこで .wav には size + 1 サンプルを入れ, ヘッダの size は wav2agb の agbl チャンクで, 周波数の値は agbp チャンクでそのまま渡す

const WAV2AGB = 'tools/wav2agb/wav2agb';
const LOOP = 0x4000;

const u16le = (n: number) => [n & 0xFF, (n >> 8) & 0xFF];
const u32le = (n: number) => [n & 0xFF, (n >> 8) & 0xFF, (n >> 16) & 0xFF, (n >>> 24) & 0xFF];
const riffChunk = (id: string, data: number[]) => [...[...id].map((c) => c.charCodeAt(0)), ...u32le(data.length), ...data, ...(data.length % 2 ? [0] : [])];

const toWav = (bin: Uint8Array): Uint8Array => {
  const view = new DataView(bin.buffer, bin.byteOffset, bin.byteLength);
  const status = view.getUint16(2, true);
  const pitch = view.getUint32(4, true);
  const loopStart = view.getUint32(8, true);
  const size = view.getUint32(12, true);
  if (view.getUint16(0, true) !== 0) throw new Error('圧縮された波形には対応していない');

  const count = size + 1;
  // wav の 8bit は符号なし
  const samples = [...bin.slice(16, 16 + count)].map((s) => (s + 128) & 0xFF);
  const rate = Math.round(pitch / 1024);

  const fmt = [...u16le(1), ...u16le(1), ...u32le(rate), ...u32le(rate), ...u16le(1), ...u16le(8)];
  const chunks = [...riffChunk('fmt ', fmt), ...riffChunk('data', samples)];
  if (status & LOOP) {
    // ループの終わりは最後のサンプルを含む位置で書く
    const smpl = [...u32le(0), ...u32le(0), ...u32le(Math.round(1e9 / rate)), ...u32le(60), ...u32le(0), ...u32le(0), ...u32le(0), ...u32le(1), ...u32le(0)];
    smpl.push(...u32le(0), ...u32le(0), ...u32le(loopStart), ...u32le(count - 1), ...u32le(0), ...u32le(0));
    chunks.push(...riffChunk('smpl', smpl));
  }
  chunks.push(...riffChunk('agbp', u32le(pitch)));
  chunks.push(...riffChunk('agbl', u32le(size)));
  return new Uint8Array([...riffChunk('RIFF', [...[...'WAVE'].map((c) => c.charCodeAt(0)), ...chunks])]);
};

const main = async () => {
  const { args } = await new Command()
    .name('wave.ts')
    .description('m4a の波形データの .bin を, wav2agb で戻せる .wav に変換する (同じ場所に書く)')
    .argument('<files...:string>', '波形データの .bin')
    .parse(Deno.args);

  const work = Deno.makeTempDirSync();
  let ng = 0;
  for (const path of (args as unknown[]).flat() as string[]) {
    const bin = Deno.readFileSync(path);
    const wav = toWav(bin);
    Deno.writeFileSync(`${work}/a.wav`, wav);
    const r = new Deno.Command(WAV2AGB, { args: ['-b', `${work}/a.wav`, `${work}/a.bin`], stderr: 'piped' }).outputSync();
    const built = r.success ? Deno.readFileSync(`${work}/a.bin`) : new Uint8Array();
    const ok = built.length === bin.length && built.every((b, i) => b === bin[i]);
    if (ok) {
      Deno.writeFileSync(path.replace(/\.bin$/, '.wav'), wav);
    } else {
      ng++;
      console.log(`NG\t${path}`);
    }
  }
  Deno.removeSync(work, { recursive: true });
  if (ng) Deno.exit(1);
};

await main();
