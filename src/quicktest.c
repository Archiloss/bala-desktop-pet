#define main original_main
#include "test.c"
#undef main
#include "quick.h"
#include <time.h>
static void collect(const int *ids,int *v){
 for(int i=0;i<menuCountQ(ids);i++){
  int id=ids[i];if(!id)continue;
  if(id==EXTRAS)collect(playIDs,v);
  else if(id==SETTINGS)collect(settingsIDs,v);
  else {assert(id>=1&&id<=15);v[id]++;}
 }
}
static void menuTest(void){
 int a[16]={0},b[16]={0};
 for(int i=0;i<4;i++)a[primaryIDs[i]]++;
 collect(otherIDs,a);collect(trayIDs,b);
 for(int i=1;i<=15;i++)assert(a[i]==1&&b[i]==1);
 assert(primaryIDs[4]==MORE&&menuCountQ(trayIDs)==9);
 Quick q;
 assert(placeQuick(&q,area,(RectD){345,470,588,680},1));
 assert(q.hot==-1&&idQ(&q,q.hot)==0);
 assert(keyQ(&q,-1)==4&&keyQ(&q,1)==0);
 assert(idQ(&q,0)==FOOD&&idQ(&q,1)==TOY&&idQ(&q,2)==CHASE&&idQ(&q,3)==NAP);
 command(CHASE);assert(placeQuick(&q,area,win,1)&&q.chase);
 command(idQ(&q,2));assert(!checked(CHASE));
 command(NAP);advance(2);assert(placeQuick(&q,area,win,1)&&q.sleep);
 command(idQ(&q,3));advance(1.8);assert(!checked(NAP)&&mode==LOVE);
 assert(!placeQuick(&q,(RectD){0,0,230,140},(RectD){0,0,200,130},1));
 assert(rightClickQ(0,4,0,0,1)&&!rightClickQ(0,7,0,0,1));
}
int main(void){
 boot();menuTest();
 int idx,dim,sign,l,t,w,h,locus,scale100,slot,gesture,delta,jitter;
 int count=0,above=0,below=0,left=0,right=0,fallback=0,triggers=0,cancel=0;
 unsigned out[BW*BH];double layout=0,paint=0;
 while(scanf("%d%d%d%d%d%d%d%d%d%d%d%d%d",&idx,&dim,&sign,&l,&t,&w,&h,&locus,&scale100,&slot,&gesture,&delta,&jitter)==13){
  assert(idx>=0&&idx<PLATES&&dim>0&&dim<=MAXDIM&&slot>=0&&slot<5);
  render(idx,sign,dim);
  int x=l+(w-dim)*(locus%3)/2,y=t+(h-dim)*(locus/3)/2;
  Frame frame={x,y,dim,0,1,(Byte*)pixels};
  RectD a={l,t,l+w,t+h};
  Quick q;double s=scale100*.01;
  clock_t start=clock();RectD cat=catBox(frame);
  int ok=placeQuick(&q,a,cat,s);
  layout+=clock()-start;count++;
  if(!ok){
   int gap=ir(s*3),ww=ir(s*QW),hh=ir(s*QH);
   assert(ww+gap*2>w||hh+gap*2>h||
    (cat.t-a.t<hh+gap*2&&a.b-cat.b<hh+gap*2&&cat.l-a.l<ww+gap*2&&a.r-cat.r<ww+gap*2));
   fallback++;continue;
  }
  assert(q.x>=l&&q.y>=t&&q.x+q.w<=l+w&&q.y+q.h<=t+h);
  if(q.y+q.h<=cat.t)above++;
  else if(q.y>=cat.b)below++;
  else if(q.x+q.w<=cat.l)left++;
  else if(q.x>=cat.r)right++;
  else assert(0);
  assert(!releaseQ(&q,5,5)); // opener release
  int u=ir((37+54*slot+delta)*s),v=ir((40+jitter)*(q.h==ir(QH*s)?s:(double)q.h/QH));
  assert(buttonQ(&q,u,v)==slot);
  int expected=gesture<2?(int[]){FOOD,TOY,CHASE,NAP,MORE}[slot]:0;
  pressQ(&q,gesture==6?1:u,v);
  if(gesture==1){u+=ir(2*s);v-=ir(s);}
  if(gesture==2)u=ir((37+54*((slot+1)%5))*s);
  if(gesture==3)moveQ(&q,-10,v);
  if(gesture==4)moveQ(&q,u+ir(11*s),v);
  if(gesture==5)v=q.h+3;
  int got=releaseQ(&q,u,v);
  assert(got==expected&&!releaseQ(&q,u,v));
  if(got)triggers++;else cancel++;
  start=clock();paintQ(&q,out,BW,BH);paint+=clock()-start;
  assert(out[0]==0&&out[BW*BH/2+BW/2]>>24==255);
 }
 printf("{\"n\":%d,\"above\":%d,\"below\":%d,\"left\":%d,\"right\":%d,\"fallback\":%d,\"trigger\":%d,\"cancel\":%d,\"place_ms\":%.5f,\"draw_ms\":%.5f}\n",count,above,below,left,right,fallback,triggers,cancel,layout*1000/CLOCKS_PER_SEC/(count?count:1),paint*1000/CLOCKS_PER_SEC/(count>fallback?count-fallback:1));
 free(bytes);
}
