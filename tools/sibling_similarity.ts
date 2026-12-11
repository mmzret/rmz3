#!/usr/bin/env -S deno run --allow-read --allow-run

// NON_MATCH (や NAKED) の関数ごとに, 命令の並びが似ている一致済みの関数 (兄弟) を探す
// 同じ作りの兄弟の C を写すと一致することが多いので, 関数名や grep では見つからない兄弟 (別の敵の同じ処理など) を原典の命令列から機械的に探すためのもの
// 原典は asm/func/<name>.inc, 一致済みの側は build/rmz3/src の .o を objdump して, 命令の種類の並び (bl は呼び出し先つき) だけで比べる
// 前提: make compare が通っていて build/rmz3/ の .o が新しいこと
// 出力は 1 関数 1 行の TSV (似ている度合い, 対象, 対象のファイル, 命令数, 兄弟, 兄弟のファイル, 命令数, 次点の兄弟), 似ている順
//
// 読み方の注意: レジスタは見ていないので 1.0 でも割り当てまで同じとは限らない, 意味も見ていないので 0.6 前後は役割の違う関数がたまたま似ているだけのことが多い

import { Command } from "@cliffy/command";

const BUILD = "build/rmz3";

// 命令名の書き方の違いを揃える, objdump は rsbs r0, r0, #0 を negs と書くなど .inc と書き方が違うものがある, 高位レジスタを使う mov / add と下位レジスタの movs / adds の違いも形の比較には要らないので同じ名前にする
const ALIAS: Record<string, string> = {
  mov: "movs", add: "adds", lsl: "lsls", lsr: "lsrs", asr: "asrs", sub: "subs", neg: "rsbs", negs: "rsbs",
  and: "ands", orr: "orrs", eor: "eors", mul: "muls", bic: "bics", mvn: "mvns",
};

type Level = "NON_MATCH" | "NAKED";

// dir の下を潜って ext で終わるファイルを全部集める
const walk = (dir: string, ext: string, out: string[] = []): string[] => {
  for (const e of Deno.readDirSync(dir)) {
    const p = `${dir}/${e.name}`;
    if (e.isDirectory) walk(p, ext, out);
    else if (p.endsWith(ext)) out.push(p);
  }
  return out;
};

// src/ の定義行から NON_MATCH / NAKED の関数と, それがあるファイルを集める (前方宣言は NON_MATCH / NAKED が付かないので数えない)
// ここに載らない関数は一致済み (MATCHING) とみなす
const collectLevels = () => {
  const levels = new Map<string, { level: Level; file: string }>();
  for (const f of walk("src", ".c")) {
    for (const line of Deno.readTextFileSync(f).split("\n")) {
      const m = line.match(/^(NON_MATCH|NAKED) [^(]*?\b(\w+)\(/);
      if (m) levels.set(m[2], { level: m[1] as Level, file: f });
    }
  }
  return levels;
};

// 関数の定義行の直上に続く // コメント (説明と残差メモ) をまとめて返す, --skip-noted で兄弟の名前がもう書かれているかを見るのに使う
const noteAbove = (file: string, name: string): string => {
  const lines = Deno.readTextFileSync(file).split("\n");
  const i = lines.findIndex((l) => new RegExp(`^(NON_MATCH|NAKED) [^(]*\\b${name}\\(`).test(l));
  const out: string[] = [];
  for (let j = i - 1; j >= 0 && lines[j].startsWith("//"); j--) out.push(lines[j]);
  return out.join("\n");
};

// 1 命令を比べるための 1 語にする, レジスタや即値は捨てて命令名だけ残す
// bl だけは呼び出し先を残す (どの関数を呼ぶかは形の大きな手がかりで, 呼び出し先が同じなら同じ処理である見込みが高い)
const normOp = (op: string, rest: string): string => {
  if (op === "bl") {
    // objdump は "bl 0 <Foo>", .inc は "bl Foo" と書く
    const t = rest.match(/<(\w+)/) ?? rest.match(/^\s*(\w+)/);
    return `bl:${t ? t[1] : "?"}`;
  }
  return ALIAS[op] ?? op;
};

// 原典の asm/func/<name>.inc から命令の並びを取る, .inc がない関数や逆アセンブルに失敗した .inc は null
const readInc = (name: string): string[] | null => {
  let text: string;
  try {
    text = Deno.readTextFileSync(`asm/func/${name}.inc`);
  } catch {
    return null;
  }
  if (/^\s*\.byte\b/m.test(text)) return null; // .byte が残っているのは逆アセンブルの失敗で, 命令の並びとして比べられない
  const ops: string[] = [];
  for (const line of text.split("\n")) {
    // 字下げされた行が命令, ラベル (行頭から書く) と .align / .4byte などの疑似命令は飛ばす
    const m = line.match(/^\s+([a-z]+)\b(.*)$/);
    if (!m || line.trim().startsWith(".")) continue;
    ops.push(normOp(m[1], m[2]));
  }
  return ops;
};

// build/rmz3/src の .o を全部逆アセンブルして, 関数ごとの命令の並びとその .c を取る (src/lib は libc などの写しなので外す)
// NON_MATCH / NAKED の関数は INCFUNC の原典がそのまま入っているので, ここで取れても一致済みの側には使わない (呼び出し側で外す)
const readObjects = () => {
  const funcs = new Map<string, { ops: string[]; file: string }>();
  for (const o of walk(`${BUILD}/src`, ".o")) {
    if (o.includes("/lib/")) continue;
    const out = new TextDecoder().decode(new Deno.Command("arm-none-eabi-objdump", { args: ["-d", o] }).outputSync().stdout);
    const file = o.replace(`${BUILD}/`, "").replace(/\.o$/, ".c");
    let cur: string[] | null = null; // 今読んでいる関数の命令の並び
    for (const line of out.split("\n")) {
      // "08001234 <Foo>:" の行で次の関数に移る
      const sym = line.match(/^[0-9a-f]+ <(\w+)>:/);
      if (sym) {
        // INCFUNC の .inc の中の分岐先ラベル (_080XXXXX) も objdump には関数の頭に見えるので, 新しい関数にせず直前の関数に続けて積む
        if (/^_[0-9A-F]{8}$/.test(sym[1]) && cur) continue;
        cur = [];
        funcs.set(sym[1], { ops: cur, file });
        continue;
      }
      // "    1234:	4a0b      	ldr	r2, [pc, #44]" の形の行が命令 (bl だけは 2 語の 32 ビット命令)
      const ins = line.match(/^\s+[0-9a-f]+:\s+[0-9a-f]{4}(?: [0-9a-f]{4})?\s+(\S+)(.*)$/);
      if (!ins || !cur) continue;
      if (ins[1] === ".word" || ins[1] === ".short") continue; // リテラルプールは命令ではない
      cur.push(normOp(ins[1].replace(/\.[nw]$/, ""), ins[2])); // beq.n / b.n の幅の印は .inc にないので落とす
    }
  }
  return funcs;
};

// 命令名ごとの出現回数, 並びを見ない大まかな「何をどれだけ使うか」の指紋で, 並びを比べる前の絞り込みに使う
const histogram = (v: string[]) => {
  const h = new Map<string, number>();
  for (const x of v) h.set(x, (h.get(x) ?? 0) + 1);
  return h;
};

// 出現回数をベクトルとみなしたコサイン類似度 (1 なら命令の使い方の割合が同じ)
const cosine = (a: Map<string, number>, b: Map<string, number>) => {
  let dot = 0, na = 0, nb = 0;
  for (const [k, x] of a) {
    dot += x * (b.get(k) ?? 0);
    na += x * x;
  }
  for (const x of b.values()) nb += x * x;
  return dot / Math.sqrt(na * nb);
};

// 命令の並びの似ている度合い (0〜1), Python の difflib.SequenceMatcher.ratio() と同じ Ratcliff/Obershelp で, 一致した要素数 M から 2M / (|a| + |b|)
// 一番長く連続して一致する区間を取り, その左右の残りで同じことを繰り返して一致した要素数を足していく
const ratio = (a: string[], b: string[]) => {
  // a[alo, ahi) と b[blo, bhi) の中で一致した要素数
  const matched = (alo: number, ahi: number, blo: number, bhi: number): number => {
    if (alo >= ahi || blo >= bhi) return 0;
    // 最長の連続一致を動的計画法で探す, prev.get(j) は a[i - 1] と b[j] で終わる連続一致の長さ
    let besti = alo, bestj = blo, bestk = 0;
    let prev = new Map<number, number>();
    for (let i = alo; i < ahi; i++) {
      const cur = new Map<number, number>();
      for (let j = blo; j < bhi; j++) {
        if (a[i] !== b[j]) continue;
        const k = (prev.get(j - 1) ?? 0) + 1;
        cur.set(j, k);
        if (k > bestk) {
          besti = i - k + 1;
          bestj = j - k + 1;
          bestk = k;
        }
      }
      prev = cur;
    }
    if (bestk === 0) return 0;
    // 見つけた区間の左側と右側を同じように調べて足す
    return bestk + matched(alo, besti, blo, bestj) + matched(besti + bestk, ahi, bestj + bestk, bhi);
  };
  return (2 * matched(0, a.length, 0, b.length)) / (a.length + b.length);
};

await new Command()
  .name("sibling_similarity")
  .description("NON_MATCH / NAKED の関数ごとに, 命令の並びが似ている一致済みの関数を探す")
  .option("--target <level:string>", "対象: nonmatch, naked, all", { default: "nonmatch" })
  .option("--top <n:number>", "出す行数 (0 なら全部)", { default: 60 })
  .option("--min <n:number>", "この命令数より短い関数は比べない", { default: 15 })
  .option("--candidates <n:number>", "命令の種類の分布で絞ったあと並びを比べる兄弟の数", { default: 20 })
  .option("--skip-noted", "残差メモに名前が書いてある兄弟を外す (もう参考にした組を除く)")
  .argument("[funcs...:string]", "対象の関数 (省略時は --target の全部)")
  .action((opts, ...names: string[]) => {
    const levels = collectLevels();
    const objs = readObjects();
    const want = (l: Level) => opts.target === "all" || (opts.target === "nonmatch" ? l === "NON_MATCH" : l === "NAKED");

    // 兄弟の候補 = 逆アセンブルできて NON_MATCH でも NAKED でもない関数, 短い関数はどれとも似てしまうので外す
    const matched: { name: string; ops: string[]; file: string; hist: Map<string, number> }[] = [];
    for (const [name, v] of objs) {
      if (levels.has(name) || v.ops.length < opts.min) continue;
      matched.push({ name, ops: v.ops, file: v.file, hist: histogram(v.ops) });
    }

    const targets = names.length > 0 ? names : [...levels].filter(([, v]) => want(v.level)).map(([n]) => n);
    const rows: { score: number; line: string }[] = [];
    for (const name of targets) {
      const info = levels.get(name);
      const ops = readInc(name);
      if (!info || !ops || ops.length < opts.min) continue;
      const note = opts.skipNoted ? noteAbove(info.file, name) : "";
      const h = histogram(ops);

      // 並びの比較 (ratio) は重いので, 安い条件で数千の一致済み関数から先に絞る
      //   1. 命令数が 0.8〜1.25 倍に収まる
      //   2. 命令の種類の分布が似ている (コサイン類似度 > 0.9) ものを, 近い順に --candidates 件まで
      // 残ったものだけ並びを比べて, 似ている順に並べる
      const cands = matched
        .filter((m) => m.ops.length / ops.length >= 0.8 && m.ops.length / ops.length <= 1.25)
        .filter((m) => !(opts.skipNoted && note.includes(m.name)))
        .map((m) => ({ m, c: cosine(h, m.hist) }))
        .filter((x) => x.c > 0.9)
        .sort((x, y) => y.c - x.c)
        .slice(0, opts.candidates)
        .map((x) => ({ m: x.m, r: ratio(ops, x.m.ops) }))
        .sort((x, y) => y.r - x.r);
      if (cands.length === 0) continue;

      // いちばん似ている兄弟を主に出し, 次点の 2 つも参考に添える (同じ形の兄弟が複数あるときは全部読むと手掛かりが増える)
      const [best, ...rest] = cands;
      const others = rest.slice(0, 2).map((x) => `${x.m.name} ${x.r.toFixed(2)}`).join(", ");
      rows.push({
        score: best.r,
        line: [best.r.toFixed(3), name, info.file, ops.length, best.m.name, best.m.file, best.m.ops.length, others].join("\t"),
      });
    }

    // 対象の関数どうしを, いちばん似ている兄弟の度合いで並べる
    rows.sort((a, b) => b.score - a.score);
    const shown = opts.top > 0 ? rows.slice(0, opts.top) : rows;
    console.log(shown.map((r) => r.line).join("\n"));
    console.error(`${rows.length} 関数に候補 (対象 ${targets.length}, 一致済み ${matched.length})`);
  })
  .parse(Deno.args);
