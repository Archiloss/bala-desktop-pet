#include "quick.h"
#include <assert.h>
#include <stdio.h>
int checked(int id){return id==NORMAL;}
static unsigned img[BW*QFULL*2];
int main(void){
 for(int a=0;a<2;a++){
  int y=a?460:0;
  Quick q;assert(placeQuick(&q,(RectD){0,0,900,700},(RectD){300,y,540,y+170},1)&&q.above==a);
  assert(keyQ(&q,-1)==4);toggleQ(&q);
  int dy=a?-1:1;
  assert(arrowQ(&q,0,dy)==9&&arrowQ(&q,0,dy)==15&&arrowQ(&q,0,dy)==12);
  assert(!activateQ(&q)&&q.confirm);
  paintQ(&q,img,BW,QFULL*2);
  assert(arrowQ(&q,0,dy)==12&&!confirmQ(&q,1));
  assert(!activateQ(&q)&&confirmQ(&q,1)&&!confirmQ(&q,1));
  int seen=0;
  for(int i=0;i<QCOUNT;i++){
   int slot=q.hot;
   seen|=1<<slot;
   keyQ(&q,-1);assert(keyQ(&q,1)==slot);
   paintQ(&q,img,BW,QFULL*2);
   keyQ(&q,1);
  }
  assert(seen==65535);
  assert(arrowQ(&q,-1,0)==11&&arrowQ(&q,0,-dy)==14);
  assert(activateQ(&q)==NORMAL);
 }
 puts("both expansion directions, button focus, exit lock and tab cycles OK");
}
