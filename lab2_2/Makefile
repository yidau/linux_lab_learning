CC := gcc
arch := x86_64-linux-gnu
lib := .deps/usr/lib/$(arch)
CFLAGS := -std=gnu11 -g3 -O0 -fno-omit-frame-pointer -Wall -Wextra -Werror -pthread
CPPFLAGS := -isystem .deps/usr/include/$(arch) -isystem .deps/usr/include
LDLIBS := -L$(lib) -Wl,-rpath,'$$ORIGIN/$(lib)' -lurcu-memb

.PHONY: all deps smoke count life grade
all: check

deps:
	@set -eu; mkdir -p .deps; cd .deps; \
	if test ! -f usr/lib/$(arch)/liburcu-memb.so || test ! -f usr/include/$(arch)/urcu.h; then \
	    apt-get download liburcu-dev liburcu8; \
	    for f in liburcu-dev_*_amd64.deb liburcu8_*_amd64.deb; do dpkg-deb -x "$$f" .; done; \
	fi; \
	test -f usr/lib/$(arch)/liburcu-memb.so; test -f usr/include/$(arch)/urcu.h; \
	echo 'OK local liburcu'

check: lab.c lab.h test.c
	$(CC) $(CPPFLAGS) $(CFLAGS) lab.c test.c -o $@ $(LDLIBS)

smoke count life: check
	@timeout 10s ./check $@

grade: check
	@n=0; for t in count life; do \
	    if timeout 10s ./check $$t; then n=$$((n+1)); fi; \
	done; echo "Checks: $$n/2"; test $$n -eq 2
