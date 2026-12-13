#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "pet.c"
#include "quick.h"
int main(void){
 static unsigned image[1600*1600];int n=0;
 for(int dpi=96;dpi<=288;dpi+=4){
  double scale=dpi/96.;
  for(int h=ir(82*scale)+2*ir(3*scale);h<=ir(242*scale)+1;h+=3){
   Quick q;RectD a={0,0,ir(1400*scale),h};
   if(!placeQuick(&q,a,(RectD){450,0,600,h},scale))continue;
   for(int bot=0;bot<=1;bot++){
    q.above=bot;q.y=q.homeY=q.fullY+(bot?q.fullH-q.h:0);
    Quick p=q;toggleQ(&p);
    for(int i=0;i<5;i++)for(int y=0;y<q.h;y++){
     int x=(37+54*i)*p.w/QW;
     assert(buttonQ(&q,x,y)==buttonQ(&p,x,q.y-p.y+y));
    }
    for(int i=0;i<16;i++){
     int x,y,w,hh;cellQ(&p,i,&x,&y,&w,&hh);
     x=x*p.w/QW;y=y*p.h/QFULL;
     pressQ(&p,x,y);assert(releaseQ(&p,x,y)==idQ(&p,i));
    }
    if(h%53==0){paintQ(&p,image,p.w,p.h);paintQ(&q,image,q.w,q.h);}
    n++;
   }
  }
 }
 printf("compressed and fractional layouts %d OK\n",n);
}
