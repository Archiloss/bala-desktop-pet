from pack import *
# Durations in ticks, not replicated images. Each gesture shares the original lossless plates.
actions={}
def action(name,fps,group,pairs):
 seq=[]
 for entry in pairs:
  if isinstance(entry,int):entry=(entry,1)
  k,n=entry
  key=(group,k) if isinstance(k,int) else k
  seq+=[key]*n
 actions[name]=(fps,seq)
action('REST',16,'blink',[(1,22),2,3,2,(1,26),2,3,2,(1,17)])
order=[1,6,7,2,4,8,5,9]
action('STRIDE',10,'stride',order)
action('DASH',15,'stride',order)
action('LOVE',18,'blink',[(1,3),(2,2),(3,12),(2,2),(1,3),(2,2),(3,6),(2,2),(1,3)])
action('SNACK',12,'meal',[(1,6),(2,3),(3,3),(4,3),(5,2),6,(8,2),6,(5,2),4,(6,2),5,(4,2),3,(7,3),(9,2),7,(3,2),(4,2),6,8,5,6,4,3,(7,3),(9,2),7,2,(1,3)])
action('DOWN',14,'sleep',[1,2,3,4,(5,4),(6,3),(7,2),(8,2),9])
action('DOZE',4,'sleep',[(9,41),(8,19),(9,17)])
action('REACH',12,'motion',[(1,3),(2,2),(3,11),(2,2),(1,4)])
action('PLAY',14,'play',[(1,5),(2,2),3,4,(5,2),6,5,4,3,(2,3),3,4,(5,2),6,7,(8,4),(9,5),8,7,6,5,4,3,(2,2),(1,3)])
action('YARN',12,'ball',[(1,4),(2,2),3,4,5,(6,2),7,(8,3),(9,5),(8,3),7,6,5,4,3,2,1])
action('FLY',14,'jump',[1,2,3,4,5,6,7,8,9])
action('HELD',16,'blink',[(1,43),2,3,2,(1,22)])
action('LOOK',16,'blink',[(1,52),2,3,2,(1,30)])
def csv(items):return ','.join(map(str,items))
def build(groups):
 registry=[]; timelines=[]
 for fps,seq in actions.values():
  for key in seq:
   if key not in registry:registry.append(key)
   timelines.append(registry.index(key))
 for i in range(1,10):registry.append(('bridge',i))
 # Preserve the C plate IDs for all existing gesture routes.
 for name in ('gaze','soft'):
  registry.extend((name,i) for i in range(1,10))
 loop='pass8 swing2 swing4 swing5 swing7 swing9 cross1 cross2 cross3 cross6 cross8 mid1 mid2 pass4 pass6 pass7'.split()
 steps=[]
 for item in loop:
  key=(item[:-1],int(item[-1]))
  if key not in registry:registry.append(key)
  steps.append(registry.index(key))
 registry.extend(("profile",i) for i in range(1,10))
 # Replace just the two locomotion clocks, after allocating the original IDs.
 for name in ('STRIDE','DASH'):
  actions[name]=(13 if name=='STRIDE' else 32,[registry[k] for k in steps])
 timelines=[registry.index(k) for fps,seq in actions.values() for k in seq]
 frames=[groups[g][i-1] for g,i in registry]
 encode(frames)
 icons(groups['blink'][0])
 Path('anim.h').write_text(f'''#pragma once
enum Motion {{ {csv(actions)},COUNT }};
static const int counts[COUNT]={{{csv(len(s) for _,s in actions.values())}}};
static const int rates[COUNT]={{{csv(f for f,_ in actions.values())}}};
static const unsigned char timeline[]={{{csv(timelines)}}};
#define RES {RES}
#define PLATES {len(registry)}
{chr(10).join('#define F_'+k.upper()+str(i)+' '+str(idx) for idx,(k,i) in enumerate(registry))}
''')
 import json
 Path('../plates.json').write_text(json.dumps(registry))
 print('plates',len(frames),'ticks',len(timelines))
if __name__=='__main__':
 groups=dict(sleep=extract('sleep',.700),stride=extract('stride',.827,'stride'),motion=extract('motion',.819),meal=extract('meal',.801,'meal'),play=extract('play',.877),ball=extract('ball',.785),jump=extract('jump',.92),bridge=extract('bridge',.84))
 # Photographic eyelid textures. C remains the geometry and underlying coat for every expression.
 cat=groups['sleep'][0]
 lids=cv2.imread('v2/blink.png',-1)
 groups['blink']=[cat]
 for frame in [1,2]:
  blink=cat.copy()
  for sign in [-1,1]:
   xc=round(240+(434.6+24.4*sign-261)*.700);yc=round(420+(98-sign*.65-348)*.700)
   xx=(903.5 if frame==1 else 1415.7)+24.65*sign
   yy=(93 if frame==1 else 92.8)-sign
   x,y=np.meshgrid(np.arange(-15,16),np.arange(-13,14))
   tex=cv2.remap(lids[:,:,:3],np.float32(xx+x/.700),np.float32(yy+y/.700),cv2.INTER_LINEAR)
   weight=np.clip((1-(x/14)**2-(y/12)**2)*2.7,0,1)[:,:,None]
   region=blink[yc-13:yc+14,xc-15:xc+16,:3]
   region[:]=np.rint(region*(1-weight)+tex*weight)
  groups['blink'].append(blink)
 # A single lens calibration per sheet, rigid registration by paws and muzzle.
 groups.update(gaze=extract('gaze',.680,shifts=[0,0,0,0,0,-1,-1,0,3]),
  soft=extract('soft',.686,shifts=[-1,0,0,0,0,0,0,0,0]),
  cross=extract('cross',.860,'white',shifts=[0,0,1,0,0,-10,0,-1,0]),
  mid=extract('mid',.875,shifts=[9,0,0,0,0,0,0,0,11]),
  swing=extract('swing',.932,shifts=[0,6,0,3,2,0,-2,0,-2]),
  **{'pass':extract('pass',.922,shifts=[0,0,0,4,0,10,7,-1,0])})
 groups['profile']=extract('profile',.815,'profile')
 build(groups)
