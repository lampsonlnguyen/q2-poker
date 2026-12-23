Q2_CC ?= clang
Q2_LD ?= ld.lld
CC ?= cc
PYTHON ?= python3
CFLAGS ?= -O2 -Wall -Wextra -Werror
Q2_ABI = --target=mipsel-linux-gnu -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008
# The game: static, no libc, straight system calls.
Q2_FLAGS = $(Q2_ABI) -mno-abicalls -fno-pic -G0 -ffreestanding -fno-builtin -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables
HEADERS = $(wildcard src/*.h)
SOURCES = src/poker.c src/ai.c src/game.c src/render.c
OBJECTS = $(patsubst src/%.c,build/q2/%.o,$(SOURCES)) build/q2/platform_q2.o build/q2/assets.o build/q2/blob.o
HOST = $(SOURCES) build/assets.c src/blob.S
CARD = dist/.poker
ART = $(wildcard art/*.png art/*/*.png) art/fonts/fonts.json

# The sound worker links the Q2's glibc and alsa-lib from a sysroot made of the
# firmware's rootfs (CI builds one; see .github/workflows/build.yml). Without a
# sysroot it is left out, and Options > Sound says the sounds are unavailable.
SYSROOT ?= $(HOME)/.cache/q2/sysroot
SFX ?= $(if $(wildcard $(SYSROOT)/lib/libasound.so.2),1,0)
SFX_FLAGS = $(Q2_ABI) --sysroot=$(SYSROOT) -fno-strict-aliasing
SFX_OBJECTS = $(addprefix build/sfx/,sfx_worker.o mixer.o wav.o sfx_names.o sfx_crt.o)
SOUNDS = $(patsubst sound/%,$(CARD)/sound/%,$(wildcard sound/*.wav))
FILES = $(CARD)/q2-poker $(CARD)/q2app $(CARD)/LICENSE.txt $(CARD)/icon.png $(CARD)/icon-40.png $(CARD)/pane.png $(if $(filter 1,$(SFX)),$(CARD)/q2-poker-sfx $(SOUNDS))

all: dist/q2-poker.zip

build/assets.c build/assets.bin &: tools/gen_assets.py $(ART)
	mkdir -p build
	$(PYTHON) tools/gen_assets.py build/assets.c build/assets.bin
build/q2/%.o: src/%.c $(HEADERS)
	mkdir -p $(@D)
	$(Q2_CC) $(Q2_FLAGS) -O2 -Wall -Wextra -Werror -std=gnu11 -Isrc -c $< -o $@
build/q2/assets.o: build/assets.c $(HEADERS)
	mkdir -p $(@D)
	$(Q2_CC) $(Q2_FLAGS) -O2 -std=gnu11 -Isrc -c $< -o $@
build/q2/blob.o: src/blob.S build/assets.bin
	mkdir -p $(@D)
	$(Q2_CC) $(Q2_FLAGS) -Wa,-Ibuild -c $< -o $@
$(CARD)/q2-poker: $(OBJECTS)
	mkdir -p $(@D)
	$(Q2_LD) -m elf32ltsmip -static -e __start -s -z noexecstack -o $@ $^

build/sfx/%.o: src/%.c $(HEADERS)
	mkdir -p $(@D)
	$(Q2_CC) $(SFX_FLAGS) -O2 -Wall -Wextra -Werror -std=gnu11 -Isrc -c $< -o $@
$(CARD)/q2-poker-sfx: $(SFX_OBJECTS)
	mkdir -p $(@D)
	$(Q2_LD) -m elf32ltsmip -e __start --dynamic-linker /lib/ld-linux-mipsn8.so.1 --image-base=0x400000 -z noexecstack \
	    --hash-style=sysv --build-id=none -s -o $@ $^ $(addprefix $(SYSROOT)/lib/,libc.so.6 libpthread.so.0 libasound.so.2 libgcc_s.so.1 ld-linux-mipsn8.so.1)
$(CARD)/sound/%.wav: sound/%.wav
	mkdir -p $(@D)
	cp $< $@
$(CARD)/q2app: q2app
	mkdir -p $(@D)
	tr -d '\r' < $< > $@
$(CARD)/%.png: %.png
	mkdir -p $(@D)
	cp $< $@
$(CARD)/LICENSE.txt: LICENSE.txt
	mkdir -p $(@D)
	cp $< $@
dist/q2-poker.zip: $(FILES)
	cd dist && rm -f q2-poker.zip && zip -q q2-poker.zip $(patsubst dist/%,%,$^)

# Host tests: rules, AI, tournaments, every screen, saves and sounds.
build/check: tests/check.c tests/game.c $(HOST) src/mixer.c src/wav.c src/sfx_names.c $(HEADERS) build/assets.bin
	$(CC) $(CFLAGS) -std=gnu11 -DGAME_TESTS -Isrc -Wa,-Ibuild -o $@ $(filter %.c %.S,$^)
check: build/check
	./build/check

# README pictures, from real play through the same input as the Q2.
build/shots: tests/shots.c $(HOST) $(HEADERS) build/assets.bin
	$(CC) $(CFLAGS) -std=gnu11 -Isrc -Wa,-Ibuild -o $@ $(filter %.c %.S,$^)
screenshots: build/shots
	rm -rf build/ppm && mkdir -p build/ppm docs/screenshots
	./build/shots build/ppm
	$(PYTHON) tools/screenshots.py build/ppm docs/screenshots

# Redraw art/ and remake sound/ (overwrites them; needs rsvg-convert, numpy, scipy).
art:
	$(PYTHON) tools/people.py
	$(PYTHON) tools/scenes.py
sounds:
	$(PYTHON) tools/sound.py
clean:
	rm -rf build dist
.PHONY: all check screenshots art sounds clean
