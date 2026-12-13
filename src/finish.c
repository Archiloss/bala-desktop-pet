// Offline atlas colour pass. Takes the complete premultiplied 480px plates
// from timeline.py. Never used by the desktop app, no runtime dependencies.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "anim.h"
#include "colour.h"
extern int LZ4_compress_HC(const char*,char*,int,int,int);
typedef unsigned char U8;
static U8 frame[RES][RES][4],blob[sizeof frame+8192];
static int clip(int v,int high){return v<0?0:v>high?high:v;}
static void finish(int k){
 // Common white balance for the warmer right profile series.
 if(k>=F_CROSS1&&k<=F_MID2){
  for(int y=0;y<RES;y++)for(int x=0;x<RES;x++){
   U8 *p=frame[y][x];
   if(p[3]){
    p[2]=(p[2]*251+128)>>8;
    p[1]=clip((p[1]*259+128)>>8,p[3]);
    p[0]=clip((p[0]*(k<=F_CROSS8?269:262)+128)>>8,p[3]);
   }
  }
 }
 for(int j=0;j<2;j++){
  Iris r=iris[k][j];
  if(!r.w)continue;
  for(int y=r.y-r.h/2-1;y<=r.y+r.h/2+1;y++)
   for(int x=r.x-r.w/2-1;x<=r.x+r.w/2+1;x++){
    double u=(2*(x-r.x)+1.)/(r.w+1.),v=(2*(y-r.y)+1.)/(r.h+1.);
    if(k>=F_GAZE7&&k<=F_GAZE9)v*=1.22;
    double d=u*u+v*v;
    U8 *p=frame[y][x];int l=(p[2]*3+p[1]*6+p[0]+5)/10;
    if(d>1.1||p[3]!=255||l<25||l>166)continue;
    // Preserve the dark pupil, black lash line and specular glints.
    int weight=clip((int)((1.04-d)*790),256);
    weight=weight*clip((l-24)*14,256)/256;
    weight=weight*clip((151-l)*9,256)/256;
    int rgb[]={l*101/100,l*109/100,l*93/100};
    for(int c=0;c<3;c++)p[c]=(p[c]*(256-weight)+rgb[c]*weight+128)>>8;
   }
 }
}
int main(void){
 FILE *in=fopen("../original.raw","rb"),*out=fopen("atlas.bin","wb"),*test=fopen("../verify.raw","wb");
 assert(in&&out&&test);
 unsigned offsets[PLATES+1]={sizeof offsets};
 assert(fwrite(offsets,1,sizeof offsets,out)==sizeof offsets);
 for(int k=0;k<PLATES;k++){
  assert(fread(frame,1,sizeof frame,in)==sizeof frame);
  finish(k);
  assert(fwrite(frame,1,sizeof frame,test)==sizeof frame);
  int n=LZ4_compress_HC((const char*)frame,(char*)blob,sizeof frame,sizeof blob,6);
  assert(n>0&&fwrite(blob,1,n,out)==(unsigned)n);
  offsets[k+1]=offsets[k]+n;
 }
 rewind(out);assert(fwrite(offsets,1,sizeof offsets,out)==sizeof offsets);
 assert(!fclose(out)&&!fclose(test));fclose(in);
}
