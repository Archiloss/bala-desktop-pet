// Run in a private process. This harness has no desktop or input privileges.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "pet.c"
static RectD area={0,24,1440,870},win={110,380,990,810};
static unsigned char *bytes;
static void boot(void){
 FILE *in=fopen("atlas.bin","rb");assert(in);
 fseek(in,0,SEEK_END);size_t len=ftell(in);rewind(in);
 bytes=malloc(len);assert(fread(bytes,1,len,in)==len);fclose(in);
 assert(!start_pet(bytes,len-1,area,1));
 assert(start_pet(bytes,len,area,1));environment(area,win,1);
}
#include "quick.h"
static int halfNow(void){return plate>=SWISH0?(plate-SWISH0)/(18*SWISH_N)==1:plate>=HALF_START&&plate<SCRATCH0;}
static int shutNow(void){
 if(plate>=SWISH0)return (plate-SWISH0)/(18*SWISH_N)==2;
 if(plate>=HALF_START)return 0;
 if(plate>=TAIL_START)return (plate-TAIL_START)%6>=3;
 return plate>=111;
}
static void run(double x,double y,int n){
 for(int i=0;i<n;i++){
  tick(.016,x,y);
  assert(plate>=0&&plate<PLATES);
 }
}
int main(void){
 boot();autoAt=1e8;
 Quick q={0};q.open=1;assert(idQ(&q,5)==PET);
 int count=0;
 for(int d=-1;d<=1;d+=2)for(int size=SMALL;size<=LARGE;size++)for(int sideOn=0;sideOn<2;sideOn++){
  cx=720;facing=d;command(size);run(-500,-500,140);
  double x=cx+side*d*(sideOn?.26:0),y=baseY-side*.405;
  run(x,y,72);assert(sideOn?profile(oldIndex):looking(oldIndex));
  for(int menu=0;menu<2;menu++){
   assert(hit((int)(x-f.x),(int)(y-f.y)));
   if(menu)command(idQ(&q,5));
   else {down(x,y);run(x,y,3);up(x,y);}
   run(x,y,8);assert(halfNow());
   run(x,y,28);assert(shutNow());
   run(x,y,28);assert(halfNow());
   run(x,y,20);assert(!shutNow()&&!halfNow()&&tracking(oldIndex));count++;
  }
  if(!sideOn){
   int mask=0,blinks=0,last=0;
   for(int i=0;i<1360;i++){
    run(x,y,1);mask|=1<<tailPose;if(!last&&shutNow())blinks++;last=shutNow();
   }
   assert((mask&0x1557800)==0x1557800&&!(mask&0xaa8000)&&blinks>=2);
  }
 }
 printf("%d touch + menu cases half / closed / half / open, tracking intact. Tail and spontaneous blink OK\n",count);
 int actions[]={STRETCH,FOOD,TOY,BALL};
 for(int j=0;j<4;j++){
  run(-500,-500,160);command(actions[j]);int shut=0;
  for(int i=0;i<310;i++){run(-500,-500,1);if(!queueLength&&mode!=REST&&(shutNow()||halfNow()))shut++;}
  printf("action %d expression ticks %d\n",actions[j],shut);assert(shut>5);
 }
 free(bytes);return 0;
}
