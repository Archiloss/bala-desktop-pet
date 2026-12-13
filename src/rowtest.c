#define main fixture_main
#include "test.c"
#undef main
static void row(double x,double y,int n,int locked){
 for(int i=0;i<n;i++){
  int k=oldIndex;
  tick(.016,ir(cx+facing*side*(.245+x)),ir(baseY+side*(y-.399)));
  if(profile(k)&&profile(oldIndex)){
   int a=k-F_PROFILE1,b=oldIndex-F_PROFILE1;
   assert(abs(a%3-b%3)+abs(a/3-b/3)<=1);
   if(locked)assert(b/3==1+locked);
  }
 }
}
int main(void){
 boot();fixed=1;cx=720;autoAt=1e8;
 for(int d=-1;d<=1;d+=2)for(int s=SMALL;s<=LARGE;s++){
  for(int i=0;i<90;i++)tick(.02,-500,-500);
  facing=d;command(s);tick(.025,-500,-500);row(0,0,32,0);
  for(int h=-1;h<=1;h+=2){
   row(-.21,.27*h,30,0);assert(oldIndex==F_PROFILE4+3*h);
   row(.23,.29*h,4,h);assert(oldIndex==F_PROFILE5+3*h);
   row(.23,.29*h,4,h);assert(oldIndex==F_PROFILE6+3*h);
   row(-.25,.23*h,4,h);assert(oldIndex==F_PROFILE5+3*h);
   row(0,-.31*h,4,0);assert(oldIndex==F_PROFILE5);
   row(0,-.31*h,4,0);assert(oldIndex==F_PROFILE5-3*h);
  }
 }
 puts("Same-row, mid-turn pitch reversal, three sizes and both facings OK");
 free(bytes);
}
