// Ordered OS window geometry; no titles, document information or image capture.
static Ledge surfacesList[24];
static int nSurfaces=-1,attachedInside;
static unsigned long long anchorID;
static double autoAt=3.0;
void surfaces(const Ledge*items,int n){
 nSurfaces=(int)bound(n,0,24);
 for(int i=0;i<nSurfaces;i++)surfacesList[i]=items[i];
}
static int eligible(RectD r){
 return r.t<work.b-side*.13 && r.b>work.t+72 && r.b-r.t>90 &&
 min2(r.r,work.r)-max2(r.l,work.l)>side*.78;
}
static int lookup(unsigned long long id){
 for(int i=0;i<nSurfaces;i++)if(surfacesList[i].id==id)return i;
 return -1;
}
static int inside(RectD r){return r.t<work.t+side*.62;}
static double rail(RectD r){return inside(r)?min2(work.b,max2(work.t,r.t)+side*.63):r.t;}
static int visibleAt(int i,double x, double y){
 for(int j=0;j<i;j++){
  RectD r=surfacesList[j].box;
  if(x>r.l-2&&x<r.r+2&&y>=r.t-2&&y<r.b)return 0;
 }
 return 1;
}
static double selectedX;
// reason: 0 automatic, 1 menu, 2 drop. Prefer exposed upper edges.
// Matching the stable window ID keeps the same anchor when the z-order changes.
static int choose(int reason){
 double best=1e10,chosen=cx;
 int which=-1;
 if(nSurfaces<0){selectedX=cx;return valid();}
 for(int i=0;i<nSurfaces;i++){
  RectD r=surfacesList[i].box;
  if(!eligible(r))continue;
  double l=max2(leftEdge(),r.l+side*.29),h=min2(rightEdge(),r.r-side*.29);
  if(h<l)continue;
  double floor=rail(r),dist=floor-baseY;
  if(reason==2&&(cx<r.l||cx>r.r||dist< -side*.36||dist>side*.85))continue;
  double samples[6]={bound(cx,l,h),l,h,l+(h-l)*.33,l+(h-l)*.67,(l+h)*.5};
  for(int k=0;k<6;k++){
   double x=samples[k];
   if(!visibleAt(i,x,inside(r)?floor-side*.25:floor+1))continue;
   double cost=absd(x-cx)*.3+absd(dist)*.18+i*12;
   if(inside(r)&&reason!=2)cost+=side*1.4;
   if(anchorID==surfacesList[i].id&&reason==1)cost+=side*5;
   if(reason==2)cost=absd(dist)+absd(x-cx)+i*6;
   if(reason==0&&absd(x-cx)<side*.18&&h-l>side*1.2)cost+=side;
   if(cost<best){best=cost;which=i;chosen=x;}
  }
 }
 if(which<0)return 0;
 anchorID=surfacesList[which].id;ledge=surfacesList[which].box;
 attachedInside=inside(ledge); selectedX=chosen;
 return 1;
}
