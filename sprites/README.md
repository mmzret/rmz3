# sprites

This directory contains the sprites used in the game.

There are two types of sprites, "Chara sprite" and "Object sprite".
They have separate motion ID spaces (`CMxxx_` / `OMxxx_`), and the `CHARA` flag in `Entity.flags2` selects which one an Entity uses.

```
Chara sprite (sprites/chara):
  Mostly the main characters (Zero, bosses, Ciel ...).
  There are multiple sheets, and the one the current frame uses is transferred into a single VRAM slot as needed.
  Japanese translation:
    おもにメインキャラ (ゼロ, ボス, シエルなど)
    シートが複数あり, いまのフレームが使うシートを VRAM の1つの枠に逐次転送する

Object sprite (sprites/object):
  Everything else (enemies, effects, gimmicks, menus ...).
  Only one sheet, which is loaded into VRAM in advance (e.g. when the stage starts) and stays there.
  Japanese translation:
    それ以外 (雑魚敵, エフェクト, ギミック, メニューなど)
    シートは1つだけで, ステージ開始時などに先に VRAM に載せたままにする
```

## Files

Each sprite directory holds:

- `metasprite.inc`: the metasprites (`Metasprite[]` and `Subsprite[]`), written with the macros in `asm/macros/sprite.inc`
- `animations.inc`: the animations (`AnimCmd` lists), written with the macros in `asm/macros/anim.inc`
- `sheet.png` (object) or `sheet/*.png` (chara): the tile sheets

`tools/dumper/sprite.ts` dumps an object sprite from the ROM into these files.
