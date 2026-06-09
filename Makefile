CC     = gcc
CFLAGS = -O3 -Wall
LDLIBS = -lm
SDL    = $(shell sdl2-config --cflags --libs)

caster: caster.c
	$(CC) $(CFLAGS) caster.c -o caster $(SDL) $(LDLIBS)

run: caster
	./caster

clean:
	rm -f caster

.PHONY: run clean
