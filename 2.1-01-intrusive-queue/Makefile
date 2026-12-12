CC := gcc
CPPFLAGS := -Iinclude -Istudent
CFLAGS := -std=gnu11 -O0 -g3 -fno-omit-frame-pointer -Wall -Wextra -Werror
SAN := -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie
DEPS := include/lab.h student/owner.h student/queue.c Makefile
.PHONY: all smoke test wide sanitize trace syscall asm expand grade

all: build/demo build/check

grade: all build/demo-wide build/check-wide build/check-san
	bash tools/grade.sh

build:
	mkdir -p $@

build/demo build/demo-wide: tools/demo.c $(DEPS) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(if $(findstring wide,$@),-DLAB_WIDE) $< student/queue.c -o $@

build/check build/check-wide build/check-san: tests/check.c $(DEPS) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(if $(findstring wide,$@),-DLAB_WIDE) $(if $(findstring san,$@),$(SAN)) $< student/queue.c -o $@

smoke: all build/demo-wide build/check-wide build/check-san
	./build/demo --layout
	./build/demo-wide --layout
	./build/check infra
	./build/check-wide infra
	ASAN_OPTIONS=detect_leaks=1 ./build/check-san infra
	objdump -d --disassemble=recover build/demo | grep '<recover>:'
	gdb -q -nx -batch -ex 'set disable-randomization off' -ex 'break main' -ex 'run --layout' -ex 'ptype /o struct job' -ex 'continue' ./build/demo

test: build/check
	./build/check

wide: build/check-wide build/demo-wide
	./build/check-wide
	./build/demo-wide

sanitize: build/check-san
	ASAN_OPTIONS=detect_leaks=1 ./build/check-san

trace: build/demo
	gdb -q -nx -batch -x tools/trace.gdb ./build/demo

syscall: build/demo
	gdb -q -nx -batch -x tools/syscall.gdb ./build/demo

asm: build/demo build/demo-wide
	objdump -d -S -Mintel --disassemble=dispatch build/demo
	objdump -d -S -Mintel --disassemble=recover build/demo
	objdump -d -S -Mintel --disassemble=recover build/demo-wide

expand: | build
	$(CC) $(CPPFLAGS) -std=gnu11 -E -P student/queue.c -o build/demo.i
	grep -A8 'struct job \*recover(' build/demo.i
