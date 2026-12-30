CC = gcc-13
LDLIBS = -lcrypto
CFLAGS = -O3 -std=c17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Wformat=2 -Werror
a008782: a008782.c Makefile
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LDFLAGS) $(LDLIBS) -o $@
check: a008782
	./a008782 check
.PHONY: check
