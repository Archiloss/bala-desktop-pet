#include <assert.h>
#include <stdio.h>
#include "quick.h"
int checked(int n){return n==NORMAL;}
int main(void){
 Quick q;
 RectD work={-1280,0,0,600},cat={-851,108,-427,380};
 assert(placeQuick(&q,work,cat,2.5));
 assert(q.h==203&&q.y==389&&q.fullH==584&&q.fullY==8);
 int x=q.x+633,y=q.y+99;
 for(int j=0;j<2;j++){
  pressQ(&q,x-q.x,y-q.y);assert(releaseQ(&q,x-q.x,y-q.y)==MORE);
  toggleQ(&q);
 }
 assert(!q.open&&q.y==389);
 cat.b=382;assert(!placeQuick(&q,work,cat,2.5));
 cat.t=219;assert(placeQuick(&q,work,cat,2.5)&&q.y==8);
 assert(!placeQuick(&q,(RectD){0,0,494,137},(RectD){223,66,324,137},1));
 puts("Short workspace OK");
}
