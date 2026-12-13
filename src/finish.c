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
 // Iris calibration is done once, after pose registration.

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
