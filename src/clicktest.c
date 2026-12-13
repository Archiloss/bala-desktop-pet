// Exercise real down/up edges. A click is legal only on visible alpha.
#define main original_main
#include "test.c"
#undef main
static void runAt(double x,double y,int n){
 for(int i=0;i<n;i++)tick(.016,x,y);
}
static void touch(double x,double y){
 assert(hit((int)(x-f.x),(int)(y-f.y)));
 down(x,y);runAt(x,y,4);up(x,y);tick(0,x,y);
}
int main(void){
 boot();cx=720;autoAt=1e8;
 int targets=0,slowest=0;
 for(int d=-1;d<=1;d+=2){
  if(d!=facing){facing=d;act(LOOK,2);advance(1.6);}
  for(int size=SMALL;size<=LARGE;size++){
   command(size);advance(1.2);
   double eye=cx+d*.277*side,h=baseY-.387*side;
   assert(mode==REST);
   touch(eye,h);assert(mode==LOVE&&profile(oldIndex));
   for(int i=0;i<170;i++){
    tick(.016,eye,h);assert(profile(oldIndex)&&facing==d);
   }
   assert(mode==LOOK&&oldIndex==F_PROFILE5);
   touch(eye,h);assert(oldIndex==F_PROFILE5);
   for(int i=0;i<9;i++){
    int k=(i*5)%9,xx=k%3-1,yy=k/3-1;
    double x=cx+side*d*(.245+xx*.25),y=baseY+side*(-.4+yy*.26);
    int last=oldIndex,ms=0;
    for(int j=0;j<28;j++){
     int dt=12+((j*7+i*3)%17);
     Frame v=tick(dt*.001,x+(j%3-1),y);
     assert(profile(oldIndex)&&v.size==side&&oldFacing==d&&cx==720);
     int a=last-F_PROFILE1,b=oldIndex-F_PROFILE1;
     assert(abs(a/3-b/3)+abs(a%3-b%3)<=1);
     if(oldIndex!=F_PROFILE1+k)ms+=dt;
     last=oldIndex;
    }
    if(ms>slowest)slowest=ms;
    assert(oldIndex==F_PROFILE1+k);targets++;
   }
   advance(1.6);assert(mode==REST&&!queueLength);
   runAt(eye,h,36);assert(oldIndex==F_PROFILE5);
   advance(1.6);assert(mode==REST);
   runAt(cx,h,36);assert(looking(oldIndex));
   touch(cx,h);
   for(int i=0;i<150;i++){
    tick(.016,cx+(i<75?-1:1)*.31*side,h);
    assert(looking(oldIndex));
    if(i==74||i==149)assert(oldIndex==F_GAZE5+(i==74?-1:1)*d);
   }
   runAt(cx,h,32);touch(cx,h);runAt(cx,h,7);touch(cx,h);
   assert(mode==PLAY);runAt(cx,h,275);
   assert(mode==LOOK&&looking(oldIndex));
   command(CHASE);runAt(cx,h,55);assert(checked(CHASE));
   touch(cx,h);assert(checked(CHASE));
   command(CHASE);assert(!checked(CHASE));advance(1.9);
   down(cx,h);move_pet(cx+16,h);assert(drag&&mode==HELD);
   up(cx+16,h);assert(mode==FLY);runAt(736,h,144);
   assert(!drag&&!pressed&&tracking(oldIndex));cx=720;advance(1.8);
  }
 }
 printf("%d side targets, worst pre-target time %d ms; front, side, double, chase, drag and release OK\n",targets,slowest);
 free(bytes);return 0;
}
