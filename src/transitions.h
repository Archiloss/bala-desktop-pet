// The route is rooted at the standing handoff pose. Build both branches
// from observed plate IDs and strip the shared suffix. No mode-based rewind.
enum { ROUTE_CAP=36 };
static int pendingFrames[ROUTE_CAP],pendingDir[ROUTE_CAP],queueLength;
static double elapsed;
static int hoverOrigin;
static int firstStep,stepIndex,shownPose=-1;
static double posePeriod=.032;
typedef struct {int pose[16],n;} Route;
static void push(Route *r,int k){
 if(r->n<16&&(!r->n||r->pose[r->n-1]!=k))r->pose[r->n++]=k;
}
static Route branch(int k){
 Route r={0};
 push(&r,k);
 if(k>=SCRATCH0&&k<BREATH0){
  // Lower the visible hind paw before leaving a seated pose.
  for(int j=(k-SCRATCH0>10?10:k-SCRATCH0-1);j>=0;j--)push(&r,SCRATCH0+j);
 }else if(k>=F_MEAL1&&k<=F_MEAL9){
  if(k==F_MEAL9)push(&r,F_MEAL7);
  if(k>=F_MEAL4)push(&r,F_MEAL3);
  if(k>=F_MEAL2)push(&r,F_MEAL2);
  push(&r,F_MEAL1);
 }else if(k>=F_PLAY1&&k<=F_PLAY9){
  if(k>=F_PLAY7){
   if(k==F_PLAY9)push(&r,F_PLAY8);
   push(&r,F_PLAY7);
  }else for(int i=k-1;i>=F_PLAY2;i--)push(&r,i);
  push(&r,F_PLAY1);
 }else if(k>=F_BALL1&&k<=F_BALL9){
  for(int i=k-1;i>=F_BALL1;i--)push(&r,i);
  push(&r,F_BRIDGE6);push(&r,F_BRIDGE5);
 }else if(profile(k)){
  int col=(k-F_PROFILE1)%3;
  if(k<F_PROFILE4||k>F_PROFILE6)push(&r,F_PROFILE4+col);
  if(col==0)push(&r,F_PROFILE5);
  push(&r,F_PROFILE6);
 }else if(k==F_BRIDGE6)push(&r,F_BRIDGE5);
 else if((k>=F_STRIDE1&&k<=F_STRIDE9)||(k>=F_PASS8&&k<=F_PASS7)){
  if(k==F_STRIDE1||k==F_STRIDE9)push(&r,F_STRIDE6);
  push(&r,F_BRIDGE3);
 }else if(k>=F_MOTION1&&k<=F_MOTION3){
  if(k==F_MOTION3)push(&r,F_MOTION2);
  push(&r,F_MOTION1);push(&r,F_BRIDGE3);
 }

 push(&r,F_BRIDGE2);
 return r;
}
static int firstPose(int mode){
 switch(mode){
 case SNACK:return F_MEAL1;
 case YARN:return F_BALL1;
 case PLAY:return F_PLAY1;
 case REACH:return F_MOTION1;
 case STRIDE:case DASH:return F_SWING5;
 case FLY:return F_JUMP1;
 default:return F_BRIDGE2;
 }
}
// Signed position along the turn. Both directions meet at the same
// head-on plate, before changing handedness.
static const int pivot[]={F_BRIDGE9,F_BRIDGE8,F_BRIDGE7,F_BRIDGE2};
static int pivotPosition(int k){
 for(int i=0;i<3;i++)if(pivot[i]==k)return i;
 return -1;
}
static void addPose(int k,int d){
 if(queueLength<ROUTE_CAP){
  pendingFrames[queueLength]=k;pendingDir[queueLength++]=d;
 }
}
static void connect(int old,int next,int dir){
 int from=oldFacing,k=shownPose;
 hoverOrigin=0;
 if(next==HELD||oldIndex<0){queueLength=0;return;}
 if((old==DOWN&&next==DOZE)||(old==DOZE&&next==DOWN)||(old==DOWN&&next==DOWN))return;
 if(!queueLength&&old==next&&dir==from&&next!=SNACK&&next!=PLAY&&next!=YARN&&next!=REACH)return;
 if(!queueLength&&from==dir&&k==F_BRIDGE2&&(next==REST||next==LOOK||next==LOVE||next==DOWN))return;
 queueLength=stepIndex=0;elapsed=0;firstStep=1;
 posePeriod=(next==DASH||next==LOOK||from!=dir)?.032:.039;
 int dest=firstPose(next),p=pivotPosition(k);
 Route a=branch(k),b=branch(dest);
 // For stationary attention, let the gaze lead the shoulders. The
 // frontal frame is the sole orientation seam. Keep the faster route
 // for running or any command interrupting the turn.
 if(looking(k)){
  int a=(k-F_GAZE1)%9;
  if(k<F_SOFT1&&a!=4)addPose(F_SOFT1+a,from);
  if(k!=F_GAZE5)addPose(F_GAZE5,from);
  addPose(F_BRIDGE9,from);p=0;
 }
 if(next==LOOK&&old==LOOK&&from!=dir&&p<0&&
    (k==F_BRIDGE2||k==F_JUMP1||k==F_JUMP9||k==F_JUMP2)){
  hoverOrigin=from;posePeriod=clockS<chaseUntil?.033:.040;
  if(k==F_JUMP2)addPose(F_JUMP9,from);
  addPose(F_BRIDGE1,from);addPose(F_BRIDGE4,from);
  addPose(F_BRIDGE7,from);addPose(F_BRIDGE8,from);addPose(F_BRIDGE9,from);
  addPose(F_BRIDGE8,dir);addPose(F_BRIDGE7,dir);
  addPose(F_BRIDGE4,dir);addPose(F_BRIDGE1,dir);addPose(F_BRIDGE2,dir);
 }else if(p>=0||from!=dir){
  // Finish collecting the paws before pivoting. A second reversal can
  // start directly at any offset, including the head-on plate.
  // Keep the full standing pose on both sides of a running turn.
  if(next==DASH&&old==DASH&&clockS<chaseUntil)posePeriod=.028;
  if(p<0){
   for(int i=1;i<a.n;i++)addPose(a.pose[i],from);
   p=3;
  }
  int pos=p*from;
  while(pos!=3*dir){
   pos+=dir;
   addPose(pivot[pos<0?-pos:pos],pos==0?from:pos<0?-1:1);
  }
  for(int i=b.n-2;i>0;i--)addPose(b.pose[i],dir);
 }else if(old==DASH&&next==LOOK&&clockS<chaseUntil){
  for(int h=1;h<a.n;h++)addPose(a.pose[h],dir);
 }else{
  int i=a.n-1,j=b.n-1;
  while(i>0&&j>0&&a.pose[i-1]==b.pose[j-1]){i--;j--;}
  // The common vertex belongs to the destination if j == 0.
  for(int h=1;h<=i&&h<i+j;h++)addPose(a.pose[h],dir);
  for(int h=j-1;h>0;h--)addPose(b.pose[h],dir);
 }
}
// Until the paws cross, a returning pointer can unwind the *displayed*
// prefix. Re-use the incoming half of the same symmetric sequence.
static void checkHoverReturn(double mx,double my){
 if(!hoverOrigin||firstStep||pressed)return;
 if(oldFacing!=hoverOrigin){hoverOrigin=0;return;}
 double x=(mx-cx)/side*hoverOrigin,y=(my-baseY)/side+.39;
 if(!fixed&&(x<.22||x*x+y*y>2.25))return;
 facing=hoverOrigin;hoverOrigin=0;
 // Append the return after the actual visible pose, without changing
 // its dwell. The optional crouch exit is also safe to replay.
 queueLength=stepIndex+1;
 for(int i=stepIndex-1;i>=0;i--)addPose(pendingFrames[i],facing);
 addPose(F_BRIDGE2,facing);
}
static Frame showTransition(void){
 int k=pendingFrames[stepIndex],d=pendingDir[stepIndex];
 f.x=ir(cx-side*.5);f.y=ir(baseY-side*.875);f.size=(int)side;
 int visible=looking(k)&&tailPose?SWISH0+(k-F_GAZE1)*SWISH_N+tailPose-10:k;
 // Split the existing step handoff without adding a callback or extending
 // the turn. Show the lower tail next to the walking cycle in either direction.
 if(k==F_BRIDGE3){
  int intoWalk=(mode==STRIDE||mode==DASH)&&stepIndex+1==queueLength;
  int outOfWalk=stepIndex==0&&!intoWalk;
  if((intoWalk&&elapsed>=posePeriod*.5)||(outOfWalk&&elapsed<posePeriod*.5))visible=F_STRIDE7;
 }
 // Only turns entering/leaving seated attention carry the tail.
 // Preserve the neutral mirror seam for a standing direction reversal.
 if(k==F_BRIDGE9&&(seated||(mode==LOOK&&looking(attentionPose)&&stepIndex+1==queueLength))){
  int bend=seated&&tailPose>=10?tailPose:16;
  visible=SWISH0+(F_GAZE5-F_GAZE1)*SWISH_N+bend-10;
 }
 render(visible,d,f.size);oldIndex=k;
 if(!looking(k)&&(visible==k||k==F_BRIDGE3))seated=tailPose=0;
 shownPose=k;firstStep=0;
 f.delay=15;
 return f;
}
