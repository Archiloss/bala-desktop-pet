# Prepare independent full plates offline. No warp or procedural pose transforms.
from pack import *
import re
a=np.fromfile('../verify.raw','u1').reshape(-1,480,480,4)
def read(name):return cv2.imread('v2/'+name+'.png')
b=read('coat'); lids=read('lids'); t=read('moods')
def matte(im):
 m=np.clip((248.-im.min(2))/26,0,1)
 n,l,s,_=cv2.connectedComponentsWithStats(np.uint8(m>.48))
 m*=cv2.dilate(np.uint8(l==1+s[1:,4].argmax()),np.ones((3,3),'uint8'))
 return np.uint8(np.dstack([np.minimum(np.maximum(0,im-255*(1-m[:,:,None])),255*m[:,:,None]),255*m]))
def put(im,r,x,y):
 p=cv2.resize(im,None,fx=r,fy=r,interpolation=cv2.INTER_CUBIC)
 p[:,:,:3]=np.minimum(p[:,:,:3],p[:,:,3:])
 out=np.zeros_like(a[0]);h,w=p.shape[:2]
 out[y:y+h,x:x+w]=p
 return out
eyes={int(i):np.array(list(map(int,re.findall(r'\d+',v)))).reshape(-1,4) for i,v in re.findall(r'\[(\d+)\]=\{(.*)\}',Path('colour.h').read_text())}
for j in range(16):
 y,x=round(j//4*313.5),round(j%4*313.5)
 p=matte(b[y:y+313,x:x+313])
 r=1.34
 floor=np.where(p[:,:,3]>127)[0].max()+1
 q=put(p,r,33,420-round(floor*r))
 # Consistent neutral cream balance across new gait plates.
 q[:,:,:3]=np.minimum(q[:,:,3:],q[:,:,:3]*[.978,.96,.94])
 a[86+j]=q
 # find pupil within opaque fur
 sub=q[241:254,385:406]
 y,x=np.unravel_index(np.where(sub[:,:,3]>250,cv2.GaussianBlur(sub[:,:,1],(5,5),0),255).argmin(),(13,21))
 x+=385;y+=241
 y=max(244,y)
 eyes[86+j]=np.array([[x,y,13,12],[x+21,y-1,6,9]])
 print(j,x,y)
# Keep the whole standing plate and its eyelid registration in one coordinate system.
for k in range(102,111):
 eyes[k][:,:2]=np.rint((eyes[k][:,:2]-[29,420])*(.834/.815)+[24,420]).astype(int)
# Separate full exposure, one forepaw lifting, matched to the same floor.
for k,name in [(61,'lift'),(5,'drop')]:
 p=matte(read(name)[400:1150,60:1160])
 a[k]=np.zeros_like(a[0])
 z=cv2.resize(p,None,fx=.382,fy=.382,interpolation=cv2.INTER_AREA)
 top=156 if k==61 else 154
 a[k,top:top+len(z),23:23+z.shape[1]]=z
 a[k,:,:,:3]=np.minimum(a[k,:,:,3:],a[k,:,:,:3]*[.987,.965,.937])
 eyes[k]=np.array([[397,top+78,14,14],[417,top+76,6,11]])
a[60]=a[107];eyes[60]=eyes[107]
a.tofile('../uncalibrated.raw')
for k,boxes in eyes.items():
 for x,y,w,h in boxes:
  p=a[k,y-h:y+h,x-w:x+w]
  yy,xx=np.ogrid[-h:h,-w:w]
  mask=((xx+.5)*2/(w+1))**2+((yy+.5)*2/(h+1))**2
  l=p[:,:,1]*1.
  # Retain the native lash line, pupil, catchlight and warm fur.
  # A foreshortened gaze exposes only a thin band of iris.
  b,g,r=p[:,:,:3].astype(float).transpose(2,0,1)
  edge=np.clip((.80-mask)*5,0,1)
  if h<=10:edge*=np.clip((.61-mask)*6,0,1)
  pigment=np.clip((g-29)/16,0,1)*np.clip((113-g)/35,0,1)*np.clip((32-(r-g))/18,0,1)
  if 68<=k<=85 and k not in (74,75,76):
   # The head-on source has an amber inner iris. Accept warm pigment
   # within the inner boundary, keeping the outer lash line intact.
   inner=((xx+.5)*2/(w+1))**2+((yy-.15)*2/(h+1))**2
   edge=np.clip((.93-inner)*6,0,1)
   pigment=np.clip((g-24)/12,0,1)*np.clip((149-g)/37,0,1)
  weight=edge*pigment*(p[:,:,3]==255)
  lum=.30*r+.59*g+.11*b
  target=lum[:,:,None]*[.91,1.071,.894]
  p[:,:,:3]=np.rint(p[:,:,:3]+(target-p[:,:,:3])*weight[:,:,None])
Path('../eyes.json').write_text(__import__('json').dumps({k:v.tolist() for k,v in eyes.items()}))
# Centres of photographed closed lids on the generated contact sheet.
pairs=[(87,118,140,119),(321,119,371,119),(553,119,605,117),(784,117,819,122),(1003,120,1058,119),
 (97,349,134,345),(324,344,365,350),(550,346,599,347),(779,347,824,347),(1007,347,1059,349),
 (87,577,141,576),(319,578,372,577),(544,578,599,578),(773,576,829,577),(1006,577,1059,576),
 (88,805,144,804),(320,804,373,802),(545,805,600,803),(779,812,820,800),(1007,810,1059,806),
 (103,1041,136,1039),(321,1037,367,1033),(546,1034,600,1033),(786,1037,818,1032),(1009,1031,1054,1034),
 (90,1263,139,1261),(325,1262,362,1258),(559,1268,595,1259),(789,1268,817,1260),(1010,1268,1052,1261)]
ids=[*range(68,86),*range(102,111),31,60,30,29,41,32,11,49,40,50,58,24]
half=read('drowsy')
halfPairs=[(88,120,137,124),(320,122,372,123),(552,122,601,119),(784,121,819,125),(1005,126,1059,124),
(97,352,133,347),(323,344,366,350),(549,348,599,347),(780,350,823,347),(1004,349,1056,353),
(91,580,141,580),(320,582,370,580),(548,581,598,581),(778,581,828,580),(1005,582,1055,580),
(92,808,142,808),(320,808,370,807),(547,810,596,808),(782,812,821,802),(1005,812,1055,809),
(102,1042,129,1030),(321,1038,365,1035),(547,1038,598,1036),(786,1038,817,1030),(1008,1031,1052,1034),
(90,1264,139,1262),(326,1264,362,1256),(558,1271,594,1258),(790,1270,814,1259),(1011,1272,1053,1262)]
def shut(k,partial=False):
 pairsHere=halfPairs if partial else pairs
 sheet=half if partial else lids
 q=a[k].copy()
 j=ids.index(k) if k in ids[:30] else {29:27,41:14,32:2,11:22,49:17,40:16,50:23,58:23,24:4}[k]
 if k==60:j=23
 for (x,y,w,h),(u,v) in zip(sorted(eyes[k].tolist()),np.array(pairsHere[j]).reshape(2,2)):
  # one isotropic photographic scale, with no bending of either texture or cat
  r=max(.57,min(.73,w/24))
  # Match the apparent eye span to the corresponding open exposure.
  # Front-facing and foreshortened eyes use different optical scales.
  # Each tuple is ordered by image x, regardless of mirrored playback.
  scale={
   68:(.49,.51),70:(.51,.49),72:(.50,.50),75:(.49,.49),
   77:(.47,.50),78:(.49,.49),79:(.50,.46),
   80:(.47,.50),81:(.49,.49),82:(.50,.46),
   83:(.46,.49),84:(.46,.46),85:(.47,.43),
   102:(.45,.50),105:(.47,.50),106:(.49,.49),
   108:(.48,.50),109:(.47,.47),31:(.49,.44),30:(.51,.46),
   29:(.51,.46),41:(.56,.54),32:(.54,.48),11:(.53,.53),
   49:(.54,.53),40:(.50,.50),50:(.49,.44),58:(.49,.44),24:(.55,.55)}
  if k in scale:
   r=scale[k][int(x>min(eyes[k][:,0]))]
   if partial:r=min(max(.57,min(.73,w/24)),r+.045)
  z=cv2.resize(sheet[v-26:v+27,u-26:u+27],None,fx=r,fy=r,interpolation=cv2.INTER_AREA)
  rx,ry=min(15,w//2+7),min(14,h//2+7)
  m=len(z)//2;rx=min(rx,m);ry=min(ry,m)
  patch=z[m-ry:m+ry,m-rx:m+rx].astype(float)*[1.02,.99,.96]
  p=q[y-ry:y+ry,x-rx:x+rx]
  yy,xx=np.ogrid[-ry:ry,-rx:rx]
  weight=np.clip((1-((xx+.5)/rx)**2-((yy+.5)/ry)**2)*4,0,1)[:,:,None]*(p[:,:,3:]==255)
  p[:,:,:3]=np.clip(p[:,:,:3]*(1-weight)+patch*weight,0,255)
 return q
frames=list(a)+[shut(k) for k in ids]
# Three complete photographed tail exposures, behind the stationary haunches.
tails=[]
def tailMatte(p):
 # The source has white paper behind the fur. Remove the light fringe
 # before premultiplying, including the grey ground shadow.
 d=255.-p.min(2).astype(float)
 density=cv2.dilate(d,np.ones((5,5),"uint8"))
 density=np.where(cv2.erode(d,np.ones((5,5),"uint8"))>44,88,density)
 edge=np.clip((d-10)/np.maximum(70,density-18),0,1)
 edge[cv2.erode(d,np.ones((3,3),"uint8"))>40]=1
 edge[307:]*=np.clip((d[307:]-43)/38,0,1)
 m=(matte(p)[:,:,3]>0)*edge
 return np.uint8(np.dstack([np.clip(p-255*(1-m[:,:,None]),0,255*m[:,:,None]),255*m]))
for i in range(3):
 p=t[:330,i*362:(i+1)*362].copy()
 p[:245]=255;p[:,137:]=255;p[314:]=255;p[300:][p[300:].min(2)>215]=255
 for y in range(226,315):p[y,round(122+(y-226)*.20):]=255
 # Keep the cut edge under the hindquarters, including the most bowed pose.

 tails.append(put(tailMatte(p[:,:155]),1.29,34,4))
for k in range(68,86):
 for q in [a[k],frames[111+k-68]]:
  for tail in tails:
   # Require opaque overlap at the root, not just a single touching pixel.
   root=np.minimum(q[382:401,198:207,3],tail[382:401,198:207,3])
   assert root.min()>240,(k,root.min())
   frames.append(np.uint8(q+np.uint16(tail)*(255-q[:,:,3:])//255))
halfStart=len(frames)
frames.extend(shut(k,True) for k in ids)
for k in range(68,86):
 q=frames[halfStart+k-68]
 for tail in tails:frames.append(np.uint8(q+np.uint16(tail)*(255-q[:,:,3:])//255))
encode(frames)
path=Path('anim.h')
path.write_text(path.read_text().replace('#define PLATES 111','#define PLATES '+str(len(frames)))+'\n#define TAIL_START '+str(111+len(ids))+'\nstatic const unsigned char eyelids[111]={'+','.join(str(111+ids.index(k) if k in ids else k) for k in range(111))+'};\n')

with path.open('a') as f:
 f.write(f'#define HALF_START {halfStart}\n#define HALF_TAIL {halfStart+len(ids)}\n')
