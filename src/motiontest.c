#define main core_test
#include "test.c"
#undef main
#include <time.h>
int main(void){
 boot();cx=720;facing=1;autoAt=1e8;
 int changed=0;
 int seenHigh=0,seenLow=0;
 for(int i=0;i<181;i++){
  double x=790+150*cycle(i/90.), y=775+120*cycle(i/120.);
  Frame q=tick(1./60,x,y);
  changed+=q.dirty;
  assert(looking(oldIndex)||oldIndex==F_BRIDGE2||queueLength);
  seenHigh|=looking(oldIndex)&&(oldIndex-F_GAZE1)%9<3;seenLow|=looking(oldIndex)&&(oldIndex-F_GAZE1)%9>5;
 }
 printf("181 pointer ticks, %d whole-frame changes\n",changed);
 assert(seenHigh&&seenLow&&changed>1);
 command(CHASE);
 int flips=0;
 for(int i=0;i<240;i++){
  int was=facing;double a=cx;tick(1./60, i<80?1300:i<160?260:620,815);
  assert(absd(cx-a)<side*.031);
  if(was!=facing)flips++;
 }
 assert(flips>0&&flips<=3);command(CHASE);assert(!checked(CHASE));
 printf("turn count %d, speed limit passed\n",flips);
 Ledge list[3]={{{40,25,820,705},83},{{870,337,1420,780},93},{{80,351,640,640},42}};
 surfaces(list,3);environment(area,list[0].box,1);command(PERCH);advance(2.1);
 assert(place==EDGE&&anchorID==93&&baseY==337);
 Ledge temp=list[0];list[0]=list[1];list[1]=temp;
 list[0].box.t+=17;list[0].box.l-=23;
 double before=cx;surfaces(list,3);environment(area,list[0].box,1);advance(.18);
 assert(baseY==354&&absd(cx-before+23)<.01);
 surfaces(list+1,1);environment(area,list[1].box,1);advance(2.2);assert(place==GROUND);
 command(PERCH);advance(2);assert(inside(ledge)&&place==EDGE&&baseY==rail(ledge));
 printf("exposed edge, occlusion, reordering, following, removal, top-aligned windows passed\n");
 free(bytes);return 0;
}
