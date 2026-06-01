# Raycaster

DOOM-style raycaster rendered as ASCII, in C.

A small, self-contained demo written in **pure C** — no external libraries,
just the standard library and POSIX. Part of the [Corg-Labs](https://github.com/Corg-Labs)
collection of single-file C programs.

---

## How It Works

1. A ray is cast per screen column across the field of view
2. Each ray steps forward until it hits a wall on the grid map
3. Wall slice height is inverse to distance (with fisheye fix)
4. Distance is mapped to a shading character ramp

---

## Build

```
gcc caster.c -o caster -lm
```

## Run

```
./caster
```

## Controls

**W/S** move, **A/D** turn, **q** to quit.
