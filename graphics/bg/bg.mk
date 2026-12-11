# カレントディレクトリは rmz3 ルートディレクトリであることを前提
BG_GFX_DIR = ./graphics/bg

$(BG_GFX_DIR)/8bpp/title_screen.8bpp: GFX_OPTS := -num_tiles 295
$(BG_GFX_DIR)/8bpp/cutscene_weil_appear.8bpp: GFX_OPTS := -num_tiles 451
$(BG_GFX_DIR)/8bpp/cutscene_harpuia_weil.8bpp: GFX_OPTS := -num_tiles 461
$(BG_GFX_DIR)/8bpp/cutscene_copyx_broadcast.8bpp: GFX_OPTS := -num_tiles 466
$(BG_GFX_DIR)/8bpp/cutscene_brain_control.8bpp: GFX_OPTS := -num_tiles 941
$(BG_GFX_DIR)/8bpp/cutscene_elf_wars.8bpp: GFX_OPTS := -num_tiles 465
$(BG_GFX_DIR)/8bpp/cutscene_weil_monitor.8bpp: GFX_OPTS := -num_tiles 473
$(BG_GFX_DIR)/8bpp/cutscene_ending.8bpp: GFX_OPTS := -num_tiles 462
$(BG_GFX_DIR)/opening_anim2.4bpp: GFX_OPTS := -num_tiles 510
