/* caster.c - DOOM-style raycaster rendered as ASCII. Auto-walks a map;
 * WASD to steer/move, q to quit. Build: gcc caster.c -o caster -lm */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>

#define W 90
#define H 38

static const char *MAP[]={
 "################",
 "#..............#",
 "#..##....####..#",
 "#..#........#..#",
 "#..#..####..#..#",
 "#.....#..#.....#",
 "#..####..####..#",
 "#..............#",
 "#..##......##..#",
 "#...#......#...#",
 "#..............#",
 "################"};
#define MH 12
#define MW 16

static struct termios orig;
static void raw_on(void){ tcgetattr(0,&orig); struct termios t=orig;
    t.c_lflag&=~(ICANON|ECHO); tcsetattr(0,TCSANOW,&t);
    fcntl(0,F_SETFL,fcntl(0,F_GETFL)|O_NONBLOCK); }
static void raw_off(void){ tcsetattr(0,TCSANOW,&orig); printf("\033[?25h"); }

static int wall(double x,double y){
    int ix=(int)x,iy=(int)y;
    if(ix<0||iy<0||ix>=MW||iy>=MH) return 1;
    return MAP[iy][ix]=='#';
}
int main(void){
    double px=2.5,py=2.5,dir=0;
    const double fov=1.0;
    const char *grad="@%#*+=-:. ";
    raw_on(); printf("\033[2J\033[?25l");
    int run=1;
    static char buf[H][W+1];
    while(run){
        char c; while(read(0,&c,1)==1){
            if(c=='a')dir-=0.15; else if(c=='d')dir+=0.15;
            else if(c=='w'){ double nx=px+cos(dir)*0.2,ny=py+sin(dir)*0.2; if(!wall(nx,py))px=nx; if(!wall(px,ny))py=ny; }
            else if(c=='s'){ double nx=px-cos(dir)*0.2,ny=py-sin(dir)*0.2; if(!wall(nx,py))px=nx; if(!wall(px,ny))py=ny; }
            else if(c=='q')run=0;
        }
        for(int col=0;col<W;col++){
            double ra=dir-fov/2+fov*col/W;
            double dist=0; int hit=0;
            double sx=cos(ra),sy=sin(ra);
            while(dist<20&&!hit){ dist+=0.05; if(wall(px+sx*dist,py+sy*dist))hit=1; }
            dist*=cos(ra-dir);                  /* fisheye fix */
            int h=(int)(H/ (dist+0.0001));
            if(h>H)h=H;
            int top=(H-h)/2, bot=top+h;
            int shade=(int)(dist*0.9); if(shade>9)shade=9; if(shade<0)shade=0;
            for(int y=0;y<H;y++){
                char ch;
                if(y<top) ch=' ';
                else if(y>=bot) ch=(y> (H*3/4))?'.':',';
                else ch=grad[shade];
                buf[y][col]=ch;
            }
        }
        for(int y=0;y<H;y++) buf[y][W]='\0';
        printf("\033[H");
        for(int y=0;y<H;y++){ fputs(buf[y],stdout); putchar('\n'); }
        printf(" WASD to move/turn, q to quit\n");
        fflush(stdout);
        usleep(33000);
    }
    raw_off(); printf("\033[2J\033[H");
    return 0;
}
