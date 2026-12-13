// A deterministic studio replay of the same tick() and decoded plates as the app.
#define main test_main
#include "test.c"
#undef main
#include <math.h>
enum { W=960,H=540 };
static unsigned char rgb[H][W][3],back[H][W][3];
int main(void){
 boot();autoAt=1e8;cx=720;facing=1;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  double t=y/465.,r=(x-480.)/480.;
  unsigned char *p=back[y][x];
  p[0]=y>=465?215:237+10*t-6*r*r;
  p[1]=y>=465?218:241+7*t-4*r*r;
  p[2]=y>=465?207:236+3*t-3*r*r;
 }
 for(int i=0;i<1260;i++){
  double x=-800,y=-800;
  if(i>=25&&i<290){x=784;y=762;if(i>=132)x=717;if(i>=170)x=654;if(i>=217)y=690;}
  if(i==57)down(x,y);
  if(i==61)up(x,y);
  if(i==340)command(STRETCH);
  if(i==495)command(WALK);
  if(i==660)command(BALL);
  if(i==890)command(FOOD);
  if(i==1190)command(NAP);
  tick(1./60,x,y);
  memcpy(rgb,back,sizeof rgb);
  const unsigned char *src=full_resolution();
  for(int v=0;v<480;v++)for(int u=0;u<480;u++){
   const unsigned char *p=src+4*(v*480+(mirrored()?479-u:u));
   unsigned char *q=rgb[v+45][u+240];
   for(int c=0;c<3;c++)q[c]=p[2-c]+q[c]*(255-p[3])/255;
  }
  if(x>0){
   int px=480+ir((x-cx)*480/side),py=465+ir((y-baseY)*480/side);
   for(int v=py-32;v<=py+32;v++)for(int u=px-32;u<=px+32;u++){
    if(v<0||u<0||v>=H||u>=W)continue;
    double r=hypot(u-px,v-py);
    if(r<7||(i>=61&&i<84&&fabs(r-(i-51))<1.5))memcpy(rgb[v][u],(unsigned char[]){192,77,48},3);
   }
  }
  assert(fwrite(rgb,1,sizeof rgb,stdout)==sizeof rgb);
 }
 free(bytes);return 0;
}
