#pragma once
#include "pet.h"
enum { MORE=16, SETTINGS, EXTRAS, QW=290, QH=82, NSLOTS=5, QFULL=236, QCOUNT=16 };
static const int primaryIDs[]={FOOD,TOY,CHASE,NAP,MORE};
static const int trayIDs[]={FOOD,TOY,CHASE,NAP,0,EXTRAS,SETTINGS,0,EXIT_APP,0};
static const int otherIDs[]={PET,BALL,STRETCH,WALK,PERCH,0,SETTINGS,0,EXIT_APP,0};
static const int playIDs[]={PET,BALL,STRETCH,WALK,PERCH,0};
static const int settingsIDs[]={HOME,STAY,0,SMALL,NORMAL,LARGE,0};
static const int expandedIDs[]={PET,BALL,STRETCH,WALK,PERCH,HOME,STAY,EXIT_APP,SMALL,NORMAL,LARGE};
typedef struct {int x,y,w,h,hot,down,ax,ay,chase,sleep,open,homeX,homeY,homeH,fullX,fullY,fullH,above,keyboard,confirm;} Quick;
static int clampQ(int v,int a,int b){return v<a?a:v>b?b:v;}
static int absQ(int v){return v<0?-v:v;}
// Read the last presented alpha only on demand, so the strip clears the ears.
static RectD catBox(Frame v){
#ifdef BALA_NATIVE_PLATE
 return native_cat_box(v);
#else
 int l=v.size,t=l,r=-1,b=-1;
 for(int y=0;y<v.size;y++)for(int x=0;x<v.size;x++)
  if(v.pixels[4*(y*v.size+x)+3]>32){
   if(x<l)l=x;if(x>r)r=x;if(y<t)t=y;if(y>b)b=y;
  }
 if(r<0)return (RectD){v.x,v.y,v.x+v.size,v.y+v.size};
 return (RectD){v.x+l,v.y+t,v.x+r+1,v.y+b+1};
#endif
}
static int placeQuick(Quick*q,RectD a,RectD cat,double scale){
 int w=(int)(QW*scale+.5),h=(int)(QH*scale+.5),g=(int)(scale*3+.5);
 if(w+2*g>a.r-a.l||h+2*g>a.b-a.t)return 0;
 int x=clampQ((int)((cat.l+cat.r-w)/2),a.l+g,a.r-w-g);
 int y=(int)cat.t-h-g;
 if(y<a.t+g){
  y=(int)cat.b+g;
  if(y+h>a.b-g){
   y=clampQ((int)((cat.t+cat.b-h)/2),a.t+g,a.b-h-g);
   if(cat.r+w+2*g<=a.r)x=cat.r+g;
   else if(cat.l-w-2*g>=a.l)x=cat.l-w-g;
   else {
    // Only after the normal strip and both side placements failed.
    // Use the exact raster height of the existing compressed main row.
    int room=(int)(a.b-a.t)-2*g,nominal=(int)(QFULL*scale+.5);
    if(room>=nominal||20*room<17*nominal||a.t!=(int)a.t||a.b!=(int)a.b)return 0;
    int row=(room*QH+QFULL/2)/QFULL;
    if(row>=h||x<a.l+g||x+w>a.r-g)return 0;
    int top=(int)a.t+g,bottom=(int)a.b-g-row;
    if(top+row+g<=cat.t)y=top;
    else if(bottom>=cat.b+g)y=bottom;
    else return 0;
    h=row;
   }
  }
 }
 *q=(Quick){.x=x,.y=y,.w=w,.h=h,.hot=-1,.down=-1,.chase=checked(CHASE),.sleep=checked(NAP)};
 q->homeX=q->fullX=x;q->homeY=y;q->homeH=h;
 int full=(int)(QFULL*scale+.5);
 if(full+2*g>a.b-a.t)full=(int)(a.b-a.t-2*g);
 q->fullH=full;
 int above=y+h<=cat.t;
 if(above&&y+h-full>=a.t+g){q->above=1;q->fullY=y+h-full;}
 else if(y>=cat.b&&y+full<=a.b-g)q->fullY=y;
 else{
  q->above=above;
  q->fullY=clampQ(above?y+h-full:y,a.t+g,a.b-full-g);
  if(q->fullY<cat.b&&q->fullY+full>cat.t){
   if(cat.r+w+2*g<=a.r)q->fullX=cat.r+g;
   else if(cat.l-w-2*g>=a.l)q->fullX=cat.l-w-g;
   else if(cat.b+full+2*g<=a.b){q->above=0;q->fullY=cat.b+g;}
   else if(cat.t-full-2*g>=a.t){q->above=1;q->fullY=cat.t-full-g;}
  }
 }
 // Plan both states before the first click. An expansion may need the
 // side of the cat, or the other end of the available screen height.
 // Anchor the initial strip to that same panel, never move it on MORE.
 if(full<(int)(QFULL*scale+.5))
  q->h=q->homeH=(full*QH+QFULL/2)/QFULL;
 int top=q->fullY,bottom=top+full-q->h;
 int beside=q->fullX+w<=cat.l||q->fullX>=cat.r;
 int topClear=beside||top+q->h<=cat.t||top>=cat.b;
 int bottomClear=beside||bottom+q->h<=cat.t||bottom>=cat.b;
 if(!bottomClear)q->above=0;
 else if(!topClear)q->above=1;
 else if(absQ(top-y)!=absQ(bottom-y))q->above=absQ(bottom-y)<absQ(top-y);
 q->x=q->homeX=q->fullX;
 q->y=q->homeY=q->above?bottom:top;
 return 1;
}
static int heightQ(const Quick*q){return q->open?QFULL:QH;}
static int rowQ(const Quick*q){return q->open&&q->above?QFULL-QH:0;}
static void toggleQ(Quick*q){
 q->confirm=0;q->open=!q->open;q->hot=4;q->down=-1;
 q->x=q->open?q->fullX:q->homeX;q->y=q->open?q->fullY:q->homeY;
 q->h=q->open?q->fullH:q->homeH;
}
// Local centres and hit extents in logical points.
static void cellQ(const Quick*q,int i,int*x,int*y,int*w,int*h){
 int more=q->above?0:QH;
 if(i<10){*x=37+(i%5)*54;*y=i<5?rowQ(q)+40:more+(q->above?119:31);*w=50;*h=60;}
 else if(i<13){*x=55+(i-10)*90;*y=more+(q->above?25:129);*w=84;*h=36;}
 else if(i<16){*x=104+(i-13)*70;*y=more+(q->above?66:88);*w=66;*h=34;}
 else{*x=39;*y=more+(q->above?66:88);*w=48;*h=34;}
}
static int buttonQ(const Quick*q,int x,int y){
 if(x<0||y<0||x>=q->w||y>=q->h)return -1;
 x=x*QW/q->w;
 // Fractional DPI can round 82 and 236 to different pixel phases.
 // Use the same half-open pixel interval for each main button both ways.
 int local=y-(q->homeY-q->y);
 if(q->open&&local>=0&&local<q->homeH)y=rowQ(q)+local*QH/q->homeH;
 else y=y*heightQ(q)/q->h;
 for(int i=0;i<(q->open?QCOUNT:NSLOTS);i++){
  int u,v,w,h;cellQ(q,i,&u,&v,&w,&h);
  if(x>=u-w/2&&x<u+w/2&&y>=v-h/2&&y<v+h/2)return i;
 }
 return -1;
}
static int idQ(const Quick*q,int i){
 if(i<0||i>=(q->open?QCOUNT:NSLOTS))return 0;
 return i>=5?expandedIDs[i-5]:i==3&&q->sleep?PET:primaryIDs[i];
}
static void pressQ(Quick*q,int x,int y){q->keyboard=q->confirm=0;q->ax=x;q->ay=y;q->hot=q->down=buttonQ(q,x,y);}
static int moveQ(Quick*q,int x,int y){
 int old=q->hot,prev=q->down,wasKey=q->keyboard;
 q->keyboard=q->confirm=0;
 q->hot=buttonQ(q,x,y);
 if(q->down>=0&&(q->down!=q->hot||(absQ(x-q->ax)+absQ(y-q->ay))*QW>q->w*7))q->down=-1;
 return wasKey||q->hot!=old||q->down!=prev;
}
static int releaseQ(Quick*q,int x,int y){
 moveQ(q,x,y);
 int result=idQ(q,q->down);
 q->down=-1;
 return result;
}
// Tab traverses visible rows in reading order. Arrows never wrap
// in the expanded panel. Keep the one-row shortcut cycle intact.
static int focusQ(Quick*q,int slot){
 q->keyboard=1;q->confirm=0;q->down=-1;
 return q->hot=slot;
}
static int keyQ(Quick*q,int delta){
 static const int order[2][QCOUNT]={
  {0,1,2,3,4, 5,6,7,8,9, 13,14,15, 10,11,12},
  {10,11,12, 13,14,15, 5,6,7,8,9, 0,1,2,3,4}
 };
 int n=q->open?QCOUNT:NSLOTS;
 const int *seq=order[q->open&&q->above];
 int j=0;
 while(j<n&&seq[j]!=q->hot)j++;
 if(j==n)j=delta>0?n-1:0;
 return focusQ(q,seq[(j+delta+n)%n]);
}
static int arrowQ(Quick*q,int dx,int dy){
 if(!q->open)return keyQ(q,dx+dy);
 if(q->hot<0)return focusQ(q,4);
 int x,y,w,h,chosen=q->hot,best=QFULL+QW,offset=QW;
 cellQ(q,chosen,&x,&y,&w,&h);
 for(int i=0;i<QCOUNT;i++){
  int u,v;
  cellQ(q,i,&u,&v,&w,&h);
  if(dx&&v!=y)continue;
  int dist=dx*(u-x)+dy*(v-y),side=absQ(u-x);
  if(dist>0&&(dist<best||(dist==best&&side<offset))){
   best=dist;offset=side;chosen=i;
  }
 }
 return focusQ(q,chosen);
}
// Only a separate, deliberate X can confirm a keyboard exit.
// Never convert an arrow, Tab, Return, Space or their repeats into Quit.
static int activateQ(Quick*q){
 int id=idQ(q,q->hot);
 if(id!=EXIT_APP)return id;
 q->keyboard=1;q->confirm=1;q->down=-1;
 return 0;
}
static int confirmQ(Quick*q,int x){
 int quit=q->confirm&&x&&idQ(q,q->hot)==EXIT_APP;
 q->confirm=0;
 return quit;
}
static int rightClickQ(int x,int y,int x0,int y0,double scale){
 return absQ(x-x0)+absQ(y-y0)<=6*scale;
}
#include "barart.inc"
// Draw into a transparent premultiplied BGRA backing at 2x. No frame timer.
enum { BW=QW*2,BH=QH*2 };
static int insideQ(int x,int y,int l,int t,int r,int b,int radius){
 int dx=x-clampQ(x,l+radius,r-radius),dy=y-clampQ(y,t+radius,b-radius);
 return dx*dx+dy*dy<=radius*radius;
}
static void paintQ(const Quick*q,unsigned *dst,int w,int h){
 static unsigned canvas[BW*QFULL*2];
 int height=heightQ(q)*2;
 const unsigned ink[]={0xb95c2b,0x297769,0x416487,0x745798,0x675746};
 const unsigned tint[]={0xfce8d8,0xdff3ed,0xe3effb,0xf0eafa,0xeee8df};
 for(int y=0;y<height;y++)for(int x=0;x<BW;x++){
  unsigned v=0;
  if(insideQ(x,y,10,7,BW-11,height-12,36))
   v=insideQ(x,y,12,9,BW-13,height-14,34)?0xfffffcf7:0xffe6dfd3;
  else for(int t=1;t<=10;t++)if(insideQ(x,y,10-t,11-t,BW-11+t,height-9+t,36+t)){
   unsigned a=3*(11-t);v=a<<24|(a/5)<<16|(a/7)<<8|a/10;break;
  }
  canvas[y*BW+x]=v;
 }
 if(q->open){
  int y=q->above?172:296;
  for(int x=34;x<BW-34;x++)for(int j=0;j<2;j++)canvas[(y+j)*BW+x]=0xffe6dfd3;
 }
 for(int i=0;i<(q->open?17:5);i++){
  int glyph=i>=5?i+3:i==2&&q->chase?5:i==3&&q->sleep?6:i==4&&q->open?7:i;
  int mid,cy,hw,hh;cellQ(q,i,&mid,&cy,&hw,&hh);mid*=2;cy*=2;
  int active=(i==2&&q->chase)||(i==3&&q->sleep)||(i==11&&checked(STAY))||(i>=13&&i<=15&&checked(idQ(q,i)));
  if(i==11&&active)glyph=20;
  if(i==12&&q->confirm)glyph=21;
  int col=i==12?0:i>=13?1:i%5;
  if(q->hot==i||active||(i>=13&&i<=15))
   for(int y=cy-hh;y<cy+hh;y++)for(int x=mid-hw;x<mid+hw;x++)
    if(insideQ(x,y,mid-hw,cy-hh,mid+hw-1,cy+hh-1,18)){
     unsigned bg=active?0x287467:q->hot==i?tint[col]:0xf3eee6;
     if(q->keyboard&&q->hot==i&&!insideQ(x,y,mid-hw+4,cy-hh+4,mid+hw-5,cy+hh-5,14))
      bg=active?0x103b37:i==12?0xa33e2c:0x27655b;
     canvas[y*BW+x]=0xff000000|(q->down==i?bg-0x0e0e0e:bg);
    }
  const unsigned char *m=masks[glyph];
  int stride=glyph==21?136:88;
  for(int p=0;p<stride*96;){
   int n=*m++,a=*m++;
   if(!a){p+=n;continue;}
   while(n--){
    int py=p/stride;if(glyph==7&&q->above&&py<60)py=59-py;
    int x=mid-stride/2+p%stride,y=cy-48+py+(q->down==i?2:0);
    unsigned *pixel=canvas+y*BW+x;
    unsigned c=active?0xffffff:i==12?0xa33e2c:i==16?0x776d60:i<10&&p<88*60?ink[col]:0x392f27,v=0xff000000;
    for(int b=0;b<24;b+=8)v|=((((c>>b)&255)*a+((*pixel>>b)&255)*(255-a)+127)/255)<<b;
    *pixel=v;p++;
   }
  }
 }
 if(w==BW&&h==height){__builtin_memcpy(dst,canvas,BW*height*4);return;}
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  int a=x*BW/w,b=y*height/h;
  unsigned c=canvas[b*BW+a];
  if(w==QW&&h==height/2){
   unsigned *s=canvas+b*BW+a;
   c=0;
   for(int j=0;j<32;j+=8){
    unsigned k=0;for(int n=0;n<4;n++)k+=s[(n/2)*BW+n%2]>>j&255;
    c|=((k+2)/4)<<j;
   }
  }else{
   // Fractional Windows DPI. Interpolate only UI pixels, never the pet.
   int fx=(2*x+1)*BW*128/w-128,fy=(2*y+1)*height*128/h-128;
   fx=clampQ(fx,0,(BW-1)*256-1);fy=clampQ(fy,0,(height-1)*256-1);
   const unsigned *p=canvas+(fy>>8)*BW+(fx>>8);
   unsigned dx=fx&255,dy=fy&255;
   c=0;
   for(int j=0;j<32;j+=8){
    unsigned u=(p[0]>>j&255)*(256-dx)+(p[1]>>j&255)*dx;
    unsigned v=(p[BW]>>j&255)*(256-dx)+(p[BW+1]>>j&255)*dx;
    c|=((u*(256-dy)+v*dy+32768)>>16)<<j;
   }
  }
  dst[y*w+x]=c;
 }
}
static int menuCountQ(const int*m){
 return m==trayIDs?sizeof(trayIDs)/sizeof(int)-1:m==otherIDs?sizeof(otherIDs)/sizeof(int)-1:
        m==playIDs?sizeof(playIDs)/sizeof(int)-1:sizeof(settingsIDs)/sizeof(int)-1;
}
