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

## Tutorial

This tutorial walks through the core concepts and code in `caster.c` so you can understand exactly how a DOOM-style raycaster works — and adapt it yourself.

### 1. The Map and the World

The world is a 2-D grid of characters stored as a plain array of strings. A `#` is a solid wall; `.` is open space.

```c
static const char *MAP[]={
 "################",
 "#..............#",
 "#..##....####..#",
 /* ... */
 "################"};
#define MH 12
#define MW 16
```

`MH` and `MW` define the grid dimensions. The helper `wall()` looks up whether a given world-space coordinate lands on a wall:

```c
static int wall(double x,double y){
    int ix=(int)x,iy=(int)y;
    if(ix<0||iy<0||ix>=MW||iy>=MH) return 1;
    return MAP[iy][ix]=='#';
}
```

Out-of-bounds coordinates are treated as walls so the player can never escape the map.

### 2. Player State and the Frame Buffer

The player is represented by a position `(px, py)` and a look direction angle `dir` (in radians). The screen is `W×H` characters wide and tall:

```c
#define W 90
#define H 38

double px=2.5,py=2.5,dir=0;
static char buf[H][W+1];
```

`buf` is a 2-D character array that is filled column by column each frame and then printed in one pass. Writing to a buffer first avoids flickering from partial screen updates.

### 3. Reading Input Without Blocking

The terminal is switched into raw, non-blocking mode so `read()` returns immediately whether or not a key is pressed:

```c
static void raw_on(void){ tcgetattr(0,&orig); struct termios t=orig;
    t.c_lflag&=~(ICANON|ECHO); tcsetattr(0,TCSANOW,&t);
    fcntl(0,F_SETFL,fcntl(0,F_GETFL)|O_NONBLOCK); }
```

In the game loop, keys are drained with a `while(read(...)==1)` loop. `a`/`d` rotate the direction angle; `w`/`s` move along the current direction, checking `wall()` independently on each axis to allow sliding along walls:

```c
else if(c=='w'){ double nx=px+cos(dir)*0.2,ny=py+sin(dir)*0.2;
    if(!wall(nx,py))px=nx; if(!wall(px,ny))py=ny; }
```

### 4. Casting Rays Across the Field of View

One ray is cast for every screen column. The ray angle is spread evenly across the horizontal field of view (`fov = 1.0` radian):

```c
for(int col=0;col<W;col++){
    double ra=dir-fov/2+fov*col/W;
    double dist=0; int hit=0;
    double sx=cos(ra),sy=sin(ra);
    while(dist<20&&!hit){ dist+=0.05; if(wall(px+sx*dist,py+sy*dist))hit=1; }
```

Each ray steps in increments of 0.05 world units along its direction until it strikes a wall or exceeds the maximum range of 20 units.

### 5. The Fisheye Correction

Naively using the straight-line ray distance produces a "fisheye" bulge because peripheral rays travel farther to reach the same wall. Projecting back onto the view plane fixes it:

```c
dist*=cos(ra-dir);   /* fisheye fix */
```

Multiplying by the cosine of the angular offset between the ray and the viewing direction converts slant distance to perpendicular (planar) distance, giving correct, undistorted perspective.

### 6. Projecting the Wall Slice

Perpendicular distance is inversely proportional to apparent wall height — close walls look tall, far walls look short:

```c
int h=(int)(H/ (dist+0.0001));
if(h>H)h=H;
int top=(H-h)/2, bot=top+h;
```

The tiny epsilon `0.0001` prevents a division-by-zero when `dist` is essentially zero. `top` and `bot` mark the vertical span of the wall slice, centred on screen.

### 7. Shading and Filling the Column

Distance is mapped to an index into a ten-character gradient string to fake lighting — nearer walls use denser characters, far walls use sparser ones:

```c
const char *grad="@%#*+=-:. ";
int shade=(int)(dist*0.9); if(shade>9)shade=9; if(shade<0)shade=0;
for(int y=0;y<H;y++){
    char ch;
    if(y<top) ch=' ';
    else if(y>=bot) ch=(y> (H*3/4))?'.':',';
    else ch=grad[shade];
    buf[y][col]=ch;
}
```

Pixels above the wall slice are blank sky (` `). Pixels below are floor — `,` near the camera and `.` farther away, splitting at three-quarters of the screen height. The finished buffer is flushed to the terminal once per frame with `\033[H` (cursor-home) so the previous frame is overwritten in place.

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
