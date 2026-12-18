#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#import <CoreVideo/CoreVideo.h>
#import <dispatch/dispatch.h>
#include "pet.h"
#include "anim.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/resource.h>
#include "quick.h"

static CGFloat top;
static BOOL holding;
static FILE *traceFp;
static int traceSched;
static long traceSeq;
static int bench,benchStage,benchReal;
static double benchStart,benchSeconds=12.0;
static __strong id benchActivity;
static NSPoint benchPointer;
static int useBenchPointer;
static CVDisplayLinkRef displayLink;
static CGDirectDisplayID displayID;
static int displayQueued,displayRunning;
static RectD convert(NSRect r){return (RectD){NSMinX(r),top-NSMaxY(r),NSMaxX(r),top-NSMinY(r)};}
static NSPoint pointer(void){if(useBenchPointer)return benchPointer;NSPoint p=NSEvent.mouseLocation;return NSMakePoint(p.x,top-p.y);}
static NSScreen *atPoint(NSPoint p){for(NSScreen *s in NSScreen.screens)if(NSPointInRect(p,s.frame))return s;return NSScreen.mainScreen;}
typedef struct {
 Ledge items[24];int count;RectD first;double scanMs,scanAt;
} WindowSnapshot;
static dispatch_queue_t windowQueue;
static pthread_mutex_t windowLock=PTHREAD_MUTEX_INITIALIZER;
static int windowBusy,windowReady,windowHave;
static WindowSnapshot windowPending,windowCurrent;
static void scanWindows(RectD area,WindowSnapshot *out){
 double t0=CACurrentMediaTime();
 Ledge objects[24];int count=0;
 NSArray *windows=CFBridgingRelease(CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly|kCGWindowListExcludeDesktopElements,kCGNullWindowID));
 for(NSDictionary *info in windows){
  if([info[(id)kCGWindowOwnerPID] intValue]==NSProcessInfo.processInfo.processIdentifier||[info[(id)kCGWindowLayer] intValue]!=0)continue;
  CGRect r;
  if(!CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)info[(id)kCGWindowBounds],&r))continue;
  if(r.size.width<128||r.size.height<96||CGRectGetMaxX(r)<=area.l||CGRectGetMinX(r)>=area.r||CGRectGetMinY(r)>=area.b||CGRectGetMaxY(r)<=area.t)continue;
  objects[count++]=(Ledge){{r.origin.x,r.origin.y,CGRectGetMaxX(r),CGRectGetMaxY(r)},[info[(id)kCGWindowNumber] unsignedLongLongValue]};
  if(count==24)break;
 }
 out->count=count;memcpy(out->items,objects,(size_t)count*sizeof(Ledge));
 out->first=count?objects[0].box:(RectD){0};
 out->scanMs=(CACurrentMediaTime()-t0)*1000;out->scanAt=CACurrentMediaTime();
}
static void windowScanRequest(RectD area){
 if(!windowQueue)return;
 pthread_mutex_lock(&windowLock);
 int go=!windowBusy;if(go)windowBusy=1;
 pthread_mutex_unlock(&windowLock);
 if(!go)return;
 dispatch_async(windowQueue,^{
  @autoreleasepool{
   WindowSnapshot s;scanWindows(area,&s);
   pthread_mutex_lock(&windowLock);windowPending=s;windowReady=1;windowBusy=0;pthread_mutex_unlock(&windowLock);
  }
 });
}
@interface Panel:NSPanel
@end
@implementation Panel
-(NSRect)constrainFrameRect:(NSRect)frame toScreen:(NSScreen*)screen{return frame;}
-(BOOL)canBecomeKeyWindow{return NO;}
-(BOOL)canBecomeMainWindow{return NO;}
@end
@class Host;
@interface QuickPanel:NSPanel
@property (weak) Host *owner;
@end
@interface QuickView:NSView {
 @public Quick bar;
}
@property (weak) Host *host;
@end
@interface PetView:NSView {
 BOOL rightPending;
 NSPoint start;
}
@property (weak) Host* host;
@end
@interface Host:NSObject<NSApplicationDelegate,NSMenuDelegate>
@property Panel *panel;
@property PetView *view;
@property NSData *data;
@property NSStatusItem *item;
@property NSMenu *actions;
@property QuickPanel *quick;
@property QuickView *buttons;
@property Frame latest;
-(void)openQuick;
-(void)finishQuick:(int)action;
-(void)performID:(int)action;
@property NSTimer *timer;
@property BOOL testing;
-(void)paint;
-(void)refresh;
-(void)syncDisplay;
-(void)applyScan;
@end
static CVReturn displayFired(CVDisplayLinkRef link,const CVTimeStamp *inNow,const CVTimeStamp *inOutputTime,CVOptionFlags flagsIn,CVOptionFlags *flagsOut,void *ctx){
 if(!__sync_bool_compare_and_swap(&displayQueued,0,1))return kCVReturnSuccess;
 Host *host=(__bridge Host*)ctx;
 dispatch_async(dispatch_get_main_queue(),^{
  [host paint];
  __sync_lock_test_and_set(&displayQueued,0);
 });
 return kCVReturnSuccess;
}
@implementation QuickPanel
-(BOOL)canBecomeKeyWindow{return YES;}
-(void)resignKeyWindow{[super resignKeyWindow];if(self.visible)[_owner finishQuick:0];}
@end
@implementation QuickView
-(BOOL)acceptsFirstResponder{return YES;}
-(BOOL)acceptsFirstMouse:(NSEvent*)e{return YES;}
-(BOOL)isFlipped{return YES;}
-(NSPoint)point:(NSEvent*)e{return [self convertPoint:e.locationInWindow fromView:nil];}
-(void)drawRect:(NSRect)r{
 int height=heightQ(&bar)*2;
 NSMutableData *pixels=[NSMutableData dataWithLength:BW*height*4];
 paintQ(&bar,pixels.mutableBytes,BW,height);
 CGDataProviderRef src=CGDataProviderCreateWithCFData((__bridge CFDataRef)pixels);
 CGColorSpaceRef rgb=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
 CGImageRef image=CGImageCreate(BW,height,8,32,BW*4,rgb,kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little,src,NULL,true,kCGRenderingIntentDefault);
 NSImage *im=[[NSImage alloc] initWithCGImage:image size:self.bounds.size];
 [im drawInRect:self.bounds fromRect:NSZeroRect operation:NSCompositingOperationCopy fraction:1 respectFlipped:YES hints:nil];
 CGImageRelease(image);CGColorSpaceRelease(rgb);CGDataProviderRelease(src);
}
-(void)updateTrackingAreas{
 [super updateTrackingAreas];
 for(NSTrackingArea *a in self.trackingAreas)if(a.owner==self)[self removeTrackingArea:a];
 [self addTrackingArea:[[NSTrackingArea alloc] initWithRect:NSZeroRect options:NSTrackingMouseMoved|NSTrackingMouseEnteredAndExited|NSTrackingActiveAlways|NSTrackingInVisibleRect owner:self userInfo:nil]];
}
-(void)mouseMoved:(NSEvent*)e{NSPoint p=[self point:e];if(moveQ(&bar,p.x,p.y))self.needsDisplay=YES;}
-(void)mouseDragged:(NSEvent*)e{[self mouseMoved:e];}
-(void)mouseExited:(NSEvent*)e{moveQ(&bar,-1,-1);self.needsDisplay=YES;}
-(void)mouseDown:(NSEvent*)e{
 if(e.modifierFlags&NSEventModifierFlagControl){[_host finishQuick:0];return;}
 NSPoint p=[self point:e];pressQ(&bar,p.x,p.y);self.needsDisplay=YES;
}
-(void)mouseUp:(NSEvent*)e{NSPoint p=[self point:e];[_host finishQuick:releaseQ(&bar,p.x,p.y)];}
-(void)rightMouseDown:(NSEvent*)e{[_host finishQuick:0];}
-(void)keyDown:(NSEvent*)e{
 switch(e.keyCode){
  case 53:[_host finishQuick:0];return;
  case 36:case 49:case 76:{
   if(bar.hot<0||e.isARepeat)return;
   int id=activateQ(&bar);
   if(id){[_host finishQuick:id];return;}
   break;
  }
  case 123:arrowQ(&bar,-1,0);break;
  case 124:arrowQ(&bar,1,0);break;
  case 125:arrowQ(&bar,0,1);break;
  case 126:arrowQ(&bar,0,-1);break;
  case 48:keyQ(&bar,(e.modifierFlags&NSEventModifierFlagShift)?-1:1);break;
  default:{
   if(!bar.confirm){[super keyDown:e];return;}
   BOOL plain=!(e.modifierFlags&(NSEventModifierFlagControl|NSEventModifierFlagCommand|NSEventModifierFlagOption));
   BOOL x=plain&&[e.charactersIgnoringModifiers.lowercaseString isEqualToString:@"x"];
   if(confirmQ(&bar,x&&!e.isARepeat)){[_host finishQuick:EXIT_APP];return;}
   break;
  }
 }
 self.needsDisplay=YES;
}
@end
@implementation PetView
-(BOOL)acceptsFirstMouse:(NSEvent*)event{return YES;}
-(BOOL)mouseDownCanMoveWindow{return NO;}
-(void)mouseDown:(NSEvent*)e{
 if(self.host.quick.visible){[self.host finishQuick:0];return;}
 if(e.modifierFlags&NSEventModifierFlagControl){[self rightMouseDown:e];return;}
 rightPending=NO;
 NSPoint p=pointer();holding=YES;down(p.x,p.y);[self.host paint];
}
-(void)mouseDragged:(NSEvent*)e{if(!holding){[self rightMouseDragged:e];return;}NSPoint p=pointer();move_pet(p.x,p.y);[self.host paint];}
-(void)mouseUp:(NSEvent*)e{if(!holding){[self rightMouseUp:e];return;}[self.host refresh];holding=NO;NSPoint p=pointer();up(p.x,p.y);[self.host paint];}
-(void)rightMouseDown:(NSEvent*)e{
 rightPending=NO;
 if(holding)return;
 if(self.host.quick.visible){[self.host finishQuick:0];return;}
 start=pointer();rightPending=YES;
}
-(void)rightMouseDragged:(NSEvent*)e{
 NSPoint p=pointer();if(!rightClickQ(p.x,p.y,start.x,start.y,1))rightPending=NO;
}
-(void)rightMouseUp:(NSEvent*)e{
 BOOL armed=rightPending;rightPending=NO;
 NSPoint p=pointer();
 if(armed&&!holding&&rightClickQ(p.x,p.y,start.x,start.y,1))[self.host openQuick];
}
@end
@implementation Host {
 double prev,checkAt;
 BOOL menuOpen,barOpen;
 int steps,changes;
}
-(void)syncDisplay{
 NSScreen *s=bench?NSScreen.mainScreen:(_panel.screen?:NSScreen.mainScreen);
 NSNumber *n=s.deviceDescription[@"NSScreenNumber"];
 CGDirectDisplayID d=n?n.unsignedIntValue:CGMainDisplayID();
 if(displayLink&&displayID==d)return;
 int wasRunning=displayRunning;
 if(displayLink){CVDisplayLinkStop(displayLink);CVDisplayLinkRelease(displayLink);displayLink=NULL;displayRunning=0;displayQueued=0;}
 CVDisplayLinkRef link=NULL;
 if(CVDisplayLinkCreateWithCGDisplay(d,&link)==kCVReturnSuccess){
  CVDisplayLinkSetOutputCallback(link,displayFired,(__bridge void*)self);
  displayLink=link;displayID=d;
  if(wasRunning&&CVDisplayLinkStart(link)==kCVReturnSuccess)displayRunning=1;
  if(traceFp){
   CVTime t=CVDisplayLinkGetNominalOutputVideoRefreshPeriod(link);
   fprintf(traceFp,"LINK display=%u period_ms=%.3f running=%d\n",(unsigned)d,t.timeValue?1000.0*t.timeValue/t.timeScale:0,displayRunning);
  }
 }
}
-(void)applicationDidFinishLaunching:(NSNotification*)n {
 NSBundle *bundle=NSBundle.mainBundle;
 if(!bench&&!_testing&&[NSRunningApplication runningApplicationsWithBundleIdentifier:bundle.bundleIdentifier].count>1){[NSApp terminate:nil];return;}
 if(bench)benchActivity=[[NSProcessInfo processInfo] beginActivityWithOptions:NSActivityUserInitiated|NSActivityLatencyCritical reason:@"Bala hidden benchmark"];
 top=NSMaxY(NSScreen.screens.firstObject.frame);
 _data=[NSData dataWithContentsOfFile:[bundle pathForResource:@"atlas" ofType:@"bin"] options:NSDataReadingMappedIfSafe error:nil];
 NSScreen *screen=bench?NSScreen.mainScreen:atPoint(NSEvent.mouseLocation);
 if(!start_pet(_data.bytes,_data.length,convert(screen.visibleFrame),1)){fprintf(stderr,"Invalid animation data\n");exit(2);}
 if(bench){RectD rr=convert(screen.visibleFrame);benchPointer=NSMakePoint(rr.r-100,rr.b-50);useBenchPointer=1;}
 _panel=[[Panel alloc]initWithContentRect:NSMakeRect(0,0,208,208) styleMask:NSWindowStyleMaskBorderless|NSWindowStyleMaskNonactivatingPanel backing:NSBackingStoreBuffered defer:NO];
 _panel.opaque=NO;_panel.backgroundColor=NSColor.clearColor;_panel.hasShadow=NO;_panel.hidesOnDeactivate=NO;
 _panel.level=NSFloatingWindowLevel;_panel.title=@"吧啦";_panel.ignoresMouseEvents=YES;
 _panel.collectionBehavior=NSWindowCollectionBehaviorCanJoinAllSpaces|NSWindowCollectionBehaviorFullScreenAuxiliary|NSWindowCollectionBehaviorIgnoresCycle;
 _panel.animationBehavior=NSWindowAnimationBehaviorNone;
 if(bench)_panel.alphaValue=0;
 _view=[[PetView alloc]initWithFrame:NSMakeRect(0,0,208,208)];_view.host=self;_view.layer=[CALayer layer];_view.wantsLayer=YES;
 _view.layer.contentsGravity=kCAGravityResize;_view.layer.minificationFilter=kCAFilterTrilinear;
 _panel.contentView=_view;
 NSString *labels=[NSString stringWithContentsOfFile:[bundle pathForResource:@"menu" ofType:@"txt"] encoding:NSUTF8StringEncoding error:nil];
 NSArray *names=[labels componentsSeparatedByString:@"\n"];
 _actions=[self build:trayIDs names:names];_actions.delegate=self;
 windowQueue=dispatch_queue_create("bala.window-scan",DISPATCH_QUEUE_SERIAL);

 if(!bench){
  _item=[NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
  _item.button.image=[NSImage imageWithSystemSymbolName:@"pawprint.fill" accessibilityDescription:@"吧啦"];
  if(!_item.button.image)_item.button.title=@"吧啦";
  _item.button.toolTip=@"吧啦 · 点这里喂饭、玩耍或退出";_item.menu=_actions;
 }
 if(bench)benchStart=CACurrentMediaTime();
 prev=CACurrentMediaTime();checkAt=prev+.3;
 [self syncDisplay];
 [self paint];if(!bench)[_panel orderFrontRegardless];
 if(_testing){
  printf("window=%ld visible=%d transparent=%d nonactivating=%d items=%ld\n",(long)_panel.windowNumber,_panel.isVisible,!_panel.isOpaque,!_panel.canBecomeKeyWindow,(long)_actions.numberOfItems);
  if(!_panel.isVisible||!_view.layer.contents||_actions.numberOfItems!=9)exit(3);
  fflush(stdout);
 }
}
-(void)applyScan{
 if(!windowQueue)return;
 WindowSnapshot s;int ready=0;
 pthread_mutex_lock(&windowLock);
 if(windowReady){s=windowPending;windowReady=0;windowHave=1;windowCurrent=s;ready=1;}
 pthread_mutex_unlock(&windowLock);
 if(!ready)return;
 double a=CACurrentMediaTime();
 if(!bench||benchReal)surfaces(s.items,s.count);
 double b=CACurrentMediaTime();
 if(traceFp)fprintf(traceFp,"WIN seq=%ld t=%.6f scan_ms=%.3f age_ms=%.3f count=%d apply_ms=%.3f\n",traceSeq++,b,s.scanMs,(b-s.scanAt)*1000,s.count,(b-a)*1000);
}
-(void)refresh{
 top=NSMaxY(NSScreen.screens.firstObject.frame);
 NSScreen *s=bench?NSScreen.mainScreen:(holding?atPoint(NSEvent.mouseLocation):(_panel.screen?:NSScreen.mainScreen));
 RectD r=convert(s.visibleFrame);
 double t0=CACurrentMediaTime();
 [self applyScan];
 windowScanRequest(r);
 double t1=CACurrentMediaTime();
 // Benchmark runs never show the panel. Give the hidden run a stable ledge so
 // the on-ledge refresh cadence is reproducible; real window scans above stay measured.
 RectD e;
 if(bench&&!benchReal){Ledge fake={{r.l+200,r.t+260,r.r-200,r.t+700},777777};e=fake.box;surfaces(&fake,1);}
 else e=windowHave?windowCurrent.first:(RectD){0};
 environment(r,e,1);
 double t2=CACurrentMediaTime();
 if(traceFp)fprintf(traceFp,"ENV seq=%ld t=%.6f scan_ms=%.3f env_ms=%.3f ledge=%d\n",traceSeq++,t2,(t1-t0)*1000,(t2-t1)*1000,on_ledge());
 checkAt=CACurrentMediaTime()+(on_ledge()?.067:holding?.085:.76);
}
-(NSMenu*)build:(const int*)ids names:(NSArray*)names{
 NSMenu *menu=[NSMenu new];
 for(int k=0;k<menuCountQ(ids);k++){
  int ident=ids[k];
  if(!ident){[menu addItem:NSMenuItem.separatorItem];continue;}
  BOOL group=ident==EXTRAS||ident==SETTINGS;
  NSString *title=group?(ident==EXTRAS?@"更多动作":@"位置与大小"):names[ident-1];
  NSMenuItem *item=[menu addItemWithTitle:title action:group?NULL:@selector(apply:) keyEquivalent:@""];
  item.tag=ident;
  if(group)item.submenu=[self build:ident==EXTRAS?playIDs:settingsIDs names:names];
  else item.target=self;
 }
 return menu;
}
-(void)openQuick{
 if(barOpen||menuOpen||holding)return;
 top=NSMaxY(NSScreen.screens.firstObject.frame);
 NSScreen *s=_panel.screen?:atPoint(NSEvent.mouseLocation);
 Quick q;
 if(!placeQuick(&q,convert(s.visibleFrame),catBox(_latest),1)){
  [_actions popUpMenuPositioningItem:nil atLocation:NSEvent.mouseLocation inView:nil];return;
 }
 if(!_quick){
  _quick=[[QuickPanel alloc] initWithContentRect:NSMakeRect(0,0,QW,QH) styleMask:NSWindowStyleMaskBorderless|NSWindowStyleMaskNonactivatingPanel backing:NSBackingStoreBuffered defer:NO];
  _quick.owner=self;_quick.opaque=NO;_quick.backgroundColor=NSColor.clearColor;
  _quick.level=NSFloatingWindowLevel+1;_quick.hasShadow=NO;_quick.hidesOnDeactivate=NO;
  _quick.animationBehavior=NSWindowAnimationBehaviorNone;
  _quick.collectionBehavior=NSWindowCollectionBehaviorCanJoinAllSpaces|NSWindowCollectionBehaviorFullScreenAuxiliary;
  _buttons=[[QuickView alloc] initWithFrame:NSMakeRect(0,0,QW,QH)];_buttons.host=self;
  _quick.contentView=_buttons;_quick.acceptsMouseMovedEvents=YES;
 }
 barOpen=YES;[_timer invalidate];_buttons->bar=q;_buttons.needsDisplay=YES;
 [_quick setFrame:NSMakeRect(q.x,top-q.y-q.h,q.w,q.h) display:YES];[_quick makeKeyAndOrderFront:nil];[_quick makeFirstResponder:_buttons];
 if(!_quick.isKeyWindow){
  [self finishQuick:0];
  [_actions popUpMenuPositioningItem:nil atLocation:NSEvent.mouseLocation inView:nil];
 }
}
-(void)finishQuick:(int)action{
 if(!barOpen)return;
 if(action==MORE){
  Quick *q=&_buttons->bar;toggleQ(q);
  [_quick setFrame:NSMakeRect(q->x,top-q->y-q->h,q->w,q->h) display:YES];
  _buttons.needsDisplay=YES;return;
 }
 barOpen=NO;[_quick orderOut:nil];prev=CACurrentMediaTime();
 if(action)[self performID:action];
 if(!menuOpen)[self paint];
}
 -(void)applicationDidChangeScreenParameters:(NSNotification*)note{[self finishQuick:0];[self syncDisplay];checkAt=0;}
-(void)syncMenu:(NSMenu*)menu{
 for(NSMenuItem *i in menu.itemArray){
  if(i.submenu)[self syncMenu:i.submenu];
  else if(!i.isSeparatorItem)i.state=checked((int)i.tag)?NSControlStateValueOn:NSControlStateValueOff;
 }
}
-(void)menuWillOpen:(NSMenu*)menu{
 menuOpen=YES;[self finishQuick:0];[_timer invalidate];[self syncMenu:menu];
}
-(void)menuDidClose:(NSMenu*)menu{menuOpen=NO;prev=CACurrentMediaTime();[self paint];}
-(void)performID:(int)action{
 if(action==EXIT_APP){[NSApp terminate:nil];return;}
 if(action>=PET&&action<=CHASE){[self refresh];command(action);}
}
-(void)apply:(NSMenuItem*)item{[self performID:(int)item.tag];[self paint];}
-(void)paint{
 [_timer invalidate];if(menuOpen||barOpen)return;
 [self applyScan];
 double now=CACurrentMediaTime();
 double gap=now-prev;
 if(now>=checkAt)[self refresh];
 NSPoint m=pointer();Frame f=tick(now-prev,m.x,m.y);prev=now;_latest=f;
 if(traceFp)fprintf(traceFp,"TICK seq=%ld t=%.6f gap_ms=%.3f sched_ms=%d delay_ms=%d dirty=%d size=%d steps=%d\n",traceSeq++,now,gap*1000,traceSched,f.delay,f.dirty,f.size,steps);
 traceSched=f.delay;
 if(!holding)_panel.ignoresMouseEvents=!hit((int)(m.x-f.x),(int)(m.y-f.y));
 NSRect target=NSMakeRect(f.x,top-f.y-f.size,f.size,f.size);
 if(!NSEqualRects(target,_panel.frame))[_panel setFrame:target display:NO];
 if(f.dirty){
  NSMutableData *d=[NSMutableData dataWithLength:RES*RES*4];
  unsigned *out=d.mutableBytes;
  const unsigned *in=(const unsigned*)full_resolution();
  if(mirrored()){
   for(int j=0;j<RES;j++)for(int i=0;i<RES;i++)out[j*RES+i]=in[j*RES+RES-1-i];
  }else memcpy(out,in,RES*RES*4);
  CGDataProviderRef provider=CGDataProviderCreateWithCFData((__bridge CFDataRef)d);
  CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  CGImageRef im=CGImageCreate(RES,RES,8,32,RES*4,cs,kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little,provider,NULL,true,kCGRenderingIntentDefault);
  [CATransaction begin];[CATransaction setDisableActions:YES];
  _view.layer.contents=(__bridge id)im;
  _view.layer.transform=CATransform3DIdentity;
  _view.layer.contentsRect=CGRectMake(0,0,1,1);
  _view.layer.sublayerTransform=CATransform3DIdentity;
  [CATransaction commit];
  CGImageRelease(im);CGColorSpaceRelease(cs);CGDataProviderRelease(provider);changes++;
 }
  if(bench){
   ++steps;
   double bt=CACurrentMediaTime()-benchStart;
   if(benchStage==0&&bt>=1.0){command(TOY);benchStage=1;}
   if(benchStage==1&&bt>=4.5){command(WALK);benchStage=2;}
   if(benchStage==2&&bt>=7.0){command(LARGE);command(PERCH);benchStage=3;}
   if(bt>=benchSeconds){
    struct rusage ru;getrusage(RUSAGE_SELF,&ru);
    double user=ru.ru_utime.tv_sec+ru.ru_utime.tv_usec/1e6;
    double sys=ru.ru_stime.tv_sec+ru.ru_stime.tv_usec/1e6;
    printf("bench elapsed=%.3f ticks=%d changes=%d size=%d visible=%d panel=%.0f/%.0f layer=%d ledge=%d cpu=%.3f/%.3f\n",bt,steps,changes,f.size,_panel.isVisible,_panel.frame.size.width,_panel.frame.size.height,_view.layer.contents!=nil,on_ledge(),user,sys);fflush(stdout);
    if(traceFp)fflush(traceFp);
    [NSApp terminate:nil];return;
   }
  }else if(_testing){
   ++steps;
   if(steps==3){[self refresh];command(TOY);}
   if(steps==20)command(WALK);
   if(steps==44){command(LARGE);command(PERCH);}
   if(steps==130){
    printf("live window target=%d\n",on_ledge());
    printf("ticks=%d changes=%d size=%d visible=%d panel=%.0f/%.0f layer=%d\n",steps,changes,f.size,_panel.isVisible,_panel.frame.size.width,_panel.frame.size.height,_view.layer.contents!=nil);fflush(stdout);
    if(changes<5||f.size!=360||!_view.layer.contents)exit(4);
    if(traceFp)fflush(traceFp);
    [NSApp terminate:nil];return;
   }
  }
 if(displayLink&&f.delay<=50){
  if(!displayRunning&&CVDisplayLinkStart(displayLink)==kCVReturnSuccess)displayRunning=1;
  if(displayRunning)return;
 }
 if(displayRunning){CVDisplayLinkStop(displayLink);displayRunning=0;}
 [_timer invalidate];
 _timer=[NSTimer timerWithTimeInterval:f.delay*.001 target:self selector:@selector(timerFired:) userInfo:nil repeats:NO];
 [NSRunLoop.mainRunLoop addTimer:_timer forMode:NSRunLoopCommonModes];
}
-(void)timerFired:(NSTimer*)t{[self paint];}
@end
int main(int argc,char** argv){
 @autoreleasepool{
  NSApplication *app=NSApplication.sharedApplication;
  [app setActivationPolicy:NSApplicationActivationPolicyAccessory];
  bench=argc==2&&!strcmp(argv[1],"--bench");
  benchReal=bench&&getenv("BALA_BENCH_REAL")!=NULL;
  const char *tp=getenv("BALA_TRACE");
  if(tp&&*tp)traceFp=fopen(tp,"a");
  if(traceFp)setvbuf(traceFp,NULL,_IOLBF,0);
  const char *bs=getenv("BALA_BENCH_SECONDS");
  if(bs&&atof(bs)>0)benchSeconds=atof(bs);
  __attribute__((objc_precise_lifetime)) Host *host=[Host new];host.testing=argc==2&&!strcmp(argv[1],"--smoke");
  app.delegate=host;[app run];(void)host;
  if(displayLink){CVDisplayLinkStop(displayLink);CVDisplayLinkRelease(displayLink);displayLink=NULL;displayRunning=0;}
  if(benchActivity)[[NSProcessInfo processInfo] endActivity:benchActivity];
  if(traceFp)fclose(traceFp);
 }
 return 0;
}
