#!/usr/bin/env -S deno run --allow-read

import { Command } from '@cliffy/command';
import { BASE, ROM_PATH } from '../../common/index.ts';

const AC_GOTO = 254;
const AC_TERMINATOR = 255;

// 開始アドレス(start) のアニメーションの表 (AnimCmd* の配列) を, asm/macros/anim.inc のマクロで書いた animations.inc の形で返す
// name はラベル (.L{name}_anim{i}) に使う
export const dumpAnimations = (rom: Uint8Array, start: number, label: string, name: string): string => {
  const view = new DataView(rom.buffer);

  // 表の直後に最初のアニメーションが続くので, 最初のポインタまでの距離が表の長さになる
  const length = (view.getUint32(start - BASE, true) - start) / 4;

  const pointers: string[] = [`\tanimations ${label}`];
  const bodies: string[] = [];
  for (let i = 0; i < length; i++) {
    pointers.push(`\t.4byte .L${name}_anim${i}`);
    bodies.push('', `.L${name}_anim${i}:`);

    let addr = view.getUint32(start + (i * 4) - BASE, true) - BASE;
    for (;;) {
      const param = view.getUint8(addr);
      const duration = view.getUint8(addr + 1);
      addr += 2;
      if (duration === AC_TERMINATOR) {
        bodies.push('\tac_end');
        break;
      }
      if (duration === AC_GOTO) {
        bodies.push(`\tac_goto ${param}`);
        break;
      }
      bodies.push(`\tac_frame idx=${param}, duration=${duration}`);
    }
  }

  return [...pointers, ...bodies, '', '\t.balign 4, 0'].join('\n') + '\n';
};

const main = async () => {
  const { args, options } = await new Command()
    .name('animations.ts')
    .version('1.0.0')
    .description('開始アドレス(start) のアニメーションの表を animations.inc の形で標準出力に表示')
    .argument('<start:string>', '開始アドレス')
    .option('-l, --label <label:string>', 'ラベル', { default: 'gAnimations' })
    .option('-n, --name <name:string>', 'ローカルラベルに使う名前', { default: 'animations' })
    .usage('0x083b5864 -l gCharaAnimations_zero_idle -n zero_idle')
    .parse(Deno.args);

  const rom = Deno.readFileSync(ROM_PATH);
  Deno.stdout.writeSync(new TextEncoder().encode(dumpAnimations(rom, Number(args[0]), options.label, options.name)));
};

if (import.meta.main) main();
