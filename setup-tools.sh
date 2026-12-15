#!/bin/bash
set -euo pipefail
mkdir -p deps x86_64 aarch64
for arch in aarch64 x86_64;do
 for name in musl-dev-1.2.5-r13 libx11-dev-1.8.11-r0 xorgproto-2024.1-r0;do
  file=$arch/$name.apk
  test -s "$file" || curl -fSL --retry 2 "https://dl-cdn.alpinelinux.org/alpine/v3.22/main/$file" -o "$file"
 done
done
for name in provider shared api aidl;do
 test -s "deps/$name.aar" || curl -fSL --retry 2 "https://repo.maven.apache.org/maven2/dev/rikka/shizuku/$name/13.1.5/$name-13.1.5.aar" -o "deps/$name.aar"
done
test -s deps/ecj.jar || curl -fSL --retry 2 https://repo.maven.apache.org/maven2/org/eclipse/jdt/ecj/3.39.0/ecj-3.39.0.jar -o deps/ecj.jar
sha256sum -c tools.lock
for arch in x86_64 aarch64;do for file in "$arch"/*.apk;do tar --warning=no-unknown-keyword -xzf "$file" -C "$arch" usr;done;done
for name in provider shared api aidl;do unzip -p "deps/$name.aar" classes.jar >"deps/$name.jar";done
