#!/bin/sh
here=$(dirname "$0")
echo "$*" >> "$here/calls"
ask=$(cat)
say() {
  printf '{"type":"result","subtype":"success","is_error":false,"structured_output":%s}\n' "$(printf '%s' "$1" | sed 's/\\"/"/g')"
}
case "$ask" in
*"You are Chief. Read"*)
  [ -f README.md ] || exit 3
  say '{\"outcome\":\"Hours are listed.\",\"bounds\":\"Nothing else.\",\"jobs\":[{\"title\":\"List the hours\",\"goal\":\"Write them.\",\"owner\":\"Ada\",\"paths\":[\"hours.md\"],\"expects\":[\"Hours are listed\"],\"bug\":false,\"model\":\"opus\",\"effort\":\"high\",\"why\":\"It is small.\"}]}'
  ;;
*"You review"*)
  all=
  for key in $(printf '%s' "$ask" | sed -n 's/.*"key": "\([^"]*\)".*/\1/p'); do
    all="$all${all:+,}{\\\"key\\\":\\\"$key\\\",\\\"answer\\\":\\\"met\\\",\\\"note\\\":\\\"Fine\\\",\\\"places\\\":[]}"
  done
  say "{\\\"findings\\\":[$all]}"
  ;;
*)
  if [ "$(cat "$here/work")" = limit ]; then
    printf '{"type":"result","subtype":"success","is_error":true,"api_error_status":429,"result":"You have hit your session limit"}\n'
    exit 1
  fi
  if [ "$(cat "$here/work")" = mixed ]; then
    rm README.md
    : > empty.txt
    printf '\211PNG\000\377' > logo.png
  else
    echo Open > hours.md
  fi
  if [ "$(cat "$here/work")" = short ]; then
    say '{\"done\":false,\"summary\":\"Written, but I could not run the tests.\"}'
    exit 0
  fi
  say '{\"done\":true,\"summary\":\"I listed the hours.\"}'
  ;;
esac
