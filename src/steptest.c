#define main original_main
#include "test.c"
#undef main
int main(void){
 boot();autoAt=1e8;work.r=16000;
 int loops=0;
 for(int d=-1;d<=1;d+=2)for(int m=STRIDE;m<=DASH;m++)for(int t=0;t<3;t++){
  queueLength=0;cx=8000;facing=d;mode=m;deadline=30;age=0;speed=0;gait=.2;
  chaseUntil=m==DASH?clockS+20:0;
  int prev=-1,steps=0;
  for(int i=0;i<450;i++){
   double dt=t==0?.015:t==1?.025:.012+.003*(i%7);
   double before=cx;
   Frame q=tick(dt,cx+d*540,808);
   assert(oldFacing==d&&q.size==260&&d*(cx-before)>0);
   int k=oldIndex-F_PASS8;
   assert(k>=0&&k<16);
   if(prev>=0&&k!=prev){
    assert(k==(prev+1)%16);
    steps++;
    if(k==0)loops++;
   }
   prev=k;
  }
  assert(steps>=64);
 }
 printf("%d cycle boundaries at mixed refresh rates, both directions and speeds. No reversed or skipped frames\n",loops);
 free(bytes);
}
