#define main old_main
#include "emotetest.c"
#undef main
int main(){
 boot();cx=720;facing=1;autoAt=1e8;fixed=1;
 for(int n=0;n<16;n++){
  mode=REST;age=0;deadline=8;queueLength=grooming=0;dueG=clockS+1;hover=chaseUntil=0;wake=0;
  for(int i=0;i<500&&plate!=SCRATCH0+n;i++)tick(.016,-800,-800);
  assert(grooming&&plate==SCRATCH0+n);
  if(n%3==0)command(FOOD);
  if(n%3==1){down(cx,baseY-90);up(cx,baseY-90);}
  for(int j=0;j<65;j++)tick(.016,n%3==2?cx:-800,n%3==2?baseY-.41*side:-800);
  assert(!grooming&&!queueLength);
  assert(n%3==0?mode==SNACK:n%3==1?mode==LOVE:mode==LOOK&&looking(oldIndex));
 }
 puts("16 interruptions OK");
 command(NAP);run(-800,-800,(int)(3/.016));assert(mode==DOZE);
 int prev=lungStep,mask=0,loops=0;
 for(int i=0;i<650;i++){
  tick(i%23==0?.29:.052,-800,-800);
  assert(abs(lungStep-prev)<=1&&plate==BREATH0+lungStep);
  mask|=1<<lungStep;if(!lungStep&&prev==1)loops++;prev=lungStep;
 }
 printf("breath %d cycles %x\n",loops,mask);assert(mask==255&&loops>=8);
 command(PET);run(-800,-800,(int)(2/.016));assert(mode==LOVE);
 run(-800,-800,115);assert(mode==REST);
 for(int d=-1;d<=1;d+=2)for(int m=SMALL;m<=LARGE;m++){
  facing=d;command(m);cx=720;autoAt=1e8;
  int max=0,changes=0;prev=0;
  for(int i=0;i<2000;i++){
   tick((i%41==0?.17:.016+(i%3)*.005),cx,baseY-side*.41);
   int delta=abs(tailPose-prev);
   assert(!tailPose||(tailPose>=10&&tailPose<=25));
   assert((prev==0&&tailPose==16)||delta<=1||(delta==2&&prev>=14&&prev<=24&&!(prev&1)&&tailPose>=14&&tailPose<=24));
   assert(tailPose<15||tailPose>23||!(tailPose&1));
   if(prev!=tailPose)changes++;
   prev=tailPose;if(tailPose>max)max=tailPose;
  }
  printf("size %d dir %d changes %d max %d\n",m,d,changes,max);
  assert(changes>70&&max>=19);
  run(-800,-800,(int)(1.45/.016));assert(mode==REST&&!tailPose);
 }
 free(bytes);return 0;
}
