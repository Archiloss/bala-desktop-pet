#define main smoke_main
#include "test.c"
#undef main
#include "quick.h"
int main(int argc,char**argv){
 boot();int n=0;
 static unsigned img[BW*QFULL*2];
 for(int ratio=100;ratio<=300;ratio+=25)for(int where=0;where<9;where++){
  Quick q;int x=(where%3)*825-1900,y=where/3*395;
  assert(placeQuick(&q,(RectD){-1920,0,0,1080},(RectD){x,y,x+210,y+160},ratio*.01));
  int xx=q.x,yy=q.y,hh=q.h;
  toggleQ(&q);
  assert(q.x>=-1920&&q.y>=0&&q.x+q.w<=0&&q.y+q.h<=1080);
  if(argc==2&&ratio==100&&(where==1||where==7)){
   paintQ(&q,img,BW,QFULL*2);
   fwrite(img,1,sizeof img,stdout);
   toggleQ(&q);paintQ(&q,img,BW,BH);fwrite(img,4,BW*BH,stdout);toggleQ(&q);
  }
  int done[17]={0};
  for(int i=0;i<16;i++){
   int u,v,w,h;cellQ(&q,i,&u,&v,&w,&h);u=u*q.w/QW;v=v*q.h/QFULL;
   assert(buttonQ(&q,u,v)==i);
   pressQ(&q,u,v);moveQ(&q,u+q.w/10,v);assert(!releaseQ(&q,u,v));
   pressQ(&q,u,v);int id=releaseQ(&q,u,v);assert(id==idQ(&q,i)&&!releaseQ(&q,u,v));
   assert(id>0&&id<=16&&!done[id]);done[id]=1;n++;
  }
  toggleQ(&q);assert(q.x==xx&&q.y==yy&&q.h==hh&&!q.open);
 }
 if(argc==1)printf("%d expanded buttons at nine scales and nine anchors. Cancellation and collapse OK\n",n);
 free(bytes);
}
