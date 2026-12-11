  .include "asm/macros.inc"

  .balign 4, 0
  .section .rodata

@ 各ステージの タイル、タイルの属性、チャンク のデータがあるアドレスへの オフセット
@ metatile.bin: タイル を構成する 4枚の GBAタイル　の ID が入っている
@ metatile_attr.bin: タイル の属性 (物理的な形状 や 即死やすべるなどの属性)
@ chunk.bin: チャンク を構成する 150枚のタイル の ID が入っている
@ NOTE: このテーブルから得られるアドレスのデータ　には タイルデータ (4bpp) は含まれていない
.global gStageTileDatas
gStageTileDatas: @ 0x0863c578
    @ StageTileData
    @ metatile.bin                  metatile_attr.bin                chunk.bin
    .4byte gStage0_Tiles-.,         gStage0_TileAttrs-(.-4),         gStage0_Chunks-(.-8)
    .4byte gSpacecraft_Tiles-.,     gSpacecraft_TileAttrs-(.-4),     gSpacecraft_Chunks-(.-8)
    .4byte gVolcano_Tiles-.,        gVolcano_TileAttrs-(.-4),        gVolcano_Chunks-(.-8)
    .4byte gOcean_Tiles-.,          gOcean_TileAttrs-(.-4),          gOcean_Chunks-(.-8)
    .4byte gRepairFactory_Tiles-.,  gRepairFactory_TileAttrs-(.-4),  gRepairFactory_Chunks-(.-8)
    .4byte gOldResidential_Tiles-., gOldResidential_TileAttrs-(.-4), gOldResidential_Chunks-(.-8)
    .4byte gMissileFactory_Tiles-., gMissileFactory_TileAttrs-(.-4), gMissileFactory_Chunks-(.-8)
    .4byte gTwilightDesert_Tiles-., gTwilightDesert_TileAttrs-(.-4), gTwilightDesert_Chunks-(.-8)
    .4byte gAnatreForest_Tiles-.,   gAnatreForest_TileAttrs-(.-4),   gAnatreForest_Chunks-(.-8)
    .4byte gIceBase_Tiles-.,  gIceBase_TileAttrs-(.-4),  gIceBase_Chunks-(.-8)
    .4byte gAreaX2_Tiles-.,         gAreaX2_TileAttrs-(.-4),         gAreaX2_Chunks-(.-8)
    .4byte gEnergyFacility_Tiles-., gEnergyFacility_TileAttrs-(.-4), gEnergyFacility_Chunks-(.-8)
    .4byte gSnowyPlains_Tiles-.,    gSnowyPlains_TileAttrs-(.-4),    gSnowyPlains_Chunks-(.-8)
    .4byte gSunkenLibrary_Tiles-.,  gSunkenLibrary_TileAttrs-(.-4),  gSunkenLibrary_Chunks-(.-8)
    .4byte gGiantElevator_Tiles-.,  gGiantElevator_TileAttrs-(.-4),  gGiantElevator_Chunks-(.-8)
    .4byte gSubArcadia_Tiles-.,     gSubArcadia_TileAttrs-(.-4),     gSubArcadia_Chunks-(.-8)
    .4byte gWeilLabo_Tiles-.,       gWeilLabo_TileAttrs-(.-4),       gWeilLabo_Chunks-(.-8)
    .4byte gResistanceBase_Tiles-., gResistanceBase_TileAttrs-(.-4), gResistanceBase_Chunks-(.-8)

StageTileDataEnd:
    .4byte gStageTileDataEnd-.

@ 0x0863c654
gStage0_TileData:
  gStage0_Tiles: .incbin "data/stage/stage0/metatile.bin"
  gStage0_TileAttrs: .incbin "data/stage/stage0/metatile_attr.bin"
  gStage0_Chunks: .incbin "data/stage/stage0/chunk.bin"

@ 0x0863c7a8
gSpacecraft_TileData:
  gSpacecraft_Tiles: .incbin "data/stage/spacecraft/metatile.bin"
  gSpacecraft_TileAttrs: .incbin "data/stage/spacecraft/metatile_attr.bin"
  gSpacecraft_Chunks: .incbin "data/stage/spacecraft/chunk.bin"

@ 0x08644cb4
gVolcano_TileData:
  gVolcano_Tiles:     .incbin "data/stage/volcano/metatile.bin"
  gVolcano_TileAttrs: .incbin "data/stage/volcano/metatile_attr.bin"
  gVolcano_Chunks:    .incbin "data/stage/volcano/chunk.bin"

@ 0x08653e30
gOcean_TileData:
  gOcean_Tiles:     .incbin "data/stage/ocean/metatile.bin"
  gOcean_TileAttrs: .incbin "data/stage/ocean/metatile_attr.bin"
  gOcean_Chunks:    .incbin "data/stage/ocean/chunk.bin"

@ 0x08662534
gRepairFactory_TileData:
  gRepairFactory_Tiles:     .incbin "data/stage/repair_factory/metatile.bin"
  gRepairFactory_TileAttrs: .incbin "data/stage/repair_factory/metatile_attr.bin"
  gRepairFactory_Chunks:    .incbin "data/stage/repair_factory/chunk.bin"

@ 0x0866f0cc
gOldResidential_TileData:
  gOldResidential_Tiles:     .incbin "data/stage/old_residential/metatile.bin"
  gOldResidential_TileAttrs: .incbin "data/stage/old_residential/metatile_attr.bin"
  gOldResidential_Chunks:    .incbin "data/stage/old_residential/chunk.bin"

@ 0x086807c8
gMissileFactory_TileData:
  gMissileFactory_Tiles:     .incbin "data/stage/missile_factory/metatile.bin"
  gMissileFactory_TileAttrs: .incbin "data/stage/missile_factory/metatile_attr.bin"
  gMissileFactory_Chunks:    .incbin "data/stage/missile_factory/chunk.bin"

@ 0x08690ec0
gTwilightDesert_TileData:
  gTwilightDesert_Tiles:     .incbin "data/stage/twilight_desert/metatile.bin"
  gTwilightDesert_TileAttrs: .incbin "data/stage/twilight_desert/metatile_attr.bin"
  gTwilightDesert_Chunks:    .incbin "data/stage/twilight_desert/chunk.bin"

@ 0x08698d8c
gAnatreForest_TileData:
  gAnatreForest_Tiles:     .incbin "data/stage/anatre_forest/metatile.bin"
  gAnatreForest_TileAttrs: .incbin "data/stage/anatre_forest/metatile_attr.bin"
  gAnatreForest_Chunks:    .incbin "data/stage/anatre_forest/chunk.bin"

@ 0x086a323c
gIceBase_TileData:
  gIceBase_Tiles:     .incbin "data/stage/ice_base/metatile.bin"
  gIceBase_TileAttrs: .incbin "data/stage/ice_base/metatile_attr.bin"
  gIceBase_Chunks:    .incbin "data/stage/ice_base/chunk.bin"

@ 0x086ae90c
gAreaX2_TileData:
  gAreaX2_Tiles:     .incbin "data/stage/area_x2/metatile.bin"
  gAreaX2_TileAttrs: .incbin "data/stage/area_x2/metatile_attr.bin"
  gAreaX2_Chunks:    .incbin "data/stage/area_x2/chunk.bin"

@ 0x086b6ff8
gEnergyFacility_TileData:
  gEnergyFacility_Tiles:     .incbin "data/stage/energy_facility/metatile.bin"
  gEnergyFacility_TileAttrs: .incbin "data/stage/energy_facility/metatile_attr.bin"
  gEnergyFacility_Chunks:    .incbin "data/stage/energy_facility/chunk.bin"

@ 0x086c3e60
gSnowyPlains_TileData:
  gSnowyPlains_Tiles:     .incbin "data/stage/snowy_plains/metatile.bin"
  gSnowyPlains_TileAttrs: .incbin "data/stage/snowy_plains/metatile_attr.bin"
  gSnowyPlains_Chunks:    .incbin "data/stage/snowy_plains/chunk.bin"

@ 0x086d2910
gSunkenLibrary_TileData:
  gSunkenLibrary_Tiles:     .incbin "data/stage/sunken_library/metatile.bin"
  gSunkenLibrary_TileAttrs: .incbin "data/stage/sunken_library/metatile_attr.bin"
  gSunkenLibrary_Chunks:    .incbin "data/stage/sunken_library/chunk.bin"

@ 0x086db010
gGiantElevator_TileData:
  gGiantElevator_Tiles:     .incbin "data/stage/giant_elevator/metatile.bin"
  gGiantElevator_TileAttrs: .incbin "data/stage/giant_elevator/metatile_attr.bin"
  gGiantElevator_Chunks:    .incbin "data/stage/giant_elevator/chunk.bin"

@ 0x086e2a2c
gSubArcadia_TileData:
  gSubArcadia_Tiles:     .incbin "data/stage/sub_arcadia/metatile.bin"
  gSubArcadia_TileAttrs: .incbin "data/stage/sub_arcadia/metatile_attr.bin"
  gSubArcadia_Chunks:    .incbin "data/stage/sub_arcadia/chunk.bin"

@ 0x086ee6b0
gWeilLabo_TileData:
  gWeilLabo_Tiles:     .incbin "data/stage/weil_labo/metatile.bin"
  gWeilLabo_TileAttrs: .incbin "data/stage/weil_labo/metatile_attr.bin"
  gWeilLabo_Chunks:    .incbin "data/stage/weil_labo/chunk.bin"

@ 0x086f9fec
gResistanceBase_TileData:
  gResistanceBase_Tiles:     .incbin "data/stage/resistance_base/metatile.bin"
  gResistanceBase_TileAttrs: .incbin "data/stage/resistance_base/metatile_attr.bin"
  gResistanceBase_Chunks:    .incbin "data/stage/resistance_base/chunk.bin"

gStageTileDataEnd: @ 0x08704438
