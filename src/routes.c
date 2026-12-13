#define main original_main
#include "test.c"
#undef main
static void show(int poseID,int sign){
 shownPose=poseID;oldIndex=poseID;oldFacing=sign;
}
int main(void){
 boot();Frame z=tick(.015,-800,-800);assert(z.dirty&&hit(130,155));
 int actions[]={SNACK,PLAY,YARN,DASH,LOOK,DOWN,REACH,FLY};
 int cases=0,peak=0;
 for(int k=0;k<PLATES;k++){
  if(k>=F_SLEEP2&&k<=F_SLEEP9)continue;
  for(int sign=-1;sign<=1;sign+=2)for(int d=-1;d<=1;d+=2)for(int j=0;j<8;j++){
   show(k,sign);queueLength=1;
   connect(PLAY,actions[j],d);
   assert(queueLength<ROUTE_CAP);
   int prev=k,s=sign;
   for(int h=0;h<=queueLength;h++){
    int id=h<queueLength?pendingFrames[h]:firstPose(actions[j]);
    int dir=h<queueLength?pendingDir[h]:d;
    if(dir!=s)assert(prev==F_BRIDGE9);
    if(prev>=F_BALL2&&prev<=F_BALL9)assert(id==prev-1);
    if(prev==F_MEAL9)assert(id==F_MEAL7);
    if(prev==F_PLAY9)assert(id==F_PLAY8);
    if(prev==F_PLAY8)assert(id==F_PLAY7);
    if(prev>=F_PLAY2&&prev<=F_PLAY6)assert(id==prev-1);
    if(prev>=F_MEAL4&&prev<=F_MEAL7)assert(id==F_MEAL3);
    if(prev==F_MEAL3)assert(id==F_MEAL2);
    if(prev==F_MEAL2)assert(id==F_MEAL1);
    assert(id>=0&&id<PLATES);
    prev=id;s=dir;
   }
   if(queueLength>peak)peak=queueLength;
   cases++;
  }
 }
 printf("%d interruption paths, max %d poses, no side swap outside front plate\n",cases,peak);
 show(F_BALL9,1);queueLength=0;mode=YARN;facing=1;
 command(FOOD);tick(.18,1000,810);assert(oldIndex==F_BALL8);
 command(TOY);tick(.13,1000,810);assert(oldIndex==F_BALL7);
 command(CHASE);tick(.04,100,810);assert(oldIndex==F_BALL6);
 command(NAP);tick(.025,100,820);assert(oldIndex==F_BALL5);
 command(FOOD);tick(.032,100,820);assert(oldIndex==F_BALL4);
 for(int i=0;i<60;i++)tick(.016,100,820);
 assert(mode==SNACK&&!queueLength);
 puts("Late timers, chained interruption, canceled nap, first frame passed");
 free(bytes);return 0;
}
