#!/bin/bash
set -eu
arch=$1
sdk=$2
root=$3
ndk=$ANDROID_NDK_HOME
cc="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/clang"
src=../../native
flags=(--target="$arch-linux-musl" -nostdlib -nostdinc -isystem "$sdk/usr/include" -isystem "$("$cc" -print-resource-dir)/include" -isystem ../../usr/include -fuse-ld=lld -O2 -Wno-implicit-function-declaration)
link=("$root/usr/lib/libX11.so.6" "$root/lib/ld-musl-$arch.so.1" "$sdk/usr/lib/crtn.o")
exe=(-fPIE -pie -Wl,-dynamic-linker,/lib/ld-musl-$arch.so.1 "$sdk/usr/lib/Scrt1.o" "$sdk/usr/lib/crti.o")
"$cc" "${flags[@]}" "${exe[@]}" "$src"/pclock/src/{Main,Graphics}.c "$root/usr/lib/libXext.so.6" "$root/usr/lib/libXpm.so.4" "${link[@]}" -o fpclock
"$cc" "${flags[@]}" "${exe[@]}" "$src"/colorpicker/colorpicker.c "${link[@]}" -o colorpicker
"$cc" "${flags[@]}" -fPIC -shared "$src"/XOverrideFontCursor/XOverrideFontCursor.c "$root/usr/lib/libX11.so.6" "$root/lib/ld-musl-$arch.so.1" -o XOverrideFontCursor.so
