# GNU Make の文法メモは docs/memo/gnu-make.md

# GNU Make 4.2 以降が必要, 3.81 (macOS 標準の /usr/bin/make) は同じ秒の中の更新を見逃し, .SHELLSTATUS も無いのでツールやアセットのビルド失敗を拾えない
# 版の数字ではなく, 4.2 で入った .SHELLSTATUS が $(shell) のあとに定義されるかで見分ける
$(shell true)
ifndef .SHELLSTATUS
  $(error GNU Make 4.2 or later is required (found $(MAKE_VERSION)). On macOS, run `brew install make` and prepend $$(brew --prefix)/opt/make/libexec/gnubin to PATH)
endif

# -o pipefail: パイプラインの途中のコマンドが失敗したらレシピ全体を失敗にする
# これがないと `cpp | agbcc` で cpp が失敗しても agbcc が成功すれば make は成功扱いにして、壊れた .o が残る
SHELL := bash -o pipefail

# レシピが失敗したら, 途中まで書かれた出力ファイルを消す
# これがないと `> $@` などで作られた壊れたファイルが新しい日付で残り, 次の make で作り直されない
.DELETE_ON_ERROR:

# make modern で 1 に設定
MODERN ?= 0

NAME := rmz3

# Build target
BUILD_DIR := build/$(NAME)
# make nonmatch 用のビルドディレクトリ
NONMATCH_BUILD_DIR := build/nonmatch
# make modern 用のビルドディレクトリ
MODERN_BUILD_DIR := build/modern
# コンパイラのフラグの影響範囲を測る調査用のビルドディレクトリ
FLAGBLAST_BUILD_DIR := build/flagblast
# 出力の名前, modern は一致させるビルドの ROM を上書きしないよう別の名前にする
ifeq ($(MODERN),0)
  OUT_NAME := $(NAME)
else
  OUT_NAME := $(NAME)_modern
endif
ROM := $(OUT_NAME).gba
ELF := $(OUT_NAME).elf
SYM := $(OUT_NAME).sym

EXE :=
ifeq ($(OS),Windows_NT)
  EXE := .exe
endif

all: compare

# Tools
# DEVKITARM があればその bin を PATH の先頭に足し、無ければシステムの arm-none-eabi-* を使う
TOOLCHAIN := $(DEVKITARM)
ifneq (,$(TOOLCHAIN))
  ifneq ($(wildcard $(TOOLCHAIN)/bin),)
    export PATH := $(TOOLCHAIN)/bin:$(PATH)
  endif
endif

PREFIX := arm-none-eabi-
AS := $(PREFIX)as
LD := $(PREFIX)ld
OBJCOPY := $(PREFIX)objcopy
READELF := $(PREFIX)readelf

ifeq ($(MODERN),0)
  # Vanilla
  # macOS では arm-none-eabi-cpp を使用してください。macOS のデフォルトコンパイラ clang であり、clang のプリプロセッサは .s ファイルをプリプロセスする際に \u 文字を検出すると警告を表示します。これは Unicodeリテラルを期待しているためです。
  # ただし、binutils-arm-none-eabi をインストールする環境では、このツールがデフォルトで付属していないため、無条件に arm-none-eabi-cpp を使用することはできません。
  ifeq ($(shell uname -s),Darwin)
    CPP := $(PREFIX)cpp
  else
    CPP := $(CC) -E
  endif
else
  # Modern
  CPP := $(PREFIX)cpp
endif

# tools/ でビルドするツール (make_tools.mk)
# preproc は .c の INCBIN_U8 などと _("...") や, .s の .string を charmap.txt で展開する, .c では cpp のあとに通す (-i: 標準入力から読む, $< は拡張子の判定に使われる)
PREPROC := tools/preproc/preproc$(EXE)
# scaninc は .c と .s の依存関係ファイル (.d) を作る
SCANINC := tools/scaninc/scaninc$(EXE)
GBAGFX := tools/gbagfx/gbagfx$(EXE)
MID2AGB := tools/mid2agb/mid2agb$(EXE)
WAV2AGB := tools/wav2agb/wav2agb$(EXE)

include make_tools.mk

# Build tool flags
ASFLAGS := -mcpu=arm7tdmi --defsym MODERN=$(MODERN)
O_LEVEL ?= 2
ifeq ($(MODERN),0)
  # Vanilla
  # undef: 組み込みマクロ無効, std は 指定しなくても gnu89 っぽい？
  # EXTRA_CPPFLAGS: 調査用フック, 既定では空. make はこれを依存関係として見ないので、直に渡すと
  #   作り置きのオブジェクトを使い回してしまう. -DNONMATCHING_C は make nonmatch を使うこと
  # EXTRA_CFLAGS: フラグの影響範囲を測るためのフック, 既定では空, 末尾に足すので -O1 のような既定値の上書きもできる
  #   こちらも依存関係に入らないので、直に渡すなら BUILD_DIR も別にすること (例: make objs BUILD_DIR=build/x EXTRA_CFLAGS=-fno-gcse)
  CPPFLAGS := -I tools/agbcc -I tools/agbcc/include -iquote include -nostdinc -undef -std=gnu89 -Wno-trigraphs -DMODERN=$(MODERN) $(EXTRA_CPPFLAGS)
  CC1 := tools/agbcc/bin/agbcc$(EXE)
  # .o の依存に入れるコンパイラ本体
  CC1_DEP := $(CC1)
  override CFLAGS += -mthumb-interwork -Wimplicit -Wparentheses -Werror -O$(O_LEVEL) -fhex-asm $(EXTRA_CFLAGS)
  LIBPATH := -L $(CURDIR)/tools/agbcc/lib
else
  CPPFLAGS := -I $(DEVKITARM)/arm-none-eabi/include -iquote include -Wno-trigraphs -DMODERN=$(MODERN)
  # agbcc と同じく標準入力の C を読んでアセンブリを出す cc1 を直に使う, -quiet はコンパイル中の関数名や統計を出さないため
  CC1 := $(shell $(PREFIX)gcc --print-prog-name=cc1) -quiet
  CC1_DEP := $(firstword $(CC1))
  # -fcommon: 初期値のない大域変数を agbcc と同じく COMMON に入れ, ld_script.ld の (COMMON) の行で EWRAM と IWRAM に振り分ける (GCC 10 からの既定は .bss)
  # -nostdinc: cc1 を直に呼ぶと gcc ドライバが場所を教えないので, cc1 は配布元のビルドマシンのパス (devkitARM なら /home/davem/...) に標準の include を探しに行く
  #   macOS の /home は autofs で, 存在しないパスを見るたびに automountd に問い合わせて 1 ファイルあたり 0.1 秒ほど待つ (-j を増やしても並ばない), C は cpp を通してあるので cc1 に include は要らない
  override CFLAGS += -mthumb -mthumb-interwork -O$(O_LEVEL) -mabi=apcs-gnu -mtune=arm7tdmi -march=armv4t -fno-toplevel-reorder -Wno-pointer-to-int-cast -fcommon -nostdinc
  LIBPATH := -L "$(dir $(shell $(PREFIX)gcc -mthumb -print-file-name=libgcc.a))" -L "$(dir $(shell $(PREFIX)gcc -mthumb -print-file-name=libc.a))"
endif
LDFLAGS := $(LIBPATH) -lgcc -lc --no-warn-rwx-segments

# 画像ごとに gbagfx へ追加で渡すオプション, 画像のディレクトリの .mk に target-specific variables で書く
GFX_OPTS :=
include sprites/sprites.mk
include data/tilesets/tilesets.mk
include graphics/bg/bg.mk

ASM_s := $(shell find src -type f -name '*.s')
ASM_s_OBJS := $(addprefix $(BUILD_DIR)/, $(ASM_s:.s=.o))

# cppを通すアセンブリ
# 大文字のSだとファイル名の大文字小文字を区別しないapfsだとおかしくなるのでsx, ref: https://gcc.gnu.org/onlinedocs/gcc/Overall-Options.html
ASM_sx := $(shell find src -type f -name '*.sx')
ASM_sx_OBJS := $(addprefix $(BUILD_DIR)/, $(ASM_sx:.sx=.o))

ASM_OBJS := $(ASM_s_OBJS) $(ASM_sx_OBJS)
ASM_DEPS := $(ASM_s_OBJS:.o=.d) $(ASM_sx_OBJS:.o=.d)

C_SRCS := $(shell find src -type f -name '*.c')
C_OBJS := $(addprefix $(BUILD_DIR)/, $(C_SRCS:.c=.o))
C_DEPS := $(C_OBJS:.o=.d)

# 曲: sound/songs/*.mid を mid2agb で $(BUILD_DIR)/sound/songs/*.s にしてからアセンブルする
# .mid は tools/dumper/song.ts で ROM の曲データから作ったもので, 拍子と出力に現れないコントローラも mid2agb の出力が ROM と一致するように入れてある
SONG_DIR := sound/songs
SONG_BUILD_DIR := $(BUILD_DIR)/$(SONG_DIR)
SONG_MIDS := $(wildcard $(SONG_DIR)/*.mid)
SONG_ASMS := $(patsubst %.mid,$(BUILD_DIR)/%.s,$(SONG_MIDS))
SONG_OBJS := $(SONG_ASMS:.s=.o)
# 曲ごとの mid2agb のオプション
include $(SONG_DIR)/songs.mk

# 波形: sound/direct_sound_samples/*.wav を wav2agb で同じ場所の .bin にする, src/sound_wave.c が INCBIN で読み込む
# .wav は tools/dumper/wave.ts で ROM の波形データから作ったもので, ヘッダの値は agbp と agbl チャンクで持つ
SAMPLE_DIR := sound/direct_sound_samples

OBJS := $(ASM_OBJS) $(C_OBJS) $(SONG_OBJS)
OBJS_REL := $(patsubst $(BUILD_DIR)/%,%,$(OBJS))

SUBDIRS := $(sort $(dir $(OBJS)))
$(shell mkdir -p $(SUBDIRS))

# Special configurations required for lib files
ifeq ($(MODERN),0)
$(BUILD_DIR)/src/lib/agb_sram.o: override CFLAGS := -O -mthumb-interwork
# 外部ライブラリは old_agbcc (gcc 2.95) でビルドされているらしい
$(BUILD_DIR)/src/lib/m4a.o: CC1 := tools/agbcc/bin/old_agbcc$(EXE)
endif

# リンカスクリプトは cpp で #if MODERN を展開して $(BUILD_DIR) に置いたものを使う
LDSCRIPT := ld_script.ld
LDSCRIPT_BUILD := $(BUILD_DIR)/$(LDSCRIPT)

######## ルール定義 #############

# RULES_NO_SCAN: ビルドを伴わないルールの一覧 (nonmatch modern は子 make に投げるのでここに入れる)
RULES_NO_SCAN += modern nonmatch clean clean-code clean-assets clean-graphics clean-sound clean-tools
.PHONY: all compare rom objs syms $(RULES_NO_SCAN)

# ビルドを伴うルールの場合は、ツールのビルド と 依存関係ファイル の読み込み が必要になる。
NODEP ?= 0
DO_BUILD ?= 1
ifneq (,$(MAKECMDGOALS))
	ifeq (,$(filter-out $(RULES_NO_SCAN),$(MAKECMDGOALS)))
		NODEP := 1
		DO_BUILD := 0
	endif
endif

# .SHELLSTATUS: 直前の $(shell) の終了ステータス (GNU Make 4.2 以降, 先頭で版を確かめている)

# ビルドを伴うルールの場合は tool をビルドする
ifeq ($(DO_BUILD),1)
  # やっていることは単なる make -f make_tools.mk
  # あとの仰々しい部分は make -f make_tools.mk のコマンドをターミナルに出すのと、 エラーが起きたときに終了するためのもの
  $(foreach line, $(shell $(MAKE) -f make_tools.mk | sed "s/ /__SPACE__/g"), $(info $(subst __SPACE__, ,$(line))))
  ifneq ($(.SHELLSTATUS),0)
    $(error Errors occurred while building tools. See error messages above for more details)
  endif
endif

# 一致したら シンボル表 と expected/ (一致時点のオブジェクトの写し) を更新する
# シンボル表は子の make を呼ばずに直接作る (子の make は Makefile と .d を読み直すぶん遅い)
compare: $(ROM)
	@sha1sum -c $(NAME).sha1
	@$(GEN_SYM) > $(SYM)
	@tools/refresh-expected.sh >/dev/null

# ROM を作るだけで compare はしない, modern の子 make が使う (子では ROM の名前が変わるので $(ROM) を渡せない)
rom: $(ROM)

# リンクまで行かず、全オブジェクトだけを作る
objs: $(OBJS)

# NONMATCHING_C を有効にして $(NONMATCH_BUILD_DIR) に .o と .s を作る調査用ビルド
# #ifdef NONMATCHING_C の中の C が実際にコンパイルされるので、NON_MATCH の関数の命令列を原典と比べられるようになる
# ROM は一致しないのでリンクも compare もしない, -k は一部のファイルが通らなくても残りを測れるようにするため
nonmatch:
	@$(MAKE) -k objs BUILD_DIR=$(NONMATCH_BUILD_DIR) EXTRA_CPPFLAGS=-DNONMATCHING_C

# Builds the ROM using a modern compiler
modern:
	@$(MAKE) rom BUILD_DIR=$(MODERN_BUILD_DIR) MODERN=1

syms: $(SYM)

clean: clean-code clean-assets

clean-code:
	rm -rf ./$(BUILD_DIR) ./$(NONMATCH_BUILD_DIR) ./$(FLAGBLAST_BUILD_DIR) ./$(MODERN_BUILD_DIR)
	rm -f $(NAME).elf $(NAME)_modern.elf

# 画像や波形のように, 素材の隣に作った変換後のファイルを消す
clean-assets: clean-graphics clean-sound

clean-graphics:
	@rm -f ./graphics/font/*.4bpp
	@find graphics/bg -type f \( -name '*.4bpp' -o -name '*.8bpp' -o -name '*.gbapal' -o -name '*.lz' \) -delete
	@find graphics/cyberelf -type f \( -name '*.4bpp' -o -name '*.gbapal' -o -name '*.lz' \) -delete
	@find graphics/dialog -type f \( -name '*.4bpp' -o -name '*.gbapal' -o -name '*.lz' \) -delete
	@find data/tilesets -type f \( -name '*.4bpp' -o -name '*.gbapal' -o -name '*.lz' \) -delete
	@find sprites -type f \( -name '*.4bpp' -o -name '*.gbapal' -o -name '*.lz' \) -delete

clean-sound:
	@rm -f $(SAMPLE_DIR)/*.bin

$(ROM): $(ELF)
	$(OBJCOPY) -O binary --pad-to 0x8800000 $< $@

# アドレス, 種類, 名前 の一覧 (nm の形式), nm だと ARM と THUMB のシンボルが区別されないので readelf を使う
# ELF からシンボル表を作るコマンド, $(SYM) と compare の両方で使う
GEN_SYM = $(READELF) -sW $(ELF) | awk '$$1 ~ /^[0-9]+:$$/ { \
	addr=$$2; type=$$4; bind=$$5; ndx=$$7; name=$$8; \
	if (type=="FUNC") c=(bind=="LOCAL")?"t":"T"; \
	else if (type=="OBJECT") c=(bind=="LOCAL")?"d":"D"; \
	else if (type=="NOTYPE" && bind!="LOCAL" && ndx!="UND") c="D"; \
	else if (ndx=="UND") c="U"; \
	else next; \
	if (bind=="WEAK") c=(c ~ /[a-z]/)?"w":"W"; \
	printf "%s %s %s\n", addr, c, name; \
	}' | sort -u | grep -E "^0[2389]"

$(SYM): $(ELF)
	@$(GEN_SYM) > $@

# Linker rule
# -x assembler-with-cpp: 拡張子 .ld のままだと cpp がリンカの入力とみなして読まないため, C より引用符の扱いが緩いのでこちらにする
# -P: 行番号の印 (# 1 "ld_script.ld") を出さない, ld が読めないため
# -undef: 前もって定義されるマクロを消す, 環境によっては OUTPUT_ARCH(arm) などの識別子が置き換わるため
$(LDSCRIPT_BUILD): $(LDSCRIPT) Makefile
	@$(CPP) -x assembler-with-cpp -P -undef -DMODERN=$(MODERN) $< -o $@

$(ELF): $(LDSCRIPT_BUILD) $(OBJS)
	@cd $(BUILD_DIR) && $(LD) -T $(CURDIR)/$< -Map $(NAME).map -o $(CURDIR)/$@ $(OBJS_REL) $(LDFLAGS)

$(C_OBJS): $(BUILD_DIR)/%.o: %.c
	@$(CPP) $(CPPFLAGS) $< | $(PREPROC) -i $< charmap.txt | $(CC1) $(CFLAGS) -o $(@:.o=.s)
	@printf '.text\n\t.align\t2, 0\n\n' >> $(@:.o=.s)
	$(AS) $(ASFLAGS) $(@:.o=.s) -o $@

# ビルド設定も依存に入れる, Makefile のフラグやコンパイラを変えたら作り直す
# $(MAKEFILE_LIST) は -include した .d も含み, ヘッダー1つで全部作り直しになるので使わない
# 依存の行の $(CC1) には m4a.o の個別の CC1 が効かないので, old_agbcc は別に書く
$(C_OBJS): Makefile $(CC1_DEP) $(PREPROC) charmap.txt
ifeq ($(MODERN),0)
$(BUILD_DIR)/src/lib/m4a.o: tools/agbcc/bin/old_agbcc$(EXE)
endif
$(ASM_OBJS): Makefile
$(ASM_s_OBJS): $(PREPROC) charmap.txt

# 依存関係ファイル (.d), agbcc には依存関係を生成する機能がないっぽいため、 scaninc ツールを使って生成する
# .d は scaninc にも依存させる, scaninc の出力の形を変えたときに古い .d が残らないように
$(C_DEPS): $(BUILD_DIR)/%.d: %.c $(SCANINC)
	@$(SCANINC) -M $@ -I include $<

# NODEP が 1 のときは依存関係ファイルを読み込まない、これをしないと make clean とかのときに不要な .dファイルを作ろうとしてしまう
ifneq ($(NODEP),1)
-include $(C_DEPS)
endif

$(BUILD_DIR)/%.o: %.s
	$(PREPROC) $< charmap.txt | $(AS) $(ASFLAGS) -o $@ -

# ASFLAGS には as 専用の --defsym があり gcc に渡せないので, cpp と as を分けて通す
$(BUILD_DIR)/%.o: %.sx
	$(CPP) -x assembler-with-cpp $(CPPFLAGS) $< | $(AS) $(ASFLAGS) -o $@ -

$(ASM_s_OBJS:.o=.d): $(BUILD_DIR)/%.d: %.s $(SCANINC)
	@$(SCANINC) -M $@ -I include $<

$(ASM_sx_OBJS:.o=.d): $(BUILD_DIR)/%.d: %.sx $(SCANINC)
	@$(SCANINC) -M $@ -I include $<

ifneq ($(NODEP),1)
-include $(ASM_DEPS)
endif

# 画像の変換, scaninc がソースファイルから依存関係を自動で生成するため、このルール定義だけでよい
%.1bpp:   %.png              ; @$(GBAGFX) $< $@ $(GFX_OPTS)
%.4bpp:   %.png              ; @$(GBAGFX) $< $@ $(GFX_OPTS)
%.8bpp:   %.png              ; @$(GBAGFX) $< $@ $(GFX_OPTS)
%.gbapal: %.pal              ; @$(GBAGFX) $< $@ $(GFX_OPTS)
%.gbapal: %.png              ; @$(GBAGFX) $< $@ $(GFX_OPTS)
%.lz:     %                  ; @$(GBAGFX) $< $@ $(GFX_OPTS)
%.rl:     %                  ; @$(GBAGFX) $< $@ $(GFX_OPTS)
%.lz:     %.lz.4bpp          ; @$(GBAGFX) $< $@ $(GFX_OPTS)

# 曲と波形の変換
# songs.mk も依存に入れて, オプションを変えたら作り直す
$(SONG_ASMS): $(SONG_BUILD_DIR)/%.s: $(SONG_DIR)/%.mid $(MID2AGB) $(SONG_DIR)/songs.mk
	@$(MID2AGB) $< $@ $(MID2AGB_FLAGS)

# mid2agb の出力は src/sound/MPlayDef.inc を .include する
$(SONG_OBJS): %.o: %.s src/sound/MPlayDef.inc
	@$(AS) $(ASFLAGS) -I src/sound -o $@ $<

$(SAMPLE_DIR)/%.bin: $(SAMPLE_DIR)/%.wav $(WAV2AGB)
	@$(WAV2AGB) -b $< $@
