#!/bin/bash
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
export PATH="$d:$PATH" TRACE="$d/trace"
sed "s|/tmp/|$d/|g;s|/root/.ande-port|$d/ande-port|g" xapp >"$d/bridge"
cat >"$d/adb" <<'MOCK'
#!/bin/sh
echo "$*" >> "$TRACE"
case "$*" in
 *get-state) echo device;;
esac
MOCK
cat >"$d/scrcpy" <<'MOCK'
#!/bin/sh
echo "$SDL_VIDEODRIVER $*" >> "$TRACE"
MOCK
cat >"$d/xterm" <<'MOCK'
#!/bin/sh
echo dialog >> "$TRACE"
MOCK
chmod +x "$d"/{adb,scrcpy,xterm}
if sh "$d/bridge" run com.android.settings; then exit 1; fi
grep -qx dialog "$TRACE"
if sh "$d/bridge" run 'x;ls'; then exit 1; fi
printf '\n\n' | sh "$d/bridge" waydroid >/dev/null
sh "$d/bridge" run com.android.settings
grep -q '^x11 --serial=127.0.0.1:5555 --new-display=720x480/120 --start-app=com.android.settings ' "$TRACE"
printf '33333\n44444\n\n' | sh "$d/bridge" pair >/dev/null
grep -q '^pair 127.0.0.1:33333$' "$TRACE"
grep -q '^connect 127.0.0.1:44444$' "$TRACE"
printf '\n'|sh "$d/bridge" stop >/dev/null
test ! -e "$d/ande-port"
echo 'PASS mock launch, invalid package, setup, pairing and disconnect'
echo ready > "$d/ande-shizuku"
sh "$d/bridge" run com.android.settings
grep -q '^x11 --serial=ANDE .*--port=27183:27199 ' "$TRACE"
echo 'PASS Shizuku client selection'
sed -i "s|/bin/sh /request|/bin/sh $d/request|" "$d/bridge"
echo 'echo "$1" >> "$TRACE"' >"$d/request"
echo failure > "$d/log"
printf 'y\n' | sh "$d/bridge" error "$d/log" 13 >/dev/null || :
grep -qx 13 "$TRACE"
printf 'n\n' | sh "$d/bridge" error "$d/log" 14 >/dev/null || :
if grep -qx 14 "$TRACE";then exit 1;fi
echo 'PASS Android fallback consent'
