#include "pet.h"
#include "anim.h"
typedef unsigned char Byte;
typedef unsigned int Word;
#define MAXDIM 1024
static const Byte *atlas;
static Word source[RES*RES];
#ifdef BALA_BLEND
#ifndef BLEND_MS
#define BLEND_MS 25
#endif
static Word sourcePrev[RES*RES],mixBuffer[RES*RES];
static int mixFrom=-1,mixDrawn;
static double mixK=1,mixDrawnK=1,mixStep;
#endif
#ifndef BALA_NATIVE_PLATE
static Word pixels[MAXDIM*MAXDIM];
#else
static int boxValid;
static RectD localBox;
#endif
static Frame f;
static int plate=-1;
static int oldIndex=-1,oldSize,oldFacing;
static double min2(double a,double b){return a<b?a:b;}
static double max2(double a,double b){return a>b?a:b;}
static double bound(double a,double l,double r){return min2(r,max2(l,a));}
static double absd(double x){return x<0?-x:x;}
static int ir(double x){return (int)(x+(x>=0?.5:-.5));}
static Word number(const Byte *p){return p[0]|(Word)p[1]<<8|(Word)p[2]<<16|(Word)p[3]<<24;}
// Each frame is an independent LZ4 block. All offsets and expansion lengths are bounded.
static int decode(int i,Byte *base,int size){
 const Byte *p=atlas+number(atlas+4*i), *end=atlas+number(atlas+4*i+4);
 Byte *dst=base,*last=base+size;
 while(p<end){
  int token=*p++,literal=token>>4,match=4+(token&15);
  if(literal==15){int v;do{if(p==end||literal>(int)sizeof source)return 0;literal+=v=*p++;}while(v==255);}
  if(end-p<literal||last-dst<literal)return 0;
  while(literal--)*dst++=*p++;
  if(p==end)return dst==last;
  if(end-p<2)return 0;
  int dist=p[0]+256*p[1];p+=2;
  if(!dist||dist>dst-base)return 0;
  if(match==19){int v;do{if(p==end||match>(int)sizeof source)return 0;match+=v=*p++;}while(v==255);}
  if(last-dst<match)return 0;
  if(dist>=16)while(match>=16){__builtin_memcpy(dst,dst-dist,16);dst+=16;match-=16;}
  else if(dist==1){Byte b=dst[-1];__builtin_memset(dst,b,match);dst+=match;match=0;}
  while(match--){*dst=dst[-dist];++dst;}
 }
 return 0;
}
// Lossless delta coding only. Copy the precomputed rectangle byte-for-byte.
// The same lower rows occur in all three eyelid exposures.
static int unpack(int i){
 if(i<0||i>=PLATES)return 0;
 if(i<SWISH0)return decode(i,(Byte*)source,sizeof source);
 int n=i-SWISH0,k=n/SWISH_N,lid=k/18;
 int key=(lid==0?F_GAZE1:lid==1?HALF_START:111)+k%18;
 static Word rect[95][140];
 if(!decode(key,(Byte*)source,sizeof source)||
    !decode(SWISH0+n%(18*SWISH_N),(Byte*)rect,sizeof rect))return 0;
 for(int j=0;j<95;j++)__builtin_memcpy(source+(315+j)*RES+80,rect[j],sizeof rect[j]);
 return 1;
}
static Word lerp(Word a,Word b,Word k){
 Word mask=0x00ff00ff;
 Word lo=((a&mask)*(256-k)+(b&mask)*k)>>8;
 Word hi=(((a>>8)&mask)*(256-k)+((b>>8)&mask)*k);
 return (lo&mask)|(hi&0xff00ff00);
}
static double speed,gait,turnWait,restTime,brakeDrift;
static double soft(double x){x=bound(x,0,1);return x*x*(3-2*x);}
static __attribute__((unused)) double cycle(double x){double p=x-(int)x;return p<.5?soft(p*2)*2-1:1-soft(p*2-1)*2;}
// A displayed cat is always one complete plate, exactly as decoded.
// Only the final window size and whole-frame facing affect presentation.
#ifdef BALA_BLEND
static int blendOk(int a,int b){
 if(a<0||b<0)return 0;
 int ga=a>=F_PASS8&&a<=F_PASS7,gb=b>=F_PASS8&&b<=F_PASS7;
 if(ga&&gb)return 1;
 // A head turn changes the head itself; dissolving it would read as a
 // trailing, slow turn. Fade only tail/lid changes at the same gaze.
 return a>=SWISH0&&b>=SWISH0&&
  ((a-SWISH0)/SWISH_N)%18==((b-SWISH0)/SWISH_N)%18;
}
#endif
static void render(int idx,int dir,int dim){
#ifdef BALA_BLEND
 int blending=(mixFrom>=0&&mixK<1);
 f.dirty=(idx!=plate||dim!=oldSize||dir!=oldFacing||blending!=mixDrawn||(blending&&mixK!=mixDrawnK));
 if(!f.dirty)return;
#ifdef BALA_NATIVE_PLATE
 boxValid=0;
#endif
 if(idx!=plate){
  int fade=plate>=0&&idx>=0&&dim==oldSize&&dir==oldFacing&&blendOk(plate,idx);
  if(fade)__builtin_memcpy(sourcePrev,mixDrawn?mixBuffer:source,sizeof sourcePrev);
  if(!unpack(idx)){
#ifdef BALA_NATIVE_PLATE
   plate=oldIndex=-1; // a damaged block may have left a partial decode
#endif
   f.dirty=0;mixFrom=-1;mixK=1;mixDrawn=0;mixDrawnK=1;return;
  }
  if(fade){mixFrom=plate;mixK=mixStep<1?mixStep:1;}else{mixFrom=-1;mixK=1;}
 }
 blending=(mixFrom>=0&&mixK<1);
 if(blending){
  Word k=mixK>=1?256:mixK<=0?0:(Word)(mixK*256+.5);
  for(int i=0;i<RES*RES;i++)mixBuffer[i]=lerp(sourcePrev[i],source[i],k);
 }
 plate=oldIndex=idx;oldFacing=dir;oldSize=dim;
 mixDrawn=blending;mixDrawnK=mixK;
#else
 f.dirty=(idx!=plate||dim!=oldSize||dir!=oldFacing);
 if(!f.dirty)return;
#ifdef BALA_NATIVE_PLATE
 boxValid=0;
#endif
 if(idx!=plate&&!unpack(idx)){
#ifdef BALA_NATIVE_PLATE
  plate=oldIndex=-1; // a damaged block may have left a partial decode
#endif
  f.dirty=0;return;
 }
 plate=oldIndex=idx;oldFacing=dir;oldSize=dim;
#endif
#ifndef BALA_NATIVE_PLATE
 static int coord[MAXDIM];
 for(int x=0;x<dim;x++)coord[x]=(int)bound(((2*x+1)*RES*128)/dim-128,0,(RES-1)*256-1);
 const Word *img=source;
#ifdef BALA_BLEND
 if(mixDrawn)img=mixBuffer;
#endif
 for(int y=0;y<dim;y++){
  int sy=coord[y]>>8,dy=coord[y]&255;
  const Word *row=img+sy*RES;
  for(int x=0;x<dim;x++){
   int sx=coord[x]>>8,dx=coord[x]&255;
   Word a=row[sx],b=row[sx+1],c=row[RES+sx],d=row[RES+sx+1];
   pixels[y*dim+(dir>0?x:dim-1-x)]=(a|b|c|d)?lerp(lerp(a,b,dx),lerp(c,d,dx),dy):0;
  }
 }
#endif
}
#ifdef BALA_NATIVE_PLATE
// AppKit displays source directly. Reconstruct one pixel of the former
// scaled buffer, including its integer phase, clamp and both truncations.
static int phaseAt(int x,int n){
 int k=((2*x+1)*RES*128)/n-128,hi=(RES-1)*256-1;
 return k<0?0:k>hi?hi:k;
}
static Word sampleAt(int u,int v){
 const Word *p=source+(v>>8)*RES+(u>>8);
 return lerp(lerp(p[0],p[1],u&255),lerp(p[RES],p[RES+1],u&255),v&255);
}
int hit(int x,int y){
 if(oldIndex<0||x<0||y<0||x>=oldSize||y>=oldSize)return 0;
 int u=phaseAt(oldFacing>0?x:oldSize-1-x,oldSize);
 return (sampleAt(u,phaseAt(y,oldSize))>>24)>48;
}
// Right-click placement has a separate threshold. Only measure it on open.
// Scan in source order and reflect the resulting half-open interval once.
static RectD screenBox(Frame v){
 return (RectD){v.x+localBox.l,v.y+localBox.t,v.x+localBox.r,v.y+localBox.b};
}
RectD native_cat_box(Frame v){
 int n=v.size,l=n,t=n,r=-1,b=-1,coord[MAXDIM];
 RectD whole={v.x,v.y,v.x+n,v.y+n};
 if(oldIndex<0||n!=oldSize||n<1||n>MAXDIM)return whole;
 if(boxValid)return screenBox(v); // origin may have moved since the last open
 for(int i=0;i<n;i++)coord[i]=phaseAt(i,n);
 for(int y=0;y<n;y++){
  int k=coord[y];
  const Word *row=source+(k>>8)*RES;
  for(int x=0;x<n;x++){
   const Word *p=row+(coord[x]>>8);
   if(((p[0]|p[1]|p[RES]|p[RES+1])>>24)<=32)continue;
   if((sampleAt(coord[x],k)>>24)>32){
    if(x<l)l=x;if(x>r)r=x;if(y<t)t=y;b=y;
   }
  }
 }
 if(r<0)return whole;
 localBox=(RectD){oldFacing>0?l:n-1-r,t,oldFacing>0?r+1:n-l,b+1};
 boxValid=1;
 return screenBox(v);
}
#else
int hit(int x,int y){return x>=0&&y>=0&&x<f.size&&y<f.size&&(pixels[y*f.size+x]>>24)>48;}
#endif
enum {GROUND,EDGE,CEILING};
static RectD work,ledge;
static double nextPounce,attentionAge,settle;
static double yawAge,pitchAge;
static int attentionPose=F_BRIDGE2,requestedPose=F_BRIDGE2;
static int looking(int k){return k>=F_GAZE1&&k<=F_SOFT9;}
static int profile(int k){return k>=F_PROFILE1&&k<=F_PROFILE9;}
static int tracking(int k){return looking(k)||profile(k);}
static void aim(int pose){
 attentionPose=requestedPose=pose;
 yawAge=pitchAge=0;
 attentionAge=0;
}
// Work in local coordinates: the renderer mirrors the entire image once.
// Two rings of eight directions share the same neutral face. The previous
// sector owns a small overlap so hand tremor cannot keep toggling plates.
static int sector(double x,double y,int prev){
 double a=absd(x),b=absd(y),r2=x*x+y*y;
 int last=looking(prev)?(prev-F_GAZE1)%9:4;
 int lx=last%3-1,ly=last/3-1;
 if(r2<(last==4?.0025:.0012))return F_GAZE5;
 int u=a>b*(lx?.34:.51)?(x<0?-1:1):0;
 int v=b>a*(ly?.34:.51)?(y<0?-1:1):0;
 int strong=prev>=F_GAZE1&&prev<=F_GAZE9&&prev!=F_GAZE5;
 return (r2>(strong?.021:.038)?F_GAZE5:F_SOFT5)+3*v+u;
}
static void observe(double x,double y,double dt){
 int target=sector(x,y,attentionPose);
 if(target!=requestedPose){requestedPose=target;attentionAge=0;}
 if(target==attentionPose){attentionAge=0;return;}
 attentionAge+=min2(.04,dt);
 // Follow one 60 Hz pointer sample; the sector overlap still owns its
 // neighbours, but a head turn must no longer wait out the old 50 ms lock.
 if(attentionAge<.015)return;
 attentionAge=0;
 int a=(attentionPose-F_GAZE1)%9,b=(target-F_GAZE1)%9;
 int ax=a%3-1,ay=a/3-1,bx=b%3-1,by=b/3-1;
 int dot=ax*bx+ay*by;
 // Re-evaluate from the visible frame after every 50ms, including a
 // reversal. Never schedule a stale destination behind the current one.
 if(a!=4&&a!=b&&dot<=0&&attentionPose<F_SOFT1)attentionPose=F_SOFT1+a;
 else if(a!=4&&b!=4&&dot<0)attentionPose=F_GAZE5;
 else if(a!=b&&dot<=0&&target<F_SOFT1&&b!=4)attentionPose=F_SOFT1+b;
 else attentionPose=target;
}
// A side-on cat's eyes are ahead of the centre of the canvas. Use a
// fixed anatomical anchor, not the current muzzle, to avoid feedback.
static int axisOf(double value,int last,double inner,double outer){
 if(value>(last>0?inner:outer))return 1;
 if(value<-(last<0?inner:outer))return -1;
 return 0;
}
static void watchSide(double x,double y,double dt){
 int prev=attentionPose-F_PROFILE1,u=prev%3-1,v=prev/3-1;
 int tx=axisOf(x-.245,u,.064,.104);
 int ty=axisOf(y-.015,v,.095,.149);

 // A few pixels of tremor at a seam can keep resetting the combined
 // target. Rescue only a clear, sustained request on the other axis.
 // Ordinary sweeps still use the original 58 ms lock and level pose.
 int prior=requestedPose-F_PROFILE1;
 double step=min2(dt,.045);
 double dx=absd(x-.245),dy=absd(y-.015);
 int seamX=absd(dx-(u && (x-.245)*u>0?.064:.104))<.018;
 int seamY=absd(dy-(v && (y-.015)*v>0?.095:.149))<.018;
 // At the inner pitch seam a tiny vertical tremor must not keep
 // reclassifying a horizontal turn. Finish one column in the current
 // row. A distinct pitch change still takes priority on every sample.
 if(v && tx!=u && seamY && (y-.015)*v>0)ty=v;
 int target=F_PROFILE5+tx+3*ty;
 yawAge=tx!=u && (dx>.125||dx<.044) && seamY
        ? (prior%3-1==tx?yawAge:0)+step:0;
 pitchAge=ty!=v && (dy>.17||dy<.075) && seamX
          ? (prior/3-1==ty?pitchAge:0)+step:0;
 if(requestedPose!=target){requestedPose=target;attentionAge=0;}
 if(attentionPose==target){attentionAge=0;return;}
 attentionAge+=step;
 // Ordinary turns follow one pointer sample; keep the longer 58 ms lock
 // only at the threshold seams, where it damps hand tremor.
 if(attentionAge<((seamX||seamY)?.058:.015) && yawAge<.095 && !(pitchAge>=.095 && tx==u))return;
 yawAge=pitchAge=attentionAge=0;
 // A change of column is not a change in gaze height. Step through
 // the centre column in the same row, even on a complete reversal.
 // Only level the head when the requested row actually changes.
 if(v && v!=ty)v=0;
 else if(u!=tx)u+=(tx>u?1:-1);
 else v=ty;
 attentionPose=F_PROFILE5+u+3*v;
}
static double cx,baseY,clockS,age,deadline,lastTap=-2,scale=1,side=208,napLen;
static double startX,startY,goalX,goalY,arc,trip,hover,dragX,dragY,px,py,watchX,watchY,chaseUntil;
static int place,landing,afterFlight=-1,mode,facing=-1,fixed,drag,pressed,sz=NORMAL,wake,afterWake=-1;
static Word seed=3745347;
static double random01(void){seed=seed*1664525+1013904223;return (seed>>8)/16777216.;}
static double leftEdge(void){return work.l+side*.469;}
static double rightEdge(void){return work.r-side*.469;}
static double topEdge(void){return work.t+side*.618;}
static int valid(void){return ledge.t>=topEdge()&&ledge.t<work.b-side*.14&&min2(ledge.r,work.r)-max2(ledge.l,work.l)>side*.7;}
#include "windows.h"
static double leftOf(int p){return p==EDGE?max2(leftEdge(),ledge.l+side*.27):leftEdge();}
static double rightOf(int p){return p==EDGE?min2(rightEdge(),ledge.r-side*.27):rightEdge();}
static double floorOf(int p){return p==EDGE?rail(ledge):p==CEILING?topEdge():work.b;}
static int seated,tailPose,tailGoal;
#include "transitions.h"
// A pointer placed just behind the paws should not become a distant
// target because the cat was still slowing down when it arrived.
static double chaseGap(double x){
 double g=(bound(x,leftOf(place),rightOf(place))-cx)/side;
 double original=g+brakeDrift;
 if(absd(original)<=.41&&absd(g)<.54&&g*brakeDrift<0)return original;
 return g;
}
// Animation accents have a private clock and do not change pursuit RNG.
static Word accentSeed=94167;
static double variation(void){
 accentSeed=accentSeed*1664525+1013904223;
 return (accentSeed>>8)/16777216.;
}
static double caress,blinkAt,blinkEnd,swishAt;
static double quietSince,quietX,quietY,halfUntil,closeUntil;
static int quietMode,napCycle;
static Word moodSeed=172492;
static double moodRandom(void){
 moodSeed=moodSeed*1664525+1013904223;
 return (moodSeed>>8)/16777216.;
}
// Eye states are independent of gaze selection. Only relaxed stillness
// allows a long doze. Intentional pointer motion wakes via a brief squint.
static int eyelidState(double x,double y){
 int alert=pressed||clockS<chaseUntil;
 // Distant pointer movement should not keep a resting cat awake.
 int active=(alert||mode!=REST)&&(absd(x-quietX)+absd(y-quietY)>side*.035);
 if(active||!quietMode){
  quietX=x;quietY=y;quietSince=clockS;quietMode=1;
  if(blinkEnd>clockS){
   blinkEnd=clockS+(clockS>=halfUntil&&clockS<closeUntil?.085:0);
   closeUntil=halfUntil=clockS;
  }
  if(blinkAt<clockS+.62)blinkAt=clockS+.62;
 }
 if(caress>clockS){
  double remaining=caress-clockS;
  return remaining>1.01||remaining<.32?1:2;
 }
 if(clockS>=blinkAt&&!active){
  double quiet=clockS-quietSince;
  int nap=!alert&&quiet>5.5&&napCycle%3==1;
  int squint=!alert&&quiet>2&&napCycle%3==2;
  napCycle++;
  halfUntil=clockS+(nap?.52:squint?.78:.19)+moodRandom()*.12;
  closeUntil=halfUntil+(nap?1.1+moodRandom()*.85:squint?0:.26+moodRandom()*.19);
  blinkEnd=closeUntil+(nap?.62:squint?.23:.26)+moodRandom()*.13;
  blinkAt=blinkEnd+1.95+moodRandom()*1.15;
 }
 if(clockS>=blinkEnd)return 0;
 return clockS<halfUntil||clockS>=closeUntil?1:2;
}

static double tailTick;
static int returning,tucking;
static int expression(int id,double mx,double my){
 int front=looking(id);
 if(!front){seated=tailPose=tailGoal=returning=tucking=0;}
 else if(!seated){
  // Arrive with the tail already resting beside the haunch.
  seated=1;tucking=returning=0;tailPose=16;tailGoal=16;swishAt=clockS+.65;tailTick=clockS+.075;
 }else if(mode==LOOK&&hover-clockS<.73&&clockS>=chaseUntil&&!pressed){
  if(!tucking){tucking=1;returning=0;tailGoal=16;tailTick=clockS;}
 }else if(tucking){
  tucking=0;tailGoal=16;tailTick=clockS;swishAt=clockS+1.2;
 }else if(tailPose==tailGoal&&clockS>=swishAt){
  if(returning){tailGoal=16;returning=0;}
  else if(tailPose==16){tailGoal=variation()<.7?10:11;}
  else{tailGoal=variation()<.6?24:25;returning=1;}
  tailTick=clockS;
 }
 if(front&&tailPose!=tailGoal&&clockS>=tailTick){
  int dir=tailGoal>tailPose?1:-1;
  tailPose+=dir;
  // Thin only nearly identical poses, symmetrically on the return.
  if(tailPose>=15&&tailPose<=23&&(tailPose&1))tailPose+=dir;
  // One exposure per callback even after a stall. Ease at the tip.
  double period=tucking?.056:tailPose>21?.085:.071;
  tailTick=clockS+period;
  if(tailPose==tailGoal){
   if(tailPose==16){returning=0;swishAt=clockS+.95+variation()*2.6;}
   else swishAt=clockS+.08+variation()*.25;
  }
 }
 int lid=0;
 if(tracking(id)||id==F_BRIDGE2||id==F_JUMP1||id==F_JUMP9){
  lid=eyelidState(mx,my);
 }else{quietMode=0;blinkEnd=0;}
 if(mode==REACH)lid=age<.20||age>=1.58?0:age<.49||age>=1.23?1:2;
 if(mode==SNACK&&id==F_MEAL1)lid=age>.11&&age<.48;
 if(mode==PLAY)lid=(id==F_PLAY1&&age>.07&&age<.34)||(id==F_PLAY9&&age>1.9);
 if(mode==YARN)lid=(id==F_BALL1&&age>.06&&age<.32)||(id==F_BALL9&&age>1.45);
 if(mode==DOWN&&id==F_SLEEP5)lid=!wake&&age>.35;
 if(front&&tailPose)return SWISH0+(lid*18+id-F_GAZE1)*SWISH_N+tailPose-10;
 if(lid==1){
  return HALF_START+eyelids[id]-111;
 }
 int closed=lid==2;

 return closed?eyelids[id]:id;
}
static void stroke(void){
 caress=clockS+1.24;blinkEnd=0;blinkAt=clockS+3.4+moodRandom()*1.5;hover=clockS+1.5;
}
// Idle-only gesture. Keep both planted front paws through the repeated strokes.
static int grooming,phaseG,strokes;
static int lungStep,lungPeak,lungDirection;
static double breathAt,breathRate;
static int breathe(void){
 if(clockS>=breathAt){
  if(!lungStep){
   lungPeak=5+(int)(variation()*3);
   breathRate=.89+.24*variation();lungDirection=1;
  }
  lungStep+=lungDirection;
  double gap=lungDirection>0?.165:.225;
  if(lungStep==lungPeak){lungDirection=-1;gap=.21;}
  else if(lungStep==0)gap=.29+.35*variation();
  else if(lungStep<3)gap*=1.12;
  breathAt=clockS+gap*breathRate;
 }
 return BREATH0+lungStep;
}
static double dueG,nextG;
static const int scratchSeq[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0};
static int scratch(double mx,double my){
 if(!grooming){
  if(clockS<dueG||age<2.65||pressed||drag||hover>clockS||chaseUntil>clockS||
     absd(mx-cx)+absd(my-baseY+.41*side)<side*1.85||oldIndex!=F_BRIDGE2)return -1;
  phaseG=0;grooming=1;strokes=1+(int)(variation()*2);
  nextG=clockS+.08;dueG=clockS+32+variation()*48;
 }
 if(!pressed&&clockS>=nextG){
  if(phaseG==20&&strokes>0){phaseG=11;strokes--;}
  else phaseG++;
  if(phaseG==sizeof scratchSeq/sizeof *scratchSeq){grooming=0;age=0;return -1;}
  int step=scratchSeq[phaseG];
  nextG=clockS+(step<6?.089:step<10?.071:.046);
 }
 return SCRATCH0+scratchSeq[phaseG];
}
static void act(int motion,double seconds){
 grooming=0;
 if(motion==DOZE){lungStep=0;breathAt=clockS+.26;}
 if(motion!=LOOK&&motion!=LOVE)caress=0;
 if(motion!=LOOK||clockS>=chaseUntil)brakeDrift=0;
 settle=0;
 if(motion!=LOOK||mode!=LOOK)aim(F_BRIDGE2);
 if(motion==LOOK&&clockS<chaseUntil&&!looking(attentionPose))aim(F_JUMP1);
 connect(mode,motion,facing);
 if(motion!=DASH&&motion!=STRIDE){speed=0;turnWait=0;}
 if((motion==STRIDE||motion==DASH)&&mode!=DASH&&mode!=STRIDE){gait=.20;speed=0;}
 mode=motion;age=0;deadline=seconds>0?seconds:(double)counts[motion]/rates[motion];}
static void idle(void){act(REST,3.2+random01()*5);}
static void fly(int p,double x,int next){
 wake=0;afterWake=-1;
 startX=cx;startY=baseY;landing=p;goalX=bound(x,leftOf(p),rightOf(p));goalY=floorOf(p);afterFlight=next;
 double d=absd(goalX-startX)+absd(goalY-startY);
 trip=bound(.53+d/(side*7),.54,1.16);
 arc=bound(side*.37+absd(goalX-cx)*.06,0,max2(0,min2(goalY,baseY)-work.t-side*.72));
 if(absd(goalX-startX)>side*.06)facing=goalX>startX?1:-1;
 act(FLY,trip);
}
// Retarget an existing flight. A fall from an already occupied window
// starts a new flight and must never replay a previously delivered action.
static void lostLedge(void){
 anchorID=0;
 fly(GROUND,cx,mode==FLY?afterFlight:-1);
}
static void resizePet(void){
 side=ir(bound((sz==SMALL?180:sz==LARGE?360:260)*scale,40,min2(MAXDIM,min2(work.r-work.l,work.b-work.t)*.94)));
}
void environment(RectD r,RectD e,double dpi){
 if(r.r-r.l<80||r.b-r.t<80)return;
 RectD prev=ledge;work=r;scale=bound(dpi,.5,6);resizePet();
 if(nSurfaces<0)ledge=e;
 if(drag)return;
 int anchored=(mode==FLY?landing==EDGE:place==EDGE);
 if(anchored){
  if(nSurfaces>=0){
   int k=lookup(anchorID);
   if(k<0||!eligible(surfacesList[k].box)){lostLedge();return;}
   ledge=surfacesList[k].box;attachedInside=inside(ledge);
  }else if(!valid()){lostLedge();return;}
  double delta=ledge.l-prev.l;
  if(mode==FLY)goalX+=delta;
  else {cx=bound(cx+delta,leftOf(EDGE),rightOf(EDGE));baseY=rail(ledge);}
 }
 if(mode==FLY){
  goalX=bound(goalX,leftOf(landing),rightOf(landing));goalY=floorOf(landing);
 }else baseY=floorOf(place);
}
int start_pet(const Byte *data,unsigned long long length,RectD r,double dpi){
 int total=BLOCKS;
 if(!data||length<4u*(total+1)||number(data)!=4u*(total+1)||number(data+total*4)!=length)return 0;
 for(int i=0;i<total;i++)if(number(data+4*i)>=number(data+4*i+4))return 0;
 grooming=0;dueG=clockS+5+variation()*8;quietMode=napCycle=0;blinkAt=clockS+1.65;caress=blinkEnd=0;seated=tailPose=tailGoal=0;atlas=data;plate=oldIndex=-1;
#ifdef BALA_BLEND
 mixFrom=-1;mixK=1;mixDrawn=0;mixDrawnK=1;mixStep=0;
#endif
 work=r;scale=dpi;resizePet();cx=r.l+(r.r-r.l)*.78;baseY=r.b;
#ifndef BALA_NATIVE_PLATE
 f.pixels=(const Byte*)pixels;
#endif
 idle();return 1;
}
void down(double x,double y){pressed=1;px=x;py=y;dragX=cx-x;dragY=baseY-y;}
void move_pet(double x,double y){
 if(!pressed)return;
 if(!drag&&absd(x-px)+absd(y-py)>4*scale){
  if(queueLength&&(hoverOrigin||clockS<chaseUntil))facing=oldFacing;
  drag=1;afterFlight=-1;chaseUntil=0;wake=0;afterWake=-1;act(HELD,9999);}
 if(drag){cx=x+dragX;baseY=y+dragY;}
}
void up(double x,double y){
 if(!pressed)return;
 move_pet(x,y);pressed=0;
 if(drag){
  drag=0;lastTap=-2;
  cx=bound(cx,leftEdge(),rightEdge());baseY=bound(baseY,topEdge(),work.b);
  int close=choose(2);
  int dest=close&&(nSurfaces>=0||(cx>=ledge.l&&cx<=ledge.r&&absd(baseY-ledge.t)<side*.34))?EDGE:baseY<=topEdge()+side*.05?CEILING:GROUND;
  autoAt=clockS+20;
  fly(dest,dest==EDGE?selectedX:cx,-1);return;
 }
 int twice=clockS-lastTap<.4;
 lastTap=twice?-2:clockS;
 if(twice){command(TOY);return;}
 // Touch never cancels a chase or rewinds a turn the cat has begun.
 if(checked(CHASE)){if(mode==LOOK)stroke();return;}
 if(mode==LOOK&&(tracking(attentionPose)||queueLength)){
  stroke();autoAt=clockS+16;
  return;
 }
 command(PET);
}
static void stroll(void){
 if(rightOf(place)-leftOf(place)<side*.15){idle();return;}
 if(cx-leftOf(place)<side*.32)facing=1;
 else if(rightOf(place)-cx<side*.32)facing=-1;
 else if(random01()<.5)facing=-facing;
 act(STRIDE,3.2+random01()*5.4);
}
void command(int id){
 if(id>=SMALL&&id<=LARGE){sz=id;environment(work,ledge,scale);return;}
 if(id==STAY){
  fixed=!fixed;
  if(fixed){
   chaseUntil=0;
   if(afterFlight==CHASE||afterFlight==WALK)afterFlight=-1;
   if(mode==STRIDE||mode==DASH)idle();
  }
  return;
 }
 if(drag)return;
 if(mode==FLY&&id==CHASE&&afterFlight==CHASE){afterFlight=-1;return;}
 if(id==CHASE&&chaseUntil>clockS){chaseUntil=0;if(mode==DASH)idle();return;}
 chaseUntil=0;
 if(mode==DOWN&&queueLength){
  // No sleep plate displayed yet; cancel the intention rather than wake up.
  wake=0;afterWake=-1;mode=REST;
 }
 if(mode==DOZE||mode==DOWN){
  if(!wake&&mode==DOWN){double remaining=deadline-age;act(DOWN,0);age=bound(remaining,0,deadline);}
  else if(!wake)act(DOWN,0);
  wake=1;afterWake=id;return;
 }
 if(id!=PERCH&&id!=HOME)autoAt=clockS+16;
 if(mode==FLY&&id!=HOME&&id!=PERCH){afterFlight=id;return;}
 switch(id){
  case PET:
   stroke();
   if(mode==LOOK&&(tracking(attentionPose)||queueLength)){
    break;
   }
   if(mode==LOVE&&profile(attentionPose)){age=0;break;}
   act(LOVE,0);break;
  case FOOD:act(SNACK,0);break;
  case NAP:napLen=3600;act(DOWN,0);break;
  case TOY:act(PLAY,0);break;
  case BALL:act(YARN,0);break;
  case STRETCH:act(REACH,0);break;
  case WALK:fixed=0;stroll();break;
  case CHASE:fixed=0;brakeDrift=0;chaseUntil=clockS+30;nextPounce=clockS+.72;restTime=0;act(LOOK,30);break;
  case PERCH:autoAt=clockS+24;if(choose(1))fly(EDGE,selectedX,-1);
             else fly(CEILING,cx,-1);break;
  case HOME:autoAt=clockS+35;anchorID=0;fly(GROUND,bound(cx,leftEdge(),rightEdge()),-1);break;
  default:idle();
 }
}
int checked(int id){return id==sz||(id==STAY&&fixed)||(id==CHASE&&(clockS<chaseUntil||(mode==FLY&&afterFlight==CHASE)))||(id==NAP&&(mode==DOZE||(mode==DOWN&&!wake)));}
static void next(void){
 if(mode==FLY){
  int request=afterFlight;
  afterFlight=-1; // Consume before dispatch, including toggles.
  baseY=goalY;cx=goalX;place=landing;if(place!=EDGE)anchorID=0;
  idle();
  if(request>0)command(request);
  else if(chaseUntil>clockS)act(LOOK,2);
  return;
 }
 if(mode==DOWN){
  if(wake){wake=0;idle();if(afterWake>0)command(afterWake);afterWake=-1;}
  else act(DOZE,napLen);
  return;
 }
 if(mode==DOZE){wake=1;afterWake=STRETCH;act(DOWN,0);return;}
 if(mode!=REST||clockS<chaseUntil){idle();return;}
 double r=random01();
 if(!fixed&&place!=GROUND&&r<.27)fly(GROUND,cx+side*.8*facing,-1);
 else if(!fixed&&r<.38)stroll();
 else if(!fixed&&r<.48&&clockS>=autoAt&&place!=EDGE&&choose(0)){autoAt=clockS+24;fly(EDGE,selectedX,-1);}
 else if(r<.57)command(STRETCH);
 else if(r<.69)command(BALL);
 else if(r<.77)command(FOOD);
 else if(r<.86)command(TOY);
 else {napLen=12+random01()*23;act(DOWN,0);}
}
Frame tick(double dt,double mx,double my){
 dt=bound(dt,0,.5);clockS+=dt;
#ifdef BALA_BLEND
 mixStep=dt/(BLEND_MS/1000.0);
 if(mixFrom>=0&&mixK<1){mixK+=mixStep;if(mixK>1)mixK=1;}
#endif
 // A new chase command arrives without pointer coordinates. When its
 // first sample is already far away, route from the current pose straight
 // into pursuit instead of finishing the return to idle and starting over.
 if(queueLength&&firstStep&&!hoverOrigin&&!drag&&!pressed&&mode==LOOK&&chaseUntil>clockS){
  double g=chaseGap(mx);
  if(absd(g)>.41){facing=g>0?1:-1;turnWait=0;act(DASH,31);}
 }
 if(queueLength&&!drag){
  checkHoverReturn(mx,my);
  // A moving target can reverse while the shoulders are still turning.
  // Keep the existing debounce for a stationary gaze.
  if(!pressed&&mode==DASH&&chaseUntil>clockS){
   double g=chaseGap(mx);
   if(g*facing<-.41){
    turnWait+=dt;
    // Unwind before the frontal seam if the pointer is already back.
    if(turnWait>=.05||(oldFacing!=facing&&oldIndex==F_BRIDGE9)){facing=-facing;turnWait=0;connect(mode,DASH,facing);}
   }else turnWait=0;
  }
  if(!pressed&&queueLength&&!firstStep){
   elapsed+=dt;
   if(elapsed>=posePeriod){
    // Never skip a pose on a late callback or on the first tick after a menu.
    elapsed=min2(elapsed-posePeriod,posePeriod*.5);
    stepIndex++;
   }
  }
  if(stepIndex<queueLength)return showTransition();
  queueLength=0;age=0;dt=0;
 }
 if((!pressed||drag)&&!grooming)age+=dt;
 if(!grooming&&!pressed&&!fixed&&mode==REST&&absd(mx-cx)+absd(my-baseY+side*.414)>side*1.8&&clockS>=autoAt&&nSurfaces>0&&place==GROUND&&chaseUntil<=clockS){
  autoAt=clockS+24;
  if(choose(0))fly(EDGE,selectedX,-1);
 }
 if(!grooming&&!pressed&&age>=deadline){
  if(mode==LOVE&&profile(attentionPose)&&hover>clockS){
   // Release the petting gesture without leaving the visible pose.
   mode=LOOK;age=0;deadline=1.5;
  }else next();
 }
 if(mode==DASH&&clockS>=chaseUntil)idle();
 int chasing=clockS<chaseUntil && mode!=FLY && !drag;
 if(chasing&&!pressed){
  // Pounces use the actual pointer and landing coordinates.
  int high=my<baseY-side*.618;
  if(high)brakeDrift=0;
  double gap=chaseGap(mx);
  if(absd(gap)>.41||gap*brakeDrift>=0)brakeDrift=0;
  // A high pointer is pursued with the existing leap, including while
  // already running toward it. Land under the pointer and resume.
  int pounce=high&&clockS>=nextPounce&&baseY>topEdge()+side*.16&&my>=work.t&&mx>=work.l&&mx<=work.r;
  if(mode==DASH&&pounce&&gap*facing>0&&absd(gap)<=1.){
   nextPounce=clockS+1.6;fly(place,cx+gap*side,-1);
   arc=bound(baseY-my-side*.469,side*.22,baseY-topEdge()+side*.1);restTime=0;
  }else if(mode!=DASH && absd(gap)>.41){
   if(gap*facing<0){turnWait+=dt;if(turnWait>.115){facing=-facing;turnWait=0;act(DASH,31);restTime=0;}}
   else{turnWait=0;act(DASH,31);restTime=0;}
  }else if(mode==LOOK&&gap*facing<-.24&&!high){
   // Close, behind and steady: collect the feet and turn in place.
   restTime=0;turnWait+=min2(.05,dt);
   if(turnWait>=.14){
    turnWait=0;facing=-facing;act(LOOK,31);aim(F_JUMP9);
   }
  }else if(mode!=DASH){
   restTime+=dt;turnWait=0;
   if(restTime>.5 && pounce){
    nextPounce=clockS+1.6;fly(place,cx+gap*side,-1);
    arc=bound(baseY-my-side*.469,side*.22,baseY-topEdge()+side*.1);restTime=0;
   }
  }
 }
 if(queueLength)return showTransition();
 if((mode==DASH||mode==STRIDE)&&!pressed){
  double gap=(bound(mx,leftOf(place),rightOf(place))-cx)/side*facing;
  double edge=(facing>0?rightOf(place)-cx:cx-leftOf(place))/side;
  double target=mode==DASH?bound((gap-.19)*4.4,0,1.42):.55*soft((deadline-age)/.28);
  target=min2(target,bound(edge*6.5,0,2));
  double brake=mode==DASH&&gap<0?10.:6.9;
  int nearby=mode==DASH&&gap<0&&my>=baseY-side*.618&&chaseGap(mx)*facing>=-.41;
  if(!nearby)brakeDrift=0;
  int steps=(int)(dt*120)+1;
  double dv=dt/steps;
  for(int j=0;j<steps;j++){
   speed+=bound(target-speed,-brake*dv,5.3*dv);
   if(nearby)brakeDrift+=facing*speed*dv;
   cx+=side*facing*speed*dv;
   gait+=speed*dv/.705;
   if(gait>=1)gait-=1;
  }
  if(mode==DASH&&target<.16&&speed<.16){
   if(chaseGap(mx)*facing<-.41){facing=-facing;turnWait=0;speed=0;gait=.20;act(DASH,31);}
   else{
    act(LOOK,31);
    if(my>=baseY-side*.29)aim(F_JUMP9);
   }
   restTime=0;
  }
  else if(mode==STRIDE&&edge<.025){
   cx=bound(cx,leftOf(place),rightOf(place));facing=-facing;
   fly(place,cx+facing*side*.38,-1);
  }
 }
 if(queueLength)return showTransition();
 if(mode==FLY){
  double u=bound((age/trip-.30)/.48,0,1),s=u*u*(3-2*u);
  cx=startX+(goalX-startX)*s;
  baseY=startY+(goalY-startY)*s-4*arc*u*(1-u);
 }
 cx=bound(cx,leftEdge(),rightEdge());
 if(mode!=FLY&&!drag){cx=bound(cx,leftOf(place),rightOf(place));baseY=floorOf(place);}
 baseY=bound(baseY,work.t+side*(mode==FLY?.595:.618),work.b);
 f.size=(int)side;f.x=ir(cx-side*.5);f.y=ir(baseY-side*.875);
 if((mode==REST||mode==LOOK||mode==LOVE)&&!pressed){
  double x=(mx-cx)/side*facing,y=(my-baseY)/side+.414;
  double r2=x*x+y*y;
  int near=r2<(tracking(attentionPose)?2.25:1.69);
  int moved=absd(mx-watchX)+absd(my-watchY)>.3*scale;
  if(near&&(moved||r2<.56||tracking(attentionPose)||mode==LOVE)){
   hover=clockS+.85;watchX=mx;watchY=my;
  }
  if(mode==LOVE){
   if(near){
    if(!profile(attentionPose))aim(F_PROFILE6);
    watchSide(x,y,dt);
   }else if(profile(attentionPose)&&clockS>=hover)aim(F_BRIDGE2);
  }else if(chasing||hover>clockS){
   if(mode==REST){act(LOOK,2);if(queueLength)return showTransition();}
   deadline=age+1.5;
   if(near){
    settle+=min2(dt,.05);
    if(profile(attentionPose))watchSide(x,y,dt);
    else if(looking(attentionPose))observe(x,y,dt);
    else if(!chasing&&x>.17&&absd(y)<.215&&settle>=.055){
     aim(F_PROFILE6);
     watchSide(x,y,dt);
    }
    else if(settle>=(chasing?.32:.085)){
     // Plant all four feet before tracking; the head can now follow a
     // pointer across the midline without flipping the animal's body.
     aim(F_GAZE5);
     queueLength=stepIndex=0;elapsed=0;firstStep=1;hoverOrigin=0;posePeriod=.038;
     addPose(F_BRIDGE7,facing);addPose(F_BRIDGE8,facing);addPose(F_BRIDGE9,facing);
     return showTransition();
    }
   }else settle=0;
  }else if(mode==LOOK){
   idle();
   if(queueLength)return showTransition();
  }
 }
 int i=(int)(age*rates[mode])%counts[mode];
 if(mode==FLY)i=ir(bound(age/trip,0,1)*(counts[FLY]-1));
 if(mode==DOWN&&wake){
   double phase=age/deadline;
   double reach=phase;
   i=counts[DOWN]-1-ir(reach*(counts[DOWN]-1));
  }
 if(mode==STRIDE||mode==DASH)i=((int)(gait*counts[mode]))%counts[mode];
 for(int j=0;j<mode;j++)i+=counts[j];
 int id=timeline[i];
 // Do not use front-facing blink composites on a side-on body.
 if(mode==LOOK)id=attentionPose;
 else if(mode==LOVE)id=profile(attentionPose)?attentionPose:F_BRIDGE2;
 else if(mode==REST||mode==HELD||id==F_SLEEP1)id=F_BRIDGE2;
 int g=mode==REST?scratch(mx,my):-1;
 if(g>=0)id=g;
 if(mode==DOZE)id=F_SLEEP9;
 int visual=g>=0?g:mode==DOZE?breathe():id==F_SLEEP9?BREATH0:expression(id,mx,my);
 render(visual,facing,(int)side);
 // Route interruptions by skeleton pose. Cache and hit-test the actual exposure.
 if(plate==visual)oldIndex=id;
 shownPose=id;
 f.delay=grooming?15:profile(attentionPose)&&attentionPose!=requestedPose?16:mode==DOZE?(int)bound((breathAt-clockS)*1000+1,18,110):mode==REST?62:mode==LOOK?(attentionPose==requestedPose?25:16):(mode==STRIDE||mode==DASH||mode==FLY||drag)?15:25;
 return f;
}
const unsigned char *full_resolution(void){
#ifdef BALA_BLEND
 return (const Byte*)((mixFrom>=0&&mixK<1)?mixBuffer:source);
#else
 return (const Byte*)source;
#endif
}
int mirrored(void){return oldFacing<0;}

int on_ledge(void){return place==EDGE||(mode==FLY&&landing==EDGE);}
