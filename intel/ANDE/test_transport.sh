#!/bin/bash
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
sed "s|/tmp/|$d/|g;s|exec /bin/busybox sleep 86400|exit 0|" sbridge >"$d/transport"
t(){ sh "$d/transport" -s ANDE "$@"; }
sh "$d/transport" devices -l |grep -q model:Shizuku
if t reverse localabstract:scrcpy_deadbeef tcp:80;then exit 1;fi
if t shell 'scid=../test';then exit 1;fi
t reverse localabstract:scrcpy_deadbeef tcp:27183
t shell CLASSPATH=scrcpy app_process / com.genymobile.scrcpy.Server 3.2 scid=deadbeef &
pid=$!
for i in {1..50};do test -f "$d/display-deadbeef.request" && break;sleep .02;done
grep -qx 27183 "$d/display-deadbeef.request"
echo ok >"$d/display-deadbeef.reply"
wait "$pid"
echo 'PASS transport mapping, argument validation and simulated service acknowledgment'
