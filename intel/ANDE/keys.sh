#!/bin/bash
set -eu
arch=$1
sdk=$2
root=$3
cc="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin/clang"
"$cc" --target="$arch-linux-musl" -nostdlib -nostdinc -isystem "$sdk/usr/include" -isystem "$("$cc" -print-resource-dir)/include" -fuse-ld=lld -fPIE -pie -O2 -Wall -Wl,-dynamic-linker,/lib/ld-musl-$arch.so.1 "$sdk/usr/lib/Scrt1.o" "$sdk/usr/lib/crti.o" keys.c "$root/usr/lib/libX11.so.6" "$root/usr/lib/libXtst.so.6" "$root/lib/ld-musl-$arch.so.1" "$sdk/usr/lib/crtn.o" -o ande-keys
"$cc" --target="$arch-linux-musl" -nostdlib -nostdinc -isystem "$sdk/usr/include" -isystem "$("$cc" -print-resource-dir)/include" -fuse-ld=lld -fPIE -pie -O2 -Wall -Wl,-dynamic-linker,/lib/ld-musl-$arch.so.1 "$sdk/usr/lib/Scrt1.o" "$sdk/usr/lib/crti.o" pkg_entry.c "$root/lib/ld-musl-$arch.so.1" "$sdk/usr/lib/crtn.o" -o ande-cli
