"""Export all rendered plates and rebuild a 1.9.3 atlas from sparse RGBA edits."""
from pathlib import Path
import argparse, ctypes as ct, os, struct
import numpy as np
from PIL import Image

src=Path(__file__).resolve().parent
lib=ct.CDLL(os.environ.get('BALA_LZ4','/opt/homebrew/lib/liblz4.dylib'))
FULL=375
SHARED=18*16
RECT=np.s_[315:410,80:220]

def decode():
    data=(src/'atlas.bin').read_bytes()
    offsets=struct.unpack_from(f'<{FULL+SHARED+1}I',data)
    if offsets[0]!=4*len(offsets) or offsets[-1]!=len(data):
        raise ValueError('bad atlas header')
    for i,(l,r) in enumerate(zip(offsets,offsets[1:])):
        if not l<r<=len(data):raise ValueError(i)
        shape=(480,480,4) if i<FULL else (95,140,4)
        out=ct.create_string_buffer(int(np.prod(shape)))
        if lib.LZ4_decompress_safe(data[l:r],out,r-l,len(out))!=len(out):raise ValueError(i)
        yield np.frombuffer(out.raw,'u1').reshape(shape)

def render(blocks):
    yield from blocks[:FULL]
    for base in (68,258,111):
        for i,patch in enumerate(blocks[FULL:]):
            frame=blocks[base+i//16].copy()
            frame[RECT]=patch
            yield frame

def rgba(frame):
    return Image.frombytes('RGBa',(480,480),frame.tobytes(),'raw','BGRa').convert('RGBA')

def build(folder,blocks):
    files=list(folder.glob('*.png'))
    if not files:raise ValueError('no replacements')
    names={f'{i:03}.png':i for i in range(FULL)}
    for p in files:
        if p.name not in names:raise ValueError(f'{p}: edit base plates 000–374 or regenerate with extra.py')
        i=names[p.name]
        im=Image.open(p)
        if im.size!=(480,480) or im.mode!='RGBA':raise ValueError(p)
        if im.tobytes()==rgba(blocks[i]).tobytes():continue
        box=im.getchannel('A').point(lambda x:255 if x>48 else 0).getbbox()
        if not box or min(*box[:2],480-box[2],480-box[3])<3:raise ValueError(f'empty or clipped: {p}')
        blocks[i]=np.asarray(im.convert('RGBa'))[:,:,[2,1,0,3]].copy()
    chunks=[]
    for frame in blocks:
        d=frame.tobytes()
        out=ct.create_string_buffer(len(d)+8192)
        n=lib.LZ4_compress_HC(d,out,len(d),len(out),6)
        if n<=0:raise ValueError('compression failed')
        chunks.append(out.raw[:n])
    dest=src.parent/'private'/'remix'
    dest.mkdir(parents=True,exist_ok=False)
    offsets=np.cumsum([4*(len(chunks)+1)]+list(map(len,chunks))).astype('<u4')
    (dest/'atlas.bin').write_bytes(offsets.tobytes()+b''.join(chunks))
    with (dest/'verify.raw').open('wb') as raw:
        for frame in render(blocks):raw.write(frame.tobytes())
    print(dest/'atlas.bin')

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('mode',choices=['export','build'])
    ap.add_argument('folder',type=Path)
    args=ap.parse_args()
    blocks=list(decode())
    if args.mode=='export':
        args.folder.mkdir(parents=True,exist_ok=False)
        for i,frame in enumerate(render(blocks)):
            rgba(frame).save(args.folder/f'{i:03}.png')
    else:
        build(args.folder,blocks)
