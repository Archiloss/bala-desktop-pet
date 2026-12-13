// Full side gaze remains responsive when one coordinate straddles a seam.
#define main fixture_main
#include "test.c"
#undef main
static void sample(double x,double y){
 int k=oldIndex;
 Frame q=tick(.016,ir(cx+facing*side*(.245+x)),ir(baseY+side*(y-.399)));
 assert(q.size==side&&oldFacing==facing);
 if(profile(k)&&profile(oldIndex)){
  int a=k-F_PROFILE1,b=oldIndex-F_PROFILE1;
  assert(abs(a%3-b%3)+abs(a/3-b/3)<=1);
 }
}
int main(void){
 boot();fixed=1;cx=720;autoAt=1e8;
 for(int d=-1;d<=1;d+=2)for(int s=SMALL;s<=LARGE;s++){
  for(int j=0;j<110;j++)tick(.016,-500,-500);
  facing=d;command(s);tick(.016,-500,-500);
  for(int i=0;i<50;i++)sample(0,0);
  assert(oldIndex==F_PROFILE5);
  for(int j=0;j<3;j++){
   for(int i=0;i<50;i++){
    double e=(i%4<2?1:-1)/side;
    sample(.104+e,j==1?-.26:.32);
    if(i>=18)assert(oldIndex==(j==1?F_PROFILE2:F_PROFILE8));
   }
  }
  for(int i=0;i<30;i++){
   sample(.22,.32);assert(oldIndex>=F_PROFILE7);
  }
  assert(oldIndex==F_PROFILE9);
  for(int i=0;i<32;i++)sample(0,0);
  for(int j=0;j<3;j++)for(int i=0;i<50;i++){
   sample(j==1?-.24:.23,.149+(i%4<2?1:-1)/side);
   if(i>=18)assert(oldIndex==(j==1?F_PROFILE4:F_PROFILE6));
  }
 }
 puts("Side gaze seam, no extra nod, three sizes, two facings OK");
 free(bytes);
}
