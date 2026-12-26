#!/usr/bin/env bash
set -euo pipefail
PS5_PAYLOAD_SDK="${PS5_PAYLOAD_SDK:-/opt/ps5-payload-sdk}"
[ -d "$PS5_PAYLOAD_SDK" ] || { echo "set PS5_PAYLOAD_SDK"; exit 1; }
CXX="${CXX:-clang++}"; LLD="${LLD:-ld.lld}"
OBJCOPY="${OBJCOPY:-llvm-objcopy}"; NM="${NM:-llvm-nm}"; OBJDUMP="${OBJDUMP:-llvm-objdump}"
CXXFLAGS=(--target=x86_64-sie-ps5 -std=c++17 -O2 -fno-exceptions -fno-rtti
  -ffreestanding -fno-builtin -fno-stack-protector -fno-plt -fvisibility=hidden
  -fno-asynchronous-unwind-tables -mno-red-zone -fno-zero-initialized-in-bss -Iinclude -Wall)
"$CXX" "${CXXFLAGS[@]}" -c -o blob.o src/blob.cpp
"$LLD" -T blob.ld --no-dynamic-linker -o blob.elf blob.o
"$OBJCOPY" -O binary blob.elf blob.bin
if "$OBJDUMP" -r blob.elf | grep -q R_X86_64; then echo "ERROR: relocations survived"; exit 1; fi
"$NM" blob.elf | grep -E "hook_run|g_origRun|g_hits|g_menuOpen|g_dbg" | awk '{print $3" 0x"$1}' > blob_syms.txt
echo "blob.bin $(stat -c%s blob.bin) bytes, 0 relocations"
cat blob_syms.txt
