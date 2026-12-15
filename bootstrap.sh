#!/bin/bash
set -eu
for abi in aarch64 x86_64; do
 if ! test -s "$abi.zip";then
  curl -fL --retry 2 "https://github.com/termux/termux-packages/releases/download/bootstrap-2026.12.13-r1%2Bapt.android-7/bootstrap-$abi.zip" -o "$abi.zip"
 fi
done
sha256sum -c bootstrap.lock
