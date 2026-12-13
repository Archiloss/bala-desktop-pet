"""Build standard Win32 resource records and module definitions from local inputs."""
from pathlib import Path
from struct import pack, unpack_from
import re
import sys

out = Path(sys.argv[1])
decls = {}
for dll, name in re.findall(r"^API\((\w+),\s*[^,]+,\s*(\w+),", Path('win.c').read_text(encoding='utf-8'), re.M):
    decls.setdefault(dll, []).append(name)
for dll, names in decls.items():
    (out / (dll + '.def')).write_text('LIBRARY ' + dll + '.dll\nEXPORTS\n' + '\n'.join(names) + '\n', encoding='ascii')

menu = Path('menu.txt').read_text(encoding='utf-8').splitlines()
if len(menu) == 14:
    menu.append('追着鼠标跑')
assert len(menu) == 15
(out/'menu.inc').write_text(''.join(f'L"{label}",\n' for label in menu), encoding='utf-8')

def record(kind, number, data):
    header = pack('<IIHHHHIHHII', len(data), 32, 65535, kind, 65535, number, 0, 0x1030 if kind else 0, 0, 0, 0)
    return header + data + b'\0' * (-len(data) % 4)

manifest = b"""<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
 <assemblyIdentity version="1.0.0.0" processorArchitecture="amd64" name="Bala.DesktopPet" type="win32"/>
 <trustInfo xmlns="urn:schemas-microsoft-com:asm.v3">
  <security><requestedPrivileges><requestedExecutionLevel level="asInvoker" uiAccess="false"/></requestedPrivileges></security>
 </trustInfo>
 <compatibility xmlns="urn:schemas-microsoft-com:compatibility.v1"><application>
  <supportedOS Id="{8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a}"/>
 </application></compatibility>
 <application xmlns="urn:schemas-microsoft-com:asm.v3"><windowsSettings>
  <dpiAware xmlns="http://schemas.microsoft.com/SMI/2005/WindowsSettings">true/pm</dpiAware>
  <dpiAwareness xmlns="http://schemas.microsoft.com/SMI/2016/WindowsSettings">PerMonitorV2,PerMonitor</dpiAwareness>
 </windowsSettings></application>
</assembly>"""
resources = record(0, 0, b'') + record(24, 1, manifest)
if Path('icon.ico').is_file():
    ico = Path('icon.ico').read_bytes()
    reserved, category, count = unpack_from('<HHH', ico)
    assert reserved == 0 and category == 1 and 0 < count <= 256
    group = ico[:6]
    for i in range(count):
        pos = 6 + 16 * i
        length, offset = unpack_from('<II', ico, pos + 8)
        assert 0 < length <= len(ico) - offset
        resources += record(3, i + 1, ico[offset:offset+length])
        group += ico[pos:pos+12] + pack('<H', i + 1)
    resources += record(14, 1, group)
(out/'win.res').write_bytes(resources)
