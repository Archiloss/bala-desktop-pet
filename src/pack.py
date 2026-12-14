"""Extract photographic plates, register by foot line, encode independent lossless BGRA frames."""
import os,ctypes as ct,struct
from pathlib import Path
import numpy as np,cv2
from PIL import Image
cv2.setNumThreads(2)
RES=480
def fit(v,a,b):
 return np.clip((v.astype('float32')-a)/(b-a),0,1)
def extract(name,width,method='alpha',shifts=None,align='center'):
 sheet=cv2.imread('v2/'+name+'.png',-1)
 b,g,r,a=cv2.split(sheet)
 if method=='alpha':mask=fit(a,89,222)
 if method=='profile':mask=fit(a,219,247)
 if method=='meal':mask=fit(a,176,240)
 if method=='white':
  mask=fit(255-cv2.cvtColor(sheet,cv2.COLOR_BGRA2GRAY),10,32)
 if method=='stride':mask=fit(a,192,245)
 if method=='pale':mask=fit(a,223,243)
 if method=='white2':mask=fit(a,233,245)*fit(255-cv2.cvtColor(sheet,cv2.COLOR_BGRA2GRAY),5,19)
 n,labels,st,ctrs=cv2.connectedComponentsWithStats((mask>.45).astype('uint8'))
 cats=[i for i in range(1,n) if st[i,4]>20000]
 assert len(cats)==9,(name,len(cats),st[cats])
 cats.sort(key=lambda i:ctrs[i,1])
 cats=sum((sorted(cats[j:j+3],key=lambda i:ctrs[i,0]) for j in range(0,9,3)),[])
 extras={i:[] for i in cats}
 for i in range(1,n):
  if i in cats or st[i,4]<85:continue
  near=min(cats,key=lambda j:np.linalg.norm((ctrs[i]-ctrs[j])*[.75,1]))
  if name in ('play','meal','motion','ball'):
   print('extra',name,i,st[i],cats.index(near))
   extras[near].append(i)
 frames=[]
 for j,k in enumerate(cats):
  component=np.isin(labels,[k]+extras[k]).astype('uint8')
  m=cv2.dilate(component,np.ones((5,5),'uint8'))*mask
  # close small isolated pinholes inside the silhouette
  inv=(m<.5).astype('uint8')
  _,holes,metrics,_=cv2.connectedComponentsWithStats(inv)
  m[metrics[holes,4]<320]=1
  x,y,w,h=cv2.boundingRect((m>.5).astype('uint8'))
  # One physical scale per capture. Front-on turns retain head height despite foreshortening.
  if name=='bridge':width=[.833,.847,.836,.84,.854,.873,.843,.833,.819][j]
  if name=='jump':width=[.893,.912,.925,.93,.933,.93,.919,.909,.89][j]
  if name=='play':width=[.865,.876,.884,.891,.897,.897,.897,.897,.897][j]
  sy=420-(y+h)*width
  center=x+w/2
  if align=='left':center=x+204
  if align=='right':center=x+w-238
  if name=='stride':
   # Reference the raised tail root, not the extent of the swinging paws
   center=x+231
  if name in ("play","ball"):center=x+221
  if name=='motion' and j<3:center=x+248
  if name=='bridge' and j in (4,5):center=x+[198,180][j-4]
  sx=RES/2-center*width
  if name=='profile':
   # Locked camera. Same scale & registration across all nine cells.
   sx=24-512*(j%3)*width
   sy=420-(318+(0,341.5,683)[j//3])*width
  if shifts:sx+=shifts[j]
  if sx+x*width<4 or sx+(x+w)*width>RES-4:sx=max(4-x*width,min(sx,RES-4-(x+w)*width))
  if method=='white':
   m=cv2.erode(m,np.ones((3,3),'uint8'))
   m=cv2.GaussianBlur(m,(3,3),.58)
  out=np.dstack([sheet[:,:,:3]*m[:,:,None],255*m]).round().astype('uint8')
  out=cv2.warpAffine(out,np.array([[width,0,sx],[0,width,sy]]),(RES,RES),flags=cv2.INTER_LINEAR)
  x,y,w,h=cv2.boundingRect((out[:,:,3]>50).astype('uint8'))
  print(name,j+1,x,y,w,h)
  assert min(x,y,RES-x-w,RES-y-h)>1
  frames.append(out)
 return frames
def image(arr):
 return Image.frombytes('RGBa',(RES,RES),arr.tobytes(),'raw','BGRa').convert('RGBA')
def sheet(groups):
 for name,frames in groups.items():
  page=Image.new('RGB',(3*305,3*270),'#192326')
  for i,buf in enumerate(frames):
   im=image(buf).resize((304,304),Image.Resampling.LANCZOS)
   cell=Image.new('RGB',(305,270),('#232932','#eeeae5')[i%2])
   cell.paste(im,(0,-15),im)
   page.paste(cell,((i%3)*305,(i//3)*270))
  page.save('../proof-'+name+'.jpg',quality=94)
def encode(frames):
 lib=ct.CDLL(os.environ.get('BALA_LZ4','/opt/homebrew/lib/liblz4.dylib'))
 blocks=[]
 for buf in frames:
  data=buf.tobytes()
  target=ct.create_string_buffer(len(data)+8192)
  n=lib.LZ4_compress_HC(data,target,len(data),len(target),6)
  assert n>0
  blocks.append(target.raw[:n])
 table=np.cumsum([4*(len(blocks)+1)]+list(map(len,blocks))).astype('<u4')
 Path('atlas.bin').write_bytes(table.tobytes()+b''.join(blocks))
 Path('../verify.raw').write_bytes(b''.join(im.tobytes() for im in frames))
def icons(arr):
 im=image(arr);im=im.crop((282,174,442,334))
 im.save('icon.ico',sizes=[(x,x) for x in (16,24,32,48,64,128,256)])
 im.save('icon.icns')
