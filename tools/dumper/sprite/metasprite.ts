#!/usr/bin/env -S deno run --allow-read

import { Command } from '@cliffy/command';
import { BASE, ROM_PATH } from '../../common/index.ts';

const SIZE = 4; // Metasprite と Subsprite のサイズ

// asm/macros/sprite.inc の SPR_* (OAM の shape << 2 | size)
const SPRITE_SIZE = [
  'SPR_8x8',
  'SPR_16x16',
  'SPR_32x32',
  'SPR_64x64',
  'SPR_16x8',
  'SPR_32x8',
  'SPR_32x16',
  'SPR_64x32',
  'SPR_8x16',
  'SPR_8x32',
  'SPR_16x32',
  'SPR_32x64',
];

// 開始アドレス(start) のメタスプライトの表を, asm/macros/sprite.inc のマクロで書いた metasprite.inc の形で返す
// name はラベル (.L{name}_{i}) に使う
export const dumpMetasprite = (rom: Uint8Array, start: number, label: string, name: string): string => {
  const view = new DataView(rom.buffer);

  // Metasprite[] の後ろに Subsprite[] が続くので, 最初の Metasprite のオフセットが Metasprite[] のバイト数になる
  const length = view.getUint16(start - BASE, true) / SIZE;

  const headers: string[] = [`\tmetasprites ${label}`];
  const bodies: string[] = [];
  for (let i = 0; i < length; i++) {
    const hdr = start + (i * SIZE) - BASE;
    const ofs = view.getUint16(hdr, true);
    const count = view.getUint8(hdr + 2);
    const sheet = view.getUint8(hdr + 3);
    headers.push(`\tmetasprite .L${name}_${i}, count=${count}${sheet !== 0 ? `, sheet=${sheet}` : ''}`);

    bodies.push('', `.L${name}_${i}:`);
    for (let j = 0; j < count; j++) {
      const addr = start + ofs + (j * SIZE) - BASE;
      const attr = view.getUint16(addr, true);
      const x = view.getInt8(addr + 2);
      const y = view.getInt8(addr + 3);
      const flips = [(attr & 0x400) ? 'XFLIP' : '', (attr & 0x800) ? 'YFLIP' : ''].filter((f) => f !== '');
      const flip = flips.length > 0 ? `, ${flips.join('|')}` : '';
      bodies.push(`\tsubsprite ${SPRITE_SIZE[(attr >> 12) & 0xF]}${flip}, tile=${attr & 0x3ff}, x=${x}, y=${y}`);
    }
  }

  return [...headers, ...bodies].join('\n') + '\n';
};

const main = async () => {
  const { args, options } = await new Command()
    .name('metasprite.ts')
    .version('1.0.0')
    .description('開始アドレス(start) のメタスプライトの表を metasprite.inc の形で標準出力に表示')
    .argument('<start:string>', '開始アドレス')
    .option('-l, --label <label:string>', 'ラベル', { default: 'gMetasprite' })
    .option('-n, --name <name:string>', 'ローカルラベルに使う名前', { default: 'metasprite' })
    .usage('0x083a0ee0 -l gCharaMetasprite_zero_idle -n zero_idle')
    .parse(Deno.args);

  const rom = Deno.readFileSync(ROM_PATH);
  Deno.stdout.writeSync(new TextEncoder().encode(dumpMetasprite(rom, Number(args[0]), options.label, options.name)));
};

if (import.meta.main) main();
