#!/bin/bash
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
export PREFIX=$d/files/usr HOME=$d TRACE=$d/trace PATH="$d/files/usr/bin:$PATH"
mkdir -p "$PREFIX/bin";touch "$d/.ande-configured"
cat > "$PREFIX/bin/apt-get" <<'MOCK'
#!/bin/sh
echo "$@" >> "$TRACE"
if [ "$1" = install ]; then
 echo '#!/bin/sh' > "$PREFIX/bin/tree"
 echo 'echo "test $*"' >> "$PREFIX/bin/tree"
 chmod +x "$PREFIX/bin/tree"
fi
MOCK
echo -e '#!/bin/sh\necho "$PREFIX/bin/tree"' >"$PREFIX/bin/dpkg-query"
chmod +x "$PREFIX"/bin/*
bash packages.sh install tree |grep 'ande run tree'
test -d "$d/cache/apt/archives/partial"
grep -Fx 'install tree' "$TRACE"
grep -F 'Error-Mode=any update' "$TRACE"
bash packages.sh run tree -L 2 |grep -Fx 'test -L 2'
bash packages.sh remove tree
grep -Fx 'remove tree' "$TRACE"
for word in '-y' '../foo' 'tree-' 'a;ls';do if bash packages.sh install "$word" 2>/dev/null;then exit 1;fi;done
echo 'PASS CLI routing, initial refresh and argument checks'
