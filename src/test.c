// Run in a private process. This harness has no desktop or input privileges.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "pet.c"
static RectD area={0,24,1440,870},win={110,380,990,810};
static unsigned char *bytes;
static void boot(void){
 FILE *in=fopen("atlas.bin","rb");assert(in);
 fseek(in,0,SEEK_END);size_t len=ftell(in);rewind(in);
 bytes=malloc(len);assert(fread(bytes,1,len,in)==len);fclose(in);
 assert(!start_pet(bytes,len-1,area,1));
 assert(start_pet(bytes,len,area,1));environment(area,win,1);
}
static void advance(double s){
 for(int i=0;i<ir(s*60);i++){
  Frame q=tick(1./60,-800,-800);
  assert(q.size>0&&q.pixels&&oldIndex>=0&&oldIndex<PLATES);
  assert(cx>=leftEdge()-.01&&cx<=rightEdge()+.01);
  assert(baseY<=work.b+.01&&baseY>=work.t);
 }
}
static void tests(void){
 FILE *gold=fopen("../verify.raw","rb");assert(gold);
 static Word clean[RES*RES],compare[RES*RES];
 unsigned minMargin=RES;
 for(int i=0;i<PLATES;i++){
  assert(fread(clean,1,sizeof clean,gold)==sizeof clean);
  assert(unpack(i)&&!memcmp(clean,source,sizeof clean));
  int nonzero=0;
  for(int y=0;y<RES;y++)for(int x=0;x<RES;x++){
   Word v=source[y*RES+x];int a=v>>24;
   assert((int)(v&255)<=a&&(int)(v>>8&255)<=a&&(int)(v>>16&255)<=a);
   if(a>48){nonzero++;minMargin=min2(minMargin,min2(min2(x,y),min2(RES-1-x,RES-1-y)));}
  }
  assert(nonzero>12000);
  render(i,1,RES);memcpy(compare,pixels,sizeof compare);
  render(i,-1,RES);
  for(int y=0;y<RES;y++)for(int x=0;x<RES;x++)assert(compare[y*RES+x]==pixels[y*RES+RES-1-x]);
 }
 fclose(gold);assert(minMargin>=2);
 printf("Decoded and matched %d plates byte for byte. Mirroring, premultiplication, margin %u px OK\n",PLATES,minMargin);
 advance(.1);assert(!hit(0,0)&&hit(130,155)&&!hit(260,0));
 tick(.1,cx+50,baseY-100);assert(mode==LOOK);
 down(cx,baseY-90);up(cx,baseY-90);assert(mode==LOVE);
 advance(.15);down(cx,baseY-90);up(cx,baseY-90);assert(mode==PLAY);
 command(FOOD);assert(mode==SNACK);advance(5.4);assert(mode==REST);
 command(BALL);assert(mode==YARN);command(STRETCH);assert(mode==REACH);
 command(NAP);advance(2);assert(mode==DOZE&&checked(NAP));command(PET);advance(2.1);assert(mode==LOVE);
 printf("Alpha, gaze, click, double-click, meal, ball, stretch, nap, waking OK\n");
 command(PERCH);advance(2.1);assert(place==EDGE&&baseY==win.t);
 double old=cx;win.l+=20;win.r+=20;win.t+=30;environment(area,win,1);advance(.1);assert(cx==old+20&&baseY==win.t);
 environment(area,(RectD){0},1);advance(2.1);assert(place==GROUND&&baseY==area.b);
 down(cx,baseY-90);move_pet(256,0);assert(mode==HELD);up(256,0);advance(2.1);assert(place==CEILING);
 command(HOME);advance(2.1);assert(place==GROUND);
 environment(area,win,1);
 down(cx,baseY-90);move_pet(507,win.t-90);up(507,win.t-90);advance(2.1);assert(place==EDGE);
 command(HOME);advance(2.1);command(STAY);old=cx;advance(18);assert(cx==old);
 if(mode==DOZE||mode==DOWN){command(PET);advance(2.1);}
 command(CHASE);for(int i=0;i<120;i++)tick(1./60,920,275);
 assert(cx>old+200);assert(checked(CHASE));advance(29);assert(!checked(CHASE));
 printf("Window snap, movement, removal, upper edge, floor, stay, pointer chase OK\n");
 environment(area,(RectD){0},1);command(SMALL);advance(.1);assert(f.size==180);
 command(NORMAL);advance(.1);assert(f.size==260);command(LARGE);advance(.1);assert(f.size==360);
 environment((RectD){-2560,-200,0,1200},(RectD){0},2);advance(.2);assert(f.size==720&&cx<0);
 environment(area,win,1);command(NORMAL);
 for(int j=0;j<2;j++){
  command(WALK);place=GROUND;baseY=area.b;facing=j?1:-1;cx=j?rightEdge()-1:leftEdge()+1;advance(.53);
  assert(mode==FLY&&facing==(j?-1:1));advance(2.1);assert(mode==REST);
 }
 for(int i=0;i<400;i++){
  if(!(i%13))command(1+(i%10));
  if(!(i%17))environment(area,i%2?win:(RectD){0},1);
  advance(.15);
 }
 printf("All sizes, 2x DPI, negative screen coordinates, both sides, 60 s mixed actions OK\n");
}
static void film(void){
 area=(RectD){0,0,900,430};environment(area,(RectD){0},1);
 command(LARGE);cx=260;facing=1;baseY=430;autoAt=1000;
 Ledge demo={{290,285,890,430},91};
 for(int i=0;i<30*34;i++){
  int mx=-900,my=-900;
  if(i<101){mx=345+(int)(170*cycle(i/90.));my=253+(int)(100*cycle(i/62.));}
  if(i>=101&&i<214){mx=737;my=370;}
  if(i>=214&&i<273){mx=263;my=360;}
  if(i>=762&&i<898){
   demo.box.l=302-220*soft((i-812)/52.);demo.box.r=demo.box.l+525;
   demo.box.t=290-47*soft((i-812)/52.);
   surfaces(&demo,1);environment(area,demo.box,1);
  }else if(i==898){surfaces(NULL,0);environment(area,(RectD){0},1);}
  switch(i){
   case 101:command(CHASE);break;
   case 273:command(TOY);break;
   case 383:command(BALL);break;
   case 478:command(FOOD);break;
   case 633:command(STRETCH);break;
   case 703:command(PET);break;
   case 773:command(PERCH);break;
   case 938:command(NAP);break;
  }
  Frame q=tick(1./30,mx,my);
  int info[8]={q.x,q.y,q.size,mx,my,(int)demo.box.l,(int)demo.box.t,oldIndex};
  fwrite(info,sizeof(info),1,stdout);
  fwrite(q.pixels,4,q.size*q.size,stdout);
 }

}
int main(int argc,char **argv){boot();if(argc==2&&!strcmp(argv[1],"--preview"))film();else tests();free(bytes);return 0;}
