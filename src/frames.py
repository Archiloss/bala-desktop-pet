"""Export plates or build a separate atlas from sparse, straight-alpha RGBA replacements."""
from pathlib import Path
import argparse, ctypes as ct, os, struct, re
import numpy as np
from PIL import Image
from pack import encode, RES
src=Path(__file__).resolve().parent
n=int(re.search(r'#define PLATES (\d+)',(src/'anim.h').read_text())[1])
def decode():
    data=(src/'atlas.bin').read_bytes()
    lib=ct.CDLL(os.environ.get('BALA_LZ4','/opt/homebrew/lib/liblz4.dylib'))
    offsets=struct.unpack_from(f'<{n+1}I',data)
    if offsets[0]!=4*(n+1) or offsets[-1]!=len(data):raise ValueError('bad atlas header')
    for i,(l,r) in enumerate(zip(offsets,offsets[1:])):
        if not l<r<=len(data):raise ValueError(i)
        out=ct.create_string_buffer(RES*RES*4)
        if lib.LZ4_decompress_safe(data[l:r],out,r-l,len(out))!=len(out):raise ValueError(i)
        yield np.frombuffer(out.raw,'u1').reshape(RES,RES,4)
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('mode',choices=['export','build'])
    ap.add_argument('folder',type=Path)
    a=ap.parse_args()
    folder=a.folder.resolve()
    if a.mode=='export':
        folder.mkdir(parents=True,exist_ok=False)
        for i,f in enumerate(decode()):
            Image.frombytes('RGBa',(RES,RES),f.tobytes(),'raw','BGRa').convert('RGBA').save(folder/f'{i:03}.png')
        return
    names={f'{i:03}.png':i for i in range(n)}
    files=list(folder.glob('*.png'))
    if not files: raise ValueError('no replacements')
    plates=list(decode())
    for p in files:
        idx=names[p.name]
        im=Image.open(p)
        if im.size!=(RES,RES) or im.mode!='RGBA':raise ValueError(p)
        original=Image.frombytes("RGBa",(RES,RES),plates[idx].tobytes(),"raw","BGRa").convert("RGBA")
        if im.tobytes()==original.tobytes():continue
        q=np.asarray(im.convert('RGBa'))[:,:,[2,1,0,3]].copy()
        box=im.getchannel('A').point(lambda x:255 if x>48 else 0).getbbox()
        if not box or min(*box[:2],RES-box[2],RES-box[3])<3:raise ValueError(f'empty or clipped: {p}')
        plates[idx]=q
    dest=src.parent/'private'/'remix'
    dest.mkdir(parents=True,exist_ok=False)
    os.chdir(dest)
    encode(plates)
    print(dest/'atlas.bin',len(files),'replacement(s)')
if __name__=='__main__':main()
