#!/usr/bin/env -S deno run --allow-read --allow-write

import { Command } from '@cliffy/command';
import { BASE, ROM_PATH } from '../common/index.ts';
import { basename, join } from '@std/path';
import { existsSync } from '@std/fs';
import { dumpMetasprite } from './sprite/metasprite.ts';
import { dumpAnimations } from './sprite/animations.ts';

const OBJECT_METASPRITE_TABLE = 0x085c0874; // gObjectMetaspriteTable
const OBJECT_ANIMATIONS_TABLE = 0x085d2d48; // gObjectAnimationsTable

const main = async () => {
  const { args, options } = await new Command()
    .name('sprite.ts')
    .version('1.0.0')
    .description('object sprite の metasprite.inc と animations.inc をダンプする')
    .argument('<id:number>', 'object sprite の id (OMxxx_)')
    .option('-o, --output <dir:string>', '出力先のディレクトリ, 省略すると標準出力に表示')
    .option('-n, --name <name:string>', 'ラベルに使う名前, 省略すると出力先のディレクトリ名')
    .usage('252 -o ./sprites/object/boss_human/volteel')
    .parse(Deno.args);

  const rom = Deno.readFileSync(ROM_PATH);
  const view = new DataView(rom.buffer);
  const id = Number(args[0]);
  const dir = options.output ?? '';
  if (dir !== '' && !existsSync(dir)) {
    console.error(`output dir not found: ${dir}`);
    Deno.exit(1);
  }
  const name = options.name ?? (dir !== '' ? basename(dir) : `${id}`);

  const metasprite = dumpMetasprite(rom, view.getUint32(OBJECT_METASPRITE_TABLE + (id * 4) - BASE, true), `gObjectMetasprite_${name}`, name);
  const animations = dumpAnimations(rom, view.getUint32(OBJECT_ANIMATIONS_TABLE + (id * 4) - BASE, true), `gObjectAnimations_${name}`, name);
  if (dir !== '') {
    Deno.writeTextFileSync(join(dir, 'metasprite.inc'), metasprite);
    Deno.writeTextFileSync(join(dir, 'animations.inc'), animations);
  } else {
    console.log(metasprite);
    console.log(animations);
  }
};

main();
