# HQ Quick Nav Makefile
#
#   make        build hq-quick-nav.elf (requires PS5_PAYLOAD_SDK)
#   make test   build and run host unit + live x86-64 hook tests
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
TST_PAD_H   := build/test/pad_hook_cave.h
TST_QN_H    := build/test/qnav_hook_cave.h

.PHONY: all test clean

all: $(TARGET)

build/ps5/pad_hook.o: src/cave/pad_hook.S
	mkdir -p build/ps5
	$(CC) -target x86_64-sie-ps5 -fno-pic -fno-pie -c $< -o $@

$(PS5_PAD_H): build/ps5/pad_hook.o tools/gen_cave.py
	$(PYTHON) tools/gen_cave.py $< $@ PAD_HOOK

build/ps5/qnav_hook.o: src/cave/qnav_hook.S
	mkdir -p build/ps5
	$(CC) -target x86_64-sie-ps5 -fno-pic -fno-pie -c $< -o $@

$(PS5_QN_H): build/ps5/qnav_hook.o tools/gen_cave.py
	$(PYTHON) tools/gen_cave.py $< $@ QNAV_HOOK

$(TARGET): src/main.c src/klock.c src/klock.h src/version.h src/qnav_ctrl.h src/cave_find.h src/filters.h src/veh_db.h $(PS5_PAD_H) $(PS5_QN_H)
	$(CC) $(CFLAGS) -Isrc -Ibuild/ps5 -o $@ src/main.c src/klock.c -lkernel_sys -lpthread -lkernel

T := build/test

build/test/pad_hook.o: src/cave/pad_hook.S
	mkdir -p $(T)
	$(HOSTCC) -fno-pic -fno-pie -c $< -o $@

$(TST_PAD_H): build/test/pad_hook.o tools/gen_cave.py
	$(PYTHON) tools/gen_cave.py $< $@ PAD_HOOK

build/test/qnav_hook.o: src/cave/qnav_hook.S
	mkdir -p $(T)
	$(HOSTCC) -fno-pic -fno-pie -c $< -o $@

$(TST_QN_H): build/test/qnav_hook.o tools/gen_cave.py
	$(PYTHON) tools/gen_cave.py $< $@ QNAV_HOOK

$(T)/filters: tests/filters_test.c src/filters.h src/qnav_ctrl.h src/veh_db.h | $(T)
	$(HOSTCC) $(HOSTCFLAGS) -Isrc -o $@ $<

$(T)/cave_find: tests/cave_find_test.c src/cave_find.h | $(T)
	$(HOSTCC) $(HOSTCFLAGS) -Isrc -o $@ $<

$(T)/hooks: tests/hooks_test.c src/qnav_ctrl.h src/cave_find.h $(TST_PAD_H) $(TST_QN_H) | $(T)
	$(HOSTCC) $(HOSTCFLAGS) -fno-sanitize=function -Isrc -Ibuild/test -o $@ $<

$(T):
	mkdir -p $@

test: $(T)/filters $(T)/cave_find $(T)/hooks
	./$(T)/filters
	./$(T)/cave_find
	./$(T)/hooks

clean:
	rm -rf build $(TARGET) SHA256SUMS.txt
