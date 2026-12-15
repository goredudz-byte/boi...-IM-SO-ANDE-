#!/bin/bash
set -eu
d=$(mktemp -d)
server=$$
export d server
trap 'touch "$d/end"; wait || :; rm -rf "$d"' EXIT
for name in icewm nscde; do
 cat >"$d/$name" <<'SH'
#!/bin/sh
echo "${0##*/}" >> "$d/seen"
trap 'exit 0' TERM
while true;do sleep .05;done
SH
 chmod +x "$d/$name"
done
export PATH="$d:$PATH"
sed -n '/^export NSCDE_ROOT/,$p' session | sed "s|/root/|$d/|g;s|exec nscde|exec $d/nscde|;s|/tmp/end|$d/end|g;s|xsetroot -solid|: |g;s|sleep .4|sleep .05|g" > "$d/loop"
sh "$d/loop" &
pid=$!
await_wm(){
 for i in {1..100};do test "$(tail -1 "$d/seen" 2>/dev/null || :)" = "$1" && return 0; sleep .05;done
 exit 1
}
await_wm icewm
touch "$d/.ande-nscde"; await_wm nscde
rm "$d/.ande-nscde"; await_wm icewm
echo -e '#!/bin/sh\necho failed >> "$d/seen"\nexit 1' > "$d/nscde"
touch "$d/.ande-nscde"; sleep .5;await_wm icewm
grep -q failed "$d/seen"
test ! -e "$d/.ande-nscde"
touch "$d/end"; wait "$pid"
echo 'PASS mock live switch, return and crash fallback'
