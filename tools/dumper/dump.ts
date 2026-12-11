#!/usr/bin/env -S deno run --allow-read

import { Command } from '@cliffy/command';
import { Parser } from '@binary-parser';
import { BASE, Rect, ROM_PATH, toHex } from '../common/index.ts';

// ロックマンゼロ3で使われる様々なデータ構造を、ダンプするためのスクリプト
// ビルドでは使わない
// ちょっとしたデータのダンプはここにまとめる

const Subcommands = {
  // e.g. ./tools/dumper/dump.ts pixel 0x0833ecec 4 -w=16 > result.txt
  //       -> "PIXEL(0), PIXEL(0), -PIXEL(16), PIXEL(16),"
  'pixel': new Command().name('pixel')
    .description(`開始アドレス(start) から 長さNだけ、PIXEL(xx) としてダンプします。`)
    .argument('<start_addr:string>', '開始アドレス')
    .argument('<length:number>', 'エントリ数 (ビット幅が32なら エントリ数 x 4 バイトがダンプされる)')
    .option('-w, --width=[n:number]', 'エントリのビット幅 (s32 か s16)', { default: 32 })
    .option('--columns=[n:number]', '1行あたりのエントリ数', { default: 4 })
    .option('--coord32', 'Coord[エントリ数] としてダンプする (-w は無視される)')
    .action((options, start_addr: string, length: number) => {
      const isCoord32 = !!options.coord32; // {PIXEL(x1), PIXEL(y1)}, {PIXEL(x2), PIXEL(y2)}, ...}  の形式でダンプするかどうか
      const w = isCoord32 ? 32 : Number(options.width);
      const columns = Number(options.columns || 4);
      const rom = Deno.readFileSync(ROM_PATH);
      const view = new DataView(rom.buffer);
      const start = Number(start_addr);
      const SIZE = w / 8;

      const getI16 = (addr: number) => view.getInt16(addr - BASE, true);
      const getI32 = (addr: number) => view.getInt32(addr - BASE, true);

      if (isCoord32) {
        length *= 2; // Coord[エントリ数] としてダンプする場合、x と y のペアで1エントリとみなすため、実際のエントリ数は倍になる
      }

      const pixels: string[] = [];

      for (let i = 0; i < length; i++) {
        let result: string;
        const addr = start + (i * SIZE);
        const val = w == 32 ? getI32(addr) : getI16(addr);
        if ((val & 0xFF) === 0x00) {
          const pixel = val >> 8;
          result = (pixel >= 0) ? `PIXEL(${pixel})` : `-PIXEL(${-pixel})`;
        } else {
          result = toHex(val, w / 4, '0x');
        }
        pixels.push(result);
      }

      if (isCoord32) {
        let output = '';
        for (let i = 0; i < pixels.length; i += 2) {
          const x = pixels[i];
          const y = pixels[i + 1];
          output += `{${x}, ${y}}, `;
        }
        console.log(output);
        return;
      }

      let output = '';
      for (let i = 0; i < pixels.length; i++) {
        output += `${pixels[i]}, `;
        if ((i + 1) % columns === 0) {
          output += '\n';
        }
      }
      console.log(output);
    }),

  // e.g. ./tools/dumper/dump.ts collision 0x083705bc 3 > tmp.txt
  'collision': new Command().name('collision')
    .description(`En: Dump HitboxDef C struct array from <start>\nJa: 開始アドレス(start) から 長さNだけ、 C言語のHitboxDef構造体としてダンプします。`)
    .argument('<start_addr:string>', '開始アドレス')
    .argument('<length:number>', 'エントリ数')
    .option('-i, --index', "add index prefix as '[idx] = '", { default: true })
    .usage('0x08361c68 15')
    .action((options, start_addr: string, length: number) => {
      const rom = Deno.readFileSync(ROM_PATH);
      const start = Number(start_addr);
      const SIZE = 24; // sizeof(struct HitboxDef)

      const KIND = ['HITBOX_ATTACK', 'HITBOX_HURT', 'HITBOX_GUARD'];
      const FACTION = ['FACTION_ALLY', 'FACTION_ENEMY', 'FACTION_NEUTRAL'];
      const ROLE = ['ROLE_NONE', 'ROLE_PLAYER', 'ROLE_BOSS', 'ROLE_CHAT', 'ROLE_DOOR_3D', 'ROLE_TELEPORTAL'];
      const HARDNESS: Record<number, string> = {
        1: 'METAL',
        2: 'NO_DAMAGE',
        8: 'HARDNESS_B3',
      };

      const HitboxDef = new Parser().endianness('little')
        .uint8('kind')
        .uint8('faction')
        .uint8('role')
        .uint8('damage')
        .uint8('atkType')
        .uint8('element')
        .uint8('nature')
        .uint8('comboLv')
        .uint8('hitzone')
        .uint8('hardness')
        .uint8('unk_0a')
        .uint8('remaining')
        .uint32('layer')
        .nest('range', { type: Rect });

      type ParseResult = {
        kind: number;
        faction: number;
        role: number;
        damage: number;
        atkType: number;
        element: number;
        nature: number;
        comboLv: number;
        hitzone: number;
        hardness: number;
        unk_0a: number;
        remaining: number;
        layer: number;
        range: {
          w: number;
          h: number;
          x: number;
          y: number;
        };
      };

      console.log('// 0x' + toHex(start, 8));
      console.log(`static const struct HitboxDef sHitboxDefs[${length}] = {`);
      for (let i = 0; i < length; i++) {
        const addr = start + (i * SIZE) - BASE;
        const result = HitboxDef.parse(rom.slice(addr, addr + SIZE)) as ParseResult;
        const collision = {
          atkType: `0x${toHex(result.atkType, 2)}`,
          element: `0x${toHex(result.element, 2)}`,
          nature: `0x${toHex(result.nature, 2)}`,
          hardness: HARDNESS[result.hardness] ?? String(result.hardness),
          unk_0a: `0x${toHex(result.unk_0a, 2)}`,
          layer: `0x${toHex(result.layer, 8)}`,
          rect_0: result.range.x >> 8,
          rect_1: result.range.y >> 8,
          rect_2: result.range.w >> 8,
          rect_3: result.range.h >> 8,
        };

        const layerName = KIND[result.kind] === 'HITBOX_ATTACK' ? `atk` : `noDamage`;
        console.log(`${options.index ? `[${i}] = ` : ''}{`);
        console.log(`    kind: ${KIND[result.kind]},`);
        console.log(`    faction: ${FACTION[result.faction]},`);
        if (result.role !== 0) console.log(`    role: ${ROLE[result.role] ?? result.role},`);
        if (result.damage !== 0) console.log(`    damage: ${result.damage},`);

        switch (KIND[result.kind]) {
          case 'HITBOX_ATTACK': {
            const atk: string[] = [];
            if (result.atkType !== 0) atk.push(`type: ${collision.atkType}`);
            if (result.element !== 0) atk.push(`element: ${collision.element}`);
            if (result.nature !== 0) atk.push(`flags: ${collision.nature}`);
            if (result.comboLv !== 0) atk.push(`comboLv: ${result.comboLv}`);
            if (atk.length > 0) console.log(`    attr: {atk: {${atk.join(', ')}}},`);
            break;
          }
          case 'HITBOX_HURT':
          case 'HITBOX_GUARD': {
            let layerLo = result.atkType;
            layerLo |= result.element << 8;
            let layerHi = result.nature;
            layerHi |= result.comboLv << 8;
            console.log(`    attr: {hurtMask: 0x${toHex(layerHi, 4)}${toHex(layerLo, 4)}},`);
            break;
          }
        }

        if ((KIND[result.kind] !== 'HITBOX_ATTACK') || (result.hitzone !== 0)) console.log(`    hitzone: ${result.hitzone},`);
        if (result.hardness !== 0) console.log(`    hardness: ${collision.hardness},`);
        if (result.unk_0a !== 0) console.log(`    bindFlags: ${collision.unk_0a},`);
        console.log(`    remaining: ${result.remaining},`);
        if (result.layer !== 0) console.log(`    layer: {${layerName}: ${collision.layer}},`);

        console.log(`    range: {${collision.rect_0 < 0 ? '-' : ''}PIXEL(${Math.abs(collision.rect_0)}), ${collision.rect_1 < 0 ? '-' : ''}PIXEL(${Math.abs(collision.rect_1)}), ${collision.rect_2 < 0 ? '-' : ''}PIXEL(${Math.abs(collision.rect_2)}), ${collision.rect_3 < 0 ? '-' : ''}PIXEL(${Math.abs(collision.rect_3)})},`);
        console.log(`},`);
      }
      console.log('};');
    }),

  // e.g. ./tools/dumper/dump.ts broken_part 0x08366720 4 > result.txt
  'broken_part': new Command().name('broken_part')
    .description(`Dump "BrokenPartDef" C struct array from <start>`)
    .argument('<start_addr:string>', '開始アドレス')
    .argument('<length:number>', 'エントリ数')
    .option('-i, --index', "add index prefix as '[idx] = '")
    .usage('0x08366720 4')
    .action((options, start_addr: string, length: number) => {
      const rom = Deno.readFileSync(ROM_PATH);
      const view = new DataView(rom.buffer);
      const start = Number(start_addr);
      const SIZE = 28; // sizeof(BrokenPartDef)

      const getU8 = (addr: number) => view.getUint8(addr - BASE);
      const getU16 = (addr: number) => view.getUint16(addr - BASE, true);
      const getI16 = (addr: number) => view.getInt16(addr - BASE, true);

      console.log('// 0x' + toHex(start, 8));
      console.log(`static const BrokenPartDef sBrokenParts[${length}] = {`);
      for (let i = 0; i < length; i++) {
        const addr = start + (i * SIZE);
        const part = {
          m: toHex(getU16(addr), 4, '0x'),
          lifetime: getU8(addr + 2),
          flags: getU8(addr + 3),
          offset: [getI16(addr + 4), getI16(addr + 6)],
          velocity: [getI16(addr + 8), getI16(addr + 10)],
          velocityRandMask: [getI16(addr + 12), getI16(addr + 14)],
          accel: [getI16(addr + 16), getI16(addr + 18)],
          wallCheckDist: [getU16(addr + 20), getU16(addr + 22)],
          unk: [
            getU8(addr + 24),
            getU8(addr + 25),
            getU8(addr + 26),
            getU8(addr + 27),
          ],
        };
        console.log(`${options.index ? `[${i}] = ` : ''}{
    m: ${part.m},
    lifetime: ${toHex(part.lifetime, 2, '0x')},
    flags: ${toHex(part.flags, 2, '0x')},
    offset: {${toHex(part.offset[0], 4, '0x')}, ${toHex(part.offset[1], 4, '0x')}},
    velocity: {${toHex(part.velocity[0], 4, '0x')}, ${toHex(part.velocity[1], 4, '0x')}},
    velocityRandMask: {${toHex(part.velocityRandMask[0], 4, '0x')}, ${toHex(part.velocityRandMask[1], 4, '0x')}},
    accel: {${toHex(part.accel[0], 4, '0x')}, ${toHex(part.accel[1], 4, '0x')}},
    wallCheckDist: {${part.wallCheckDist[0]}, ${part.wallCheckDist[1]}},`);
        if (part.unk[0] !== 0 || part.unk[1] !== 0 || part.unk[2] !== 0 || part.unk[3] !== 0) {
          console.log(`    _: {${part.unk[0]}, ${part.unk[1]}, ${part.unk[2]}, ${part.unk[3]}},`);
        }
        console.log(`},`);
      }
      console.log('};');
    }),
};

const main = async () => {
  const { args, cmd } = await new Command()
    .name('dump.ts')
    .version('1.0.0')
    .command('pixel', Subcommands['pixel'])
    .command('broken_part', Subcommands['broken_part'])
    .command('collision', Subcommands['collision'])
    .parse(Deno.args);
  if (cmd.getParent()) return;

  // default command
  console.log('default');
};

main();
