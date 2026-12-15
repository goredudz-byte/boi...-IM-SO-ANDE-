#!/data/data/com.termux/files/usr/bin/bash
set -eu
usage(){
 printf '%s\n' 'ANDE 0.6.2  |  Termux packages' \
 '  ande install NAME [NAME ...]   Install with dependencies' \
 '  ande search WORD               Search the repository' \
 '  ande info NAME                 Show package details' \
 '  ande list                      List installed packages' \
 '  ande run COMMAND [ARGS ...]    Run a Termux program' \
 '  ande shell                     Open the Termux environment' \
 '  ande update                    Refresh signed indexes' \
 '  ande remove NAME [NAME ...]    Remove packages' \
 '  ande doctor                    Check architecture and paths'
}
fail(){ echo "ande: $*" >&2;exit 2; }
cmd=${1:-help};if (($#));then shift;fi
case "$cmd" in
 help|-h|--help) usage;exit 0;;
 install|remove|info)
  (($#)) || fail "specify a package name"
  for arg in "$@";do
   [[ $arg =~ ^[a-z0-9][a-z0-9.+-]*$ && $arg != *- ]] || fail "invalid package name: $arg"
  done;;
 search) (($#)) && [[ -n $1 && $1 != -* ]] || fail 'specify a search term';;
 run) (($#)) && [[ $1 =~ ^[a-zA-Z0-9_][a-zA-Z0-9_.+-]*$ ]] || fail 'specify a command name';;
 list|update|shell|doctor) (($#==0)) || fail "unexpected argument";;
 *) usage;exit 2;;
esac
umask 022
export TERMUX_PACKAGE_MANAGER=apt
# APT uses the Android app cache outside the bootstrap prefix.
mkdir -p "$PREFIX/../../cache/apt/archives/partial" "$PREFIX/var/cache/apt/archives/partial" "$PREFIX/var/lib/apt/lists/partial"
stage="$PREFIX/etc/termux/termux-bootstrap/second-stage/termux-bootstrap-second-stage.sh"
if [[ $cmd == doctor ]];then
 printf 'Prefix: %s\nUID: %s\nArchitecture: ' "$PREFIX" "$EUID"
 dpkg --print-architecture
 apt-get --version | head -1
 cat "$PREFIX/etc/apt/sources.list"
 exit 0
fi
if [[ $cmd == shell ]];then cd "$HOME";exec "$PREFIX/bin/bash" --noprofile --norc -i;fi
if [[ ! -f "$HOME/.ande-configured" ]];then
 mkdir -p "$PREFIX/var/lib/apt/lists/partial" "$PREFIX/var/cache/apt/archives/partial" "$PREFIX/var/log/apt" "$PREFIX/etc/apt/sources.list.d"
 if [[ -f $stage ]];then
  (flock -x 9
   if [[ ! -f "$HOME/.ande-configured" ]];then
    if [[ -e "$HOME/.ande-stage-pending" ]];then rm -f "$stage.lock";fi
    : > "$HOME/.ande-stage-pending"
    bash /opt/ande/stage.sh || exit 1
    mv "$HOME/.ande-stage-pending" "$HOME/.ande-configured"
   fi
  ) 9>"$HOME/.ande-stage-lock"
 else
  fail 'bootstrap configuration missing'
 fi
fi
refresh(){
 apt-get -o APT::Update::Error-Mode=any update
 : > "$HOME/.ande-index"
}
case "$cmd" in
 update) refresh;;
 list) exec dpkg-query -W '-f=${binary:Package}\t${Version}\n';;
 run)
  [[ -x "$PREFIX/bin/$1" && ! -d "$PREFIX/bin/$1" ]] || fail "no Termux executable named $1"
  exec "$PREFIX/bin/$1" "${@:2}";;
 remove) exec apt-get remove "$@";;
 install|info|search)
  if [[ ! -f "$HOME/.ande-index" ]] || (( $(date +%s) - $(stat -c %Y "$HOME/.ande-index") > 86400 ));then refresh;fi
  case "$cmd" in
   search) exec apt-cache search "$*";;
   info) exec apt-cache show "$@";;
   install)
    apt-get install "$@"
    if [[ " $* " == *" x11-repo "* ]];then refresh;fi
    printf 'Termux commands from the selected packages:\n'
    dpkg-query -L "$@" | sed -n "s|^$PREFIX/bin/\\([^/]*\\)$|  ande run \\1|p" | head -30
    ;;
  esac;;
esac
