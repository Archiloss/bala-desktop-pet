#define main ignored
#include "emotetest.c"
#undef main
int main(int argc,char**argv){
 boot();cx=720;facing=1;fixed=1;autoAt=dueG=deadline=1e8;
 int k=atoi(argv[1]);double x=cx,y=baseY-side*.41,dt=.016;
 if(k==0)x=-800;
 if(k==1)x+=side*.27;
 if(k==3){down(x,y);move_pet(x+=24,y-=20);}
 if(k==4)command(CHASE);
 if(k==5)down(x,y);
 if(k==6)command(NAP);
 if(k==7)command(STRETCH);
 if(k==8)command(FOOD);
 if(k==9)command(TOY);
 if(k==10)command(BALL);
 if(k>=7)x=-800;
 double last=0,max=0,gap=0;int prev=-1,n=0,steps=0,t=0,eyes=0;double at=0;
 while(clockS< (k==4?29:24)){
  Frame f=tick(dt,x,y);dt=f.delay*.001;
  if(k>=7&&mode==REST)break;
  if(plate!=prev){double d=clockS-last;if(d>max)max=d;last=clockS;prev=plate;n++;}
  if(halfNow())eyes++;
  if(t!=tailPose){if(t>=10&&tailPose>=10&&clockS-at<.15){steps++;gap+=clockS-at;}at=clockS;t=tailPose;}
 }
 printf("%d changes %d longest %.3f half %d swing %d avg %.1fms\n",k,n,max>clockS-last?max:clockS-last,eyes,steps,steps?gap*1000/steps:0);
 free(bytes);
}
