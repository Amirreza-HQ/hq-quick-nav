# HQ Quick Nav Makefile
#
#   make        build hq-quick-nav.elf (requires PS5_PAYLOAD_SDK)
#   make test   build and run host unit + live x86-64 hook tests
#   make preview build and render HUD preview PNGs into build/preview/
#   make clean  remove build outputs

SDK        ?= $(PS5_PAYLOAD_SDK)
CC         := $(SDK)/bin/prospero-clang
CFLAGS     := -target x86_64-sie-ps5 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-unused-function
HOSTCC     ?= $(shell command -v clang 2>/dev/null || echo gcc)
HOSTCFLAGS := -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -fsanitize=address,undefined
PYTHON     ?= python3

TARGET      := hq-quick-nav.elf
PS5_PAD_H   := build/ps5/pad_hook_cave.h
PS5_QN_H    := build/ps5/qnav_hook_cave.h
PS5_REN_H   := build/ps5/render_hook_cave.h
PS5_OWN_H   := build/ps5/own_loader_cave.h
TST_PAD_H   := build/test/pad_hook_cave.h
TST_QN_H    := build/test/qnav_hook_cave.h
TST_REN_H   := build/test/render_hook_cave.h
TST_OWN_H   := build/test/own_loader_cave.h

.PHONY: all test preview clean

all: $(TARGET)

build/ps5/pad_hook.o: src/cave/pad_hook.S
	mkdir -p build/ps5
	$(CC) -target x86_64-sie-ps5 -fno-pic -fno-pie -c $< -o $@

$(PS5_PAD_H): build/ps5/pad_hook.o tools/gen_cave.py
	$(PYTHON) tools/gen_cave.py $< $@ PAD_HOOK g_qnav_ctrl_sym

build/ps5/qnav_hook.o: src/cave/qnav_hook.S
	mkdir -p build/ps5
	$(CC) -target x86_64-sie-ps5 -fno-pic -fno-pie -c $< -o $@

$(PS5_QN_H): build/ps5/qnav_hook.o tools/gen_cave.py
	$(PYTHON) tools/gen_cave.py $< $@ QNAV_HOOK g_qnav_ctrl_sym

build/ps5/render_hook.o: src/cave/render_hook.S
	mkdir -p build/ps5
	$(CC) -target x86_64-sie-ps5 -mavx -fno-pic -fno-pie -c $< -o $@

$(PS5_REN_H): build/ps5/render_hook.o tools/gen_cave.py
	$(PYTHON) tools/gen_cave.py $< $@ RENDER_HOOK g_qnav_hud_sym

build/ps5/own_loader.o: src/cave/own_loader.S
	mkdir -p build/ps5
	$(CC) -target x86_64-sie-ps5 -fno-pic -fno-pie -c $< -o $@

$(PS5_OWN_H): build/ps5/own_loader.o tools/gen_cave.py
	$(PYTHON) tools/gen_cave.py $< $@ OWN_LOADER g_qnav_own_sym

$(TARGET): src/main.c src/klock.c src/ui/hq_ui.c src/ui/hq_ui.h src/ui/hud_draw.c src/ui/hud_draw.h src/ui/roboto_ttf.h src/klock.h src/version.h src/qnav_ctrl.h src/cave_find.h src/filters.h src/veh_db.h $(PS5_PAD_H) $(PS5_QN_H) $(PS5_REN_H) $(PS5_OWN_H)
	$(CC) $(CFLAGS) -Isrc -Ibuild/ps5 -o $@ src/main.c src/klock.c src/ui/hq_ui.c src/ui/hud_draw.c -lkernel_sys -lpthread -lkernel

T := build/test

build/test/pad_hook.o: src/cave/pad_hook.S
	mkdir -p $(T)
	$(HOSTCC) -fno-pic -fno-pie -c $< -o $@

$(TST_PAD_H): build/test/pad_hook.o tools/gen_cave.py
	$(PYTHON) tools/gen_cave.py $< $@ PAD_HOOK g_qnav_ctrl_sym

build/test/qnav_hook.o: src/cave/qnav_hook.S
	mkdir -p $(T)
	$(HOSTCC) -fno-pic -fno-pie -c $< -o $@

$(TST_QN_H): build/test/qnav_hook.o tools/gen_cave.py
	$(PYTHON) tools/gen_cave.py $< $@ QNAV_HOOK g_qnav_ctrl_sym

build/test/render_hook.o: src/cave/render_hook.S
	mkdir -p $(T)
	$(HOSTCC) -mavx -fno-pic -fno-pie -c $< -o $@

$(TST_REN_H): build/test/render_hook.o tools/gen_cave.py
	$(PYTHON) tools/gen_cave.py $< $@ RENDER_HOOK g_qnav_hud_sym

build/test/own_loader.o: src/cave/own_loader.S
	mkdir -p $(T)
	$(HOSTCC) -fno-pic -fno-pie -c $< -o $@

$(TST_OWN_H): build/test/own_loader.o tools/gen_cave.py
	$(PYTHON) tools/gen_cave.py $< $@ OWN_LOADER g_qnav_own_sym

$(T)/filters: tests/filters_test.c src/filters.h src/qnav_ctrl.h src/veh_db.h | $(T)
	$(HOSTCC) $(HOSTCFLAGS) -Isrc -o $@ $<

$(T)/cave_find: tests/cave_find_test.c src/cave_find.h | $(T)
	$(HOSTCC) $(HOSTCFLAGS) -Isrc -o $@ $<

$(T)/hooks: tests/hooks_test.c src/qnav_ctrl.h src/cave_find.h $(TST_PAD_H) $(TST_QN_H) $(TST_REN_H) $(TST_OWN_H) | $(T)
	$(HOSTCC) $(HOSTCFLAGS) -mavx -fno-sanitize=function -Isrc -Ibuild/test -o $@ $<

$(T)/hud_draw: tests/hud_draw_test.c src/ui/hq_ui.c src/ui/hq_ui.h src/ui/hud_draw.c src/ui/hud_draw.h src/ui/roboto_ttf.h src/qnav_ctrl.h | $(T)
	$(HOSTCC) $(HOSTCFLAGS) -Isrc -o $@ tests/hud_draw_test.c src/ui/hq_ui.c src/ui/hud_draw.c -lm

$(T):
	mkdir -p $@

test: $(T)/filters $(T)/cave_find $(T)/hooks $(T)/hud_draw
	./$(T)/filters
	./$(T)/cave_find
	./$(T)/hooks
	./$(T)/hud_draw

preview: tools/hud_preview.c src/ui/hq_ui.c src/ui/hq_ui.h src/ui/hud_draw.c src/ui/hud_draw.h src/ui/roboto_ttf.h src/qnav_ctrl.h
	mkdir -p build/preview
	$(HOSTCC) -O2 -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Isrc -o build/preview/hud_preview tools/hud_preview.c src/ui/hq_ui.c src/ui/hud_draw.c -lm
	./build/preview/hud_preview build/preview

clean:
	rm -rf build $(TARGET) SHA256SUMS.txt
