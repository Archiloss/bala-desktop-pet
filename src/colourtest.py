from pathlib import Path
import numpy as np,re
load=lambda n:np.fromfile('../'+n+'.raw','u1').reshape(-1,480,480,4)
old=load('uncalibrated');new=load('verify')[:111]
fixed=[i for i in range(86) if i not in (5,61)]+list(range(102,111))
assert np.array_equal(old[fixed,:,:,3],new[fixed,:,:,3])
assert (new[86:102,:,:,3]<=old[86:102,:,:,3]).all()
score=[]
import json
for k,boxes in json.loads(Path('../eyes.json').read_text()).items():
 k=int(k)
 for x,y,w,h in boxes:
  if w<8 or h<7:continue
  yy,xx=np.ogrid[:480,:480]
  inside=((2*(xx-x)+1)/(w+1))**2+((2*(yy-y)+1)/(h+1))**2<.74
  rgb=new[k][inside][:,:3].astype(float)[:,::-1]
  before=old[k][inside][:,:3].astype(float)[:,::-1]
  m=(before[:,1]>=45)&(before[:,1]<120)
  if m.sum()<4:continue
  score.append([k,*(before[m].mean(0)),*(rgb[m].mean(0))])
z=np.array(score);print('alpha unchanged outside gait',len(fixed),'usable regions',len(z),'mean before,after',z[:,1:].mean(0))
print('check R>G after',z[z[:,4]>z[:,5],0])
for l,h in ((68,85),(86,101),(102,110)):
 v=z[(z[:,0]>=l)&(z[:,0]<=h)]
 print(l,h,len(v),v[:,1:].mean(0))
