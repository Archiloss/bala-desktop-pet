#!/bin/bash
# Cross-build the Windows GUI executable with clang + lld-link, no Windows SDK.
set -euo pipefail
cd "$(dirname "$0")"
out=../winbuild
mkdir -p "$out"
if command -v lld-link >/dev/null; then
  linker=(lld-link)
else
  root=$(rustc --print sysroot)
  host=$(rustc -vV | awk '/^host:/ {print $2}')
  linker=("$root/lib/rustlib/$host/bin/rust-lld" -flavor link)
  export DYLD_LIBRARY_PATH="$root/lib${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"
  export LD_LIBRARY_PATH="$root/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi
python3 winres.py "$out"
libs=()
for dll in kernel32 user32 gdi32 shcore dwmapi shell32; do
  "${linker[@]}" /machine:x64 /dll /noentry "/def:$out/$dll.def" "/out:$out/$dll.dll" "/implib:$out/$dll.lib"
  libs+=("$out/$dll.lib")
done
cc=(clang --target=x86_64-pc-windows-msvc -c -O2 -ffreestanding -fno-stack-protector -funwind-tables -fno-math-errno -fno-ident -Wall -Wextra)
"${cc[@]}" -I"$out" win.c -o "$out/win.obj"
"${cc[@]}" pet.c -o "$out/pet.obj"
printf '%s\n' '.section .rdata,"dr"' '.p2align 4' '.globl atlas_start,atlas_end' 'atlas_start:' '.incbin "atlas.bin"' 'atlas_end:' > "$out/atlas.s"
clang --target=x86_64-pc-windows-msvc -c "$out/atlas.s" -o "$out/atlas.obj"
"${linker[@]}" /machine:x64 /subsystem:windows,10.0 /nodefaultlib /entry:WinMainCRTStartup /manifest:no /dynamicbase /nxcompat /highentropyva /opt:ref /opt:icf /timestamp:0 /out:../Bala.exe "$out"/{win,pet,atlas}.obj "$out/win.res" "${libs[@]}"
