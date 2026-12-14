// Offline only. Remove residual white matte from the gait sheet in premultiplied space.
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <assert.h>
#include "anim.h"
typedef unsigned char Pixel[4];
static Pixel p[RES][RES],out[RES][RES];
static int core[RES][RES];
static int lo(int a,int b){return a<b?a:b;}
static void clean(void){
 memcpy(out,p,sizeof p);
 for(int y=5;y<RES-5;y++)for(int x=5;x<RES-5;x++){
  int a=255;
  for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++)a=lo(a,p[y+i][x+j][3]);
  core[y][x]=a>215;
 }
 for(int y=6;y<RES-6;y++)for(int x=6;x<RES-6;x++){
  unsigned char *v=p[y][x];int a=v[3];
  if((x>345&&y<300)||!a||core[y][x])continue;
  // Estimate coat colour from the nearest fully covered neighbourhood.
  int nearest=99;double total=0,fg[3]={0};
  for(int i=-5;i<=5;i++)for(int j=-5;j<=5;j++)if(core[y+i][x+j]){
   nearest=lo(nearest,i*i+j*j);double w=1./(1+i*i+j*j);w*=w;
   total+=w;
   for(int c=0;c<3;c++)fg[c]+=w*p[y+i][x+j][c];
  }
  if(!total){memset(out[y][x],0,4);continue;}
  double proj=0,norm=0;
  for(int c=0;c<3;c++){
   fg[c]/=total;
   double d=255-fg[c];proj+=(a-v[c])*d;norm+=d*d;
  }
  double coverage=fmin(1,proj*255/(a*fmax(1,norm)));
  double keep=fmin(1,fmax(0,(4.55-sqrt(nearest))/1.65));
  double loss=fmin(.69,(1-coverage)*.92);
  int alpha=lround(keep*a*(1-loss));
  out[y][x][3]=alpha;
  for(int c=0;c<3;c++)out[y][x][c]=lo(alpha,lround(keep*fmax(0,v[c]-a*loss)));
 }
 // Antialias only the outer fringe of the legs, in premultiplied space.
 static Pixel tmp[RES][RES];
 memcpy(tmp,out,sizeof tmp);
 const int weight[]={1,4,6,4,1};
 for(int y=310;y<RES-3;y++)for(int x=3;x<RES-3;x++){
  if(core[y][x]||!p[y][x][3])continue;
  for(int c=0;c<4;c++){
   int sum=0;
   for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++)
    sum+=tmp[y+j][x+i][c]*weight[i+2]*weight[j+2];
   out[y][x][c]=lo(p[y][x][3],(sum+128)/256);
  }
 }
}
int main(void){
 for(int k=0;k<PLATES;k++){
  assert(fread(p,1,sizeof p,stdin)==sizeof p);
  int gait=(k>=F_PASS8&&k<=F_PASS7)||k==F_BRIDGE3||k==F_STRIDE7;
  if(gait)clean();
  assert(fwrite(gait?out:p,1,sizeof p,stdout)==sizeof p);
 }
}
