#!/bin/bash
set -euo pipefail
mkdir -p assets lib/arm64-v8a root ../sbin
while read -r sum file url; do
 mkdir -p "$(dirname "$file")"
 if ! test -s "$file"; then curl -fSL --retry 3 "$url" -o "$file"; fi
 echo "$sum  $file" | sha256sum -c -
done < <(cat downloads.lock modes.lock upstream.lock)
tar xzf apk-tools.apk sbin/apk.static
cp sbin/apk.static ../sbin/
for f in *.deb; do dpkg-deb -x "$f" ../deps; done
bash install.sh
python3 pack.py
bash install.sh aarch64 scrcpy
python3 pack_x11.py
