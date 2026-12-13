#define main original_main
#include "test.c"
#undef main
static void lookAt(double x,double y,double dt){
 int k=oldIndex;Frame z=tick(dt,cx+side*x,baseY+side*(y-.414));
 assert(z.size==side&&baseY==870&&cx==720&&oldFacing==facing);
 if(looking(k)&&looking(oldIndex)){
  int j=(k-F_GAZE1)%9,l=(oldIndex-F_GAZE1)%9;
  assert(abs(j%3-l%3)<=1&&abs(j/3-l/3)<=1);
 }
}
int main(void){
 boot();cx=720;autoAt=1e8;
 int n=0;
 for(int d=-1;d<=1;d+=2){
  facing=d;
  for(int size=SMALL;size<=LARGE;size++){
   command(size);
   for(int i=0;i<2;i++)for(int j=0;j<9;j++){
    int x=j%3-1,y=j/3-1;
    double r=i?.285:.093;
    for(int k=0;k<32;k++)lookAt(r*x,r*y,.016);
    int target=(i||j==4?F_GAZE5:F_SOFT5)+y*3+x*d;
    assert(oldIndex==target);n++;
   }
   for(int i=0;i<180;i++)lookAt(.35,.04,.017);
   for(int i=0;i<180;i++){lookAt(.35,.145+.002*(i%3-1),.02);assert(oldIndex==F_GAZE5+d);}
   for(int i=0;i<55;i++)lookAt(-.35,.04,.016);
   assert(oldIndex==F_GAZE5-d);
   advance(1.4);assert(mode==REST&&oldIndex==F_BRIDGE2&&!queueLength);
  }
  command(NORMAL);
  if(d<0){facing=1;act(LOOK,2);advance(.65);}
 }
 command(STAY);
 for(int j=0;j<50;j++)lookAt(-.26,-.33,.015);
 assert(oldIndex==F_GAZE1);
 down(cx,baseY-90);move_pet(cx+10,baseY-90);assert(mode==HELD&&!queueLength);
 up(cx+10,baseY-90);
 printf("%d gaze targets at three sizes and two facings, jitter, release, lock and drag passed\n",n);
 free(bytes);
}
