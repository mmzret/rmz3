#!/usr/bin/env -S deno run --allow-read --allow-write

import { Command } from '@cliffy/command';
import { Parser } from '@binary-parser';
import { BASE, CoordParser, ROM_PATH, toHex } from '../common/index.ts';

const ScriptEntityTemplate = new Parser().endianness('little')
  .uint8('kind')
  .uint8('variant')
  .uint8('unk_02')
  .uint8('unk_03')
  .nest('coord', { type: CoordParser })
  .uint32('flag');

/**
 * e.g. ./tools/dumper/script_entity.ts 0x08350b98 15 > tmp/result.txt
 *
 * // 0x08350b98
 * static const ScriptEntityTemplate Entity_08350b98 = {ENTITY_PLAYER, PLAYER_ZERO, {0, 0}, {PIXEL(352), PIXEL(768)}, DIR_RIGHT};
 *
 * ... (total 15 entries)
 */
const main = async () => {
  const { args } = await new Command()
    .name('script_entity.ts')
    .version('1.0.0')
    .description('src/stage/<stage>/script.c のために Entity_xxx をダンプするスクリプト')
    .argument('<start:string>', '開始アドレス')
    .argument('<length:number>', 'エントリ数')
    .usage('0x08350b98 15')
    .parse(Deno.args);

  const rom = Deno.readFileSync(ROM_PATH);
  const [start, len] = [Number(args[0]), Number(args[1])];
  const SIZE = 16;

  for (let i = 0; i < len; i++) {
    console.log('');
    const addr = start + (i * SIZE) - BASE;
    const result = ScriptEntityTemplate.parse(rom.slice(addr, addr + SIZE));

    const hexaddr = toHex(start + (i * SIZE), 8).toLowerCase();
    let kind: string;
    switch (result.kind) {
      case 0: {
        kind = 'ENTITY_PLAYER, PLAYER_ZERO';
        break;
      }
      case 2: {
        kind = `ENTITY_BOSS, ${result.variant}`;
        break;
      }
      case 6: {
        kind = `ENTITY_SOLID, ${(result.variant === 21) ? 'SOLID_ACTOR' : result.variant}`;
        break;
      }
      default: {
        kind = `${result.kind}, ${result.variant}`;
        break;
      }
    }
    const coord = `{PIXEL(${result.coord.x >> 8}), PIXEL(${result.coord.y >> 8})}`;
    const dir = result.flag === 0 ? 'DIR_LEFT' : result.flag === 1 ? 'DIR_RIGHT' : `0x${toHex(result.flag, 8)}`;
    console.log(`// 0x${hexaddr}`);
    console.log(`static const ScriptEntityTemplate Entity_${hexaddr} = {${kind}, {${result.unk_02}, ${result.unk_03}}, ${coord}, ${dir}};`);
  }
};

main();
