from pack import *
import re
old=np.memmap('../base.raw','u1','r').reshape(351,480,480,4)
sheet=cv2.imread('v2/depth.png')
tails=[]
def tail(i):
 p=sheet[256*(i//4):256*(i//4+1),384*(i%4):384*(i%4+1)]
 d=255.-p.min(2)
 density=cv2.dilate(d,np.ones((5,5),'u1'))
 alpha=np.clip((d-10)/np.maximum(density-12,75),0,1)
 alpha[cv2.erode(d,np.ones((3,3),'u1'))>42]=1
 z=np.uint8(np.dstack([np.clip(p-255*(1-alpha[:,:,None]),0,255*alpha[:,:,None]),255*alpha]))
 # Register each photograph by its shaft, not by its moving tip.
 scale=[.49,.52,.53,.55,.56,.56,.56,.57,.58,.58,.58,.58,.58,.58,.58,.58][i]
 z=cv2.resize(z,None,fx=scale,fy=scale,interpolation=cv2.INTER_AREA)
 q=np.zeros_like(old[0])
 x=[86,82,78,76,74,73,72,72,72,72,72,73,74,76,79,83][i]
 ys=np.where(z[:,155-x,3]>127)[0]
 top=round(385-(int(ys[0])+int(ys[-1]))/2)
 q[top:top+len(z),x:x+z.shape[1]]=z
 q[410:]=0
 # The proximal curve is the intact rear contour of the three-quarter
 # turn. One fixed registration behind every seated haunch, no rotation.
 # Match the proximal exposure to the distal fur with one uniform
 # photographic scale. The entire registered base stays fixed.
 root=np.zeros_like(q)
 base=cv2.resize(old[65,300:410,80:180],(81,89),interpolation=cv2.INTER_AREA)
 root[314:403,127:208]=base
 q[:,:,:3]=q[:,:,:3]*[.97,.948,.927]
 # A single premultiplied dissolve inside the overlap, no stacked edges.
 t=np.clip((np.arange(480)-139)/24,0,1)[None,:,None]
 t=t*t*(3-2*t)

 q=np.rint(q*(1-t)+root*t).astype('u1')
 return q
def combine(q,t):
 return np.uint8(q+np.uint16(t)*(255-q[:,:,3:])//255)
s=cv2.imread('v2/scratch.png',-1)
n,l,stats,_=cv2.connectedComponentsWithStats(np.uint8(s[:,:,3]>135))
groups=sorted((y//305,x,h,w,y,i) for i,(x,y,w,h,size) in enumerate(stats) if i and size>8000)
poses=[]
for j,(_,x,h,w,y,i) in enumerate(groups):
 body=cv2.dilate(np.uint8(l==i),np.ones((5,5),'u1'))
 mask=fit(s[:,:,3],105,220)*body
 rgba=np.dstack([s[:,:,:3]*mask[:,:,None],255*mask]).round().astype('u1')
 scale=1.08
 tx=406-(x+w)*scale
 ty=420-(y+h)*scale
 z=cv2.warpAffine(rgba,np.array([[scale,0,tx],[0,scale,ty]]),(480,480))
 toe=np.where((z[410:,:,3]>128).any(0))[0][-1]
 z=np.roll(z,384-toe,axis=1)
 poses.append(z)
assert len(poses)==16
tails=[tail(i) for i in range(16)]
def proof():
 def save(name,items):
  z=np.vstack([np.hstack(items[i:i+4]) for i in range(0,len(items),4)])
  cv2.imwrite('../'+name+'.png',z[:,:,:3]+np.uint8((255-z[:,:,3:])*.13))
 save('poses',[cv2.resize(z[125:445,50:430],(304,256),interpolation=cv2.INTER_AREA) for z in poses])
 save('tails',[combine(old[72],z)[295:425,60:265] for z in tails])
def metrics(items):
 last=None
 for i,z in enumerate(items):
  q=z[300:420,:176];m=q[:,:,3]>128
  y,x=np.where(m & (q[:,:,1].astype(float)<q[:,:,3]*.47))
  tip=np.array([x.mean(),y.mean()])
  if last is not None:print(i,tip.round(1),'step',round(np.linalg.norm(tip-last),1),'diff',round((m^prev).sum()/(m|prev).sum(),3))
  last=tip;prev=m
proof()
N=len(tails)
assert N==16
# 8 independent exposures of a sleeping ribcage. Register all by the resting plane.
sleep=cv2.imread('v2/breath.png',-1)
breaths=[]
for j in range(8):
 z=sleep[j//2*362:][:362,j%2*543:][:,:543]
 a=fit(z[:,:,3],120,229)
 cols=np.dstack([z[:,:,:3]*a[:,:,None],255*a]).round().astype('u1')
 e=cv2.resize(cols[:,12+j%2:535+j%2],(314,217),interpolation=cv2.INTER_AREA)
 q=np.zeros_like(old[0]);q[217:434,84:398]=e
 breaths.append(q)
def inspect():
 canvas=np.vstack([np.hstack([q[240:430,60:420] for q in breaths[j:j+2]]) for j in range(0,8,2)])
 cv2.imwrite('../breath.png',canvas[:,:,:3]+np.uint8((255-canvas[:,:,3:])*.15))
inspect()

total=375+N*54
header=Path('anim.h')
s=header.read_text().split('// Additional exposures')[0]
header.write_text(re.sub(r'#define PLATES \d+',f'#define PLATES {total}',s)+'''// Additional exposures
#define SCRATCH0 351
#define BREATH0 367
#define SWISH0 375
#define SWISH_N 16
#define BLOCKS (SWISH0+18*SWISH_N)
''')
lib=ct.CDLL(os.environ.get('BALA_LZ4','/opt/homebrew/lib/liblz4.dylib'))
data=[]
def block(f):
 d=f.tobytes();out=ct.create_string_buffer(len(d)+8192)
 n=lib.LZ4_compress_HC(d,out,len(d),len(out),6)
 assert n>0
 data.append(out.raw[:n])
with open('../verify.raw','wb') as raw:
 for q in list(old)+poses+breaths:
  raw.write(q.tobytes());block(q)
 for lid,base in enumerate([68,258,111]):
  for j in range(18):
   for i,t in enumerate(tails):
    q=combine(old[base+j],t)
    assert np.array_equal(q[315:410,80:220],combine(old[68+j],t)[315:410,80:220])
    assert np.all((t[:,217,3]==0)|(old[base+j,:,217,3]==255))
    if not lid:block(q[315:410,80:220])
    raw.write(q.tobytes())
table=np.cumsum([4*(len(data)+1)]+list(map(len,data))).astype('<u4')
Path('atlas.bin').write_bytes(table.tobytes()+b''.join(data))
print(total,len(data),Path('atlas.bin').stat().st_size)
