#!/bin/sh
here=$(dirname "$0")
[ "$1" = go ] || exit 2
ask=$(cat)
say() {
  printf '{"k":"do","v":"Thinking"}\n{"k":"end","v":%s,"in":70,"out":7}\n' "$1"
}
case "$ask" in
*"You review"*)
  all=
  for key in $(printf '%s' "$ask" | sed -n 's/.*"key": "\([^"]*\)".*/\1/p'); do
    all="$all${all:+,}{\"key\":\"$key\",\"answer\":\"met\",\"note\":\"Fine\",\"places\":[]}"
  done
  say "{\"findings\":[$all]}"
  ;;
*)
  echo Relay > relay.md
  say '{"done":true,"summary":"I wrote it."}'
  ;;
esac
