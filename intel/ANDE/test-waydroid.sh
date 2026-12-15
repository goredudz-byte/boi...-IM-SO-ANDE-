#!/bin/bash
set -eu
apk=${1:-"$HOME/Downloads/ANDE-0.6-x86_64.apk"}
test -r "$apk" || { echo "Pass the downloaded APK path as the first argument."; exit 1; }
[[ -n ${WAYLAND_DISPLAY:-} ]] || { echo 'Open Konsole in Plasma Wayland.'; exit 1; }
command -v waydroid >/dev/null || { echo 'Install and initialize Waydroid first.'; exit 1; }
if ! waydroid status | grep -q 'Session:.*RUNNING'; then
  waydroid session start &
fi
for i in {1..90}; do
  if waydroid status | grep -q 'Session:.*RUNNING' && waydroid app list 2>/dev/null | grep 'packageName:' >/dev/null; then break; fi
  sleep 1
done
waydroid status
waydroid app install "$apk"
waydroid app list | grep -F 'org.ande.desktop' || { echo 'Installation not confirmed.'; exit 1; }
waydroid app launch org.ande.desktop
echo 'Launch requested. Look for the IceWM taskbar in Waydroid.'
