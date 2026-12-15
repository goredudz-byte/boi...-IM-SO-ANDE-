#!/bin/bash
set -eu
arch=${1:-aarch64}
printf '%s\n' "$PWD/cache/main" "$PWD/cache/community" >repos
../sbin/apk.static --arch "$arch" --allow-untrusted --no-network --no-scripts --no-chown --root "$PWD/root" --repositories-file "$PWD/repos" add --initdb icewm tigervnc busybox alpine-baselayout font-dejavu xterm xfe xsetroot font-misc-misc font-alias font-cursor-misc mkfontscale "${@:2}"
