// Standalone native-path check. No AppKit or GUI.
#define BALA_NATIVE_PLATE
#include "pet.c"
#include "quick.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

int main(void){
 FILE *file=fopen("atlas.bin","rb");assert(file);
 fseek(file,0,SEEK_END);long length=ftell(file);rewind(file);
 Byte *data=malloc(length);assert(data&&fread(data,1,length,file)==(size_t)length);fclose(file);
 assert(start_pet(data,length,(RectD){0,0,1500,900},1));
 assert(!hit(0,0));
 int sizes[]={180,260,360,179,481};
 for(unsigned s=0;s<sizeof sizes/sizeof *sizes;s++){
  int n=sizes[s],coord[MAXDIM];f.size=n;
  for(int i=0;i<n;i++)coord[i]=(int)bound(((2*i+1)*RES*128)/n-128,0,(RES-1)*256-1);
  for(int k=0;k<PLATES;k++)for(int dir=-1;dir<=1;dir+=2){
   render(k,dir,n);assert(f.dirty&&!f.pixels&&oldIndex==k);
   int l=n,r=-1,t=n,b=-1;
   for(int y=0;y<n;y++){
    for(int x=0;x<n;x++){
     int u=coord[x],v=coord[y],X=dir>0?x:n-1-x,dx=u&255,dy=v&255;
     const Byte *p=full_resolution()+4*((v>>8)*RES+(u>>8))+3;
     int a=(p[0]*(256-dx)+p[4]*dx)>>8;
     p+=4*RES;
     int c=(p[0]*(256-dx)+p[4]*dx)>>8;
     int opacity=(a*(256-dy)+c*dy)>>8;
     assert(hit(X,y)==(opacity>48));
     if(opacity>32){if(X<l)l=X;if(X>r)r=X;if(y<t)t=y;b=y;}
    }
    assert(!hit(-1,y)&&!hit(n,y)&&!hit(y,-1)&&!hit(y,n));
   }
   RectD box=catBox(f);
   assert(box.l==l&&box.t==t&&box.r==r+1&&box.b==b+1);
   Frame moved=f;moved.x=-320;moved.y=421;
   box=catBox(moved);
   assert(box.l==l-320&&box.t==t+421&&box.r==r+1-320&&box.b==b+1+421);
  }
  printf("%d px: %d mirrored pairs OK\n",n,PLATES);
 }
 free(data);
}
