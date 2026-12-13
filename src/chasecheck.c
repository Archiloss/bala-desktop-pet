#define main original_main
#include "test.c"
#undef main
// Replay the state immediately before a target crosses the running cat.
static void setup(int d,double rate){
 cx=720;facing=d;mode=DASH;age=0;deadline=31;chaseUntil=clockS+30;
 speed=rate;gait=.41349;queueLength=0;turnWait=brakeDrift=0;
 tick(0,cx+d*450,818);
}
static void sample(double dt,double x){
 int prev=oldIndex,d=oldFacing;Frame z=tick(dt,x,818);
 assert(z.size==260&&baseY==870);
 assert(oldFacing==d||prev==F_BRIDGE9);
}
int main(void){
 boot();autoAt=1e8;
 int count=0;
 int dist[]={15,61,64,87,106,108,182,385};
 for(int d=-1;d<=1;d+=2)for(int j=0;j<8;j++)for(int a=0;a<3;a++){
  setup(d,a==0?.3:a==1?.6625:1.42);
  double x=cx-d*dist[j],peak=0;
  for(int i=0;i<55;i++){
   sample((i%3==0?.032:.016),x);
   peak=max2(peak,(cx-720)*d);
   if(dist[j]<107)assert(absd((cx-720)*d-peak)<.001);
  }
  assert(oldFacing==(dist[j]<63?d:-d));
  assert(peak<26&&((dist[j]<107)||peak-(cx-720)*d>4));
  count++;
 }
 for(int i=0;i<6;i++){
  setup(1,1.42);
  for(int k=0;k<10+i;k++)sample(.016,160);
  assert(queueLength);int d=oldFacing;
  down(cx,baseY-110);move_pet(cx+12,baseY-110);
  assert(mode==HELD&&!queueLength&&facing==d&&!checked(CHASE));
  up(cx+12,baseY-110);advance(2.2);
 }
 printf("%d close/remote reversals and 6 drag interruptions passed\n",count);
 free(bytes);
}
