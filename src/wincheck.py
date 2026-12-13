"""Check the generated x64 app, embedded animation, icon set and manifest offline."""
import json
from pathlib import Path
from struct import unpack_from
from xml.etree import ElementTree

src = Path(__file__).resolve().parent
exe = (src.parent/'Bala.exe').read_bytes()
def word(p): return unpack_from('<H', exe, p)[0]
def dword(p): return unpack_from('<I', exe, p)[0]
pe = dword(60)
assert exe[:2] == b'MZ' and exe[pe:pe+4] == b'PE\0\0' and word(pe+4) == 0x8664
opt = pe+24
assert word(opt)==0x20b and word(opt+68)==2 and dword(opt+16)>0
assert word(opt+70)&0x160 == 0x160
sections = [opt+word(pe+20)+40*i for i in range(word(pe+6))]
def offset(rva):
    for s in sections:
        pos = rva - dword(s+12)
        if 0 <= pos < dword(s+16):
            return pos+dword(s+20)
    raise ValueError(f'unmapped RVA {rva:x}')

imports = offset(dword(opt+120))
dlls = {}
while dword(imports+12):
    p = offset(dword(imports+12))
    dll = exe[p:exe.index(b'\0',p)].decode('ascii').lower()
    cursor = offset(dword(imports))
    names = []
    while dword(cursor):
        fn = offset(dword(cursor))+2
        names.append(exe[fn:exe.index(b'\0',fn)].decode('ascii'))
        cursor += 8
    dlls[dll] = names
    imports += 20
assert set(dlls) == set('kernel32.dll user32.dll gdi32.dll shcore.dll shell32.dll dwmapi.dll'.split())
assert {'GetKeyState','GetForegroundWindow','UpdateLayeredWindow','TrackPopupMenuEx','GetCursorPos','SetTimer'} <= set(dlls['user32.dll'])

base = offset(dword(opt+128))
resources = {}
def collect(loc, ids):
    n = word(loc+12)+word(loc+14)
    for i in range(n):
        k, entry = unpack_from('<II', exe, loc+16+i*8)
        pos = base + (entry & 0x7fffffff)
        if entry & 0x80000000:
            collect(pos, ids+(k,))
        else:
            start = offset(dword(pos))
            resources[ids+(k,)] = exe[start:start+dword(pos+4)]
collect(base, ())
manifest = resources[24,1,0]
ElementTree.fromstring(manifest)
assert b'PerMonitorV2' in manifest and b'asInvoker' in manifest
count = 0
if (src/'icon.ico').exists():
    ico = (src/'icon.ico').read_bytes()
    group = resources[14,1,0]
    assert group[:6] == ico[:6]
    count = unpack_from('<H',group,4)[0]
    assert count>0
    for i in range(count):
        n, pos = unpack_from('<II',ico,6+i*16+8)
        assert resources[3,i+1,0] == ico[pos:pos+n]
        assert unpack_from('<H',group,6+i*14+12)[0] == i+1
for label in (src/'menu.txt').read_text(encoding='utf-8').splitlines():
    assert label.encode('utf-16-le') in exe
atlas = (src/'atlas.bin').read_bytes()
assert atlas and atlas in exe
print(json.dumps(dict(format='x64 Windows GUI',dlls=list(dlls),icons=count,
                      atlas_bytes=len(atlas),exe_bytes=len(exe),dpi='PerMonitorV2',elevation='asInvoker')))
