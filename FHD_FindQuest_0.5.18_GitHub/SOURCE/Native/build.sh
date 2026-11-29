#!/usr/bin/env bash
set -euo pipefail
# Reproducible freestanding Windows x86 PE32 build via Zig 0.17.1+
ZIG="${ZIG:-zig}"
"$ZIG" cc -target x86-windows-msvc -std=c11 -O2 -ffreestanding -fno-builtin \
  -Wall -Wextra -Werror -c find_quest.c -o find_quest.obj
"$ZIG" lld-link /lib /def:kernel32.def /machine:x86 /out:kernel32.lib
"$ZIG" lld-link /DLL /NOLOGO /MACHINE:X86 /SAFESEH:NO /TIMESTAMP:0 /NODEFAULTLIB \
  /ENTRY:DllMain@12 /DEF:find_quest.def /OUT:FHDFindQuest.dll \
  /alternatename:__imp__VirtualProtect@16=__imp__VirtualProtect \
  find_quest.obj kernel32.lib
rm -f find_quest.obj kernel32.lib
echo "Built FHDFindQuest.dll successfully."
