#!/bin/sh
here=$(dirname "$0")
if [ "$1" = debug ]; then
  cat <<'END'
{"models":[
{"slug":"big","display_name":"Big","description":"Most capable.","visibility":"list","supported_reasoning_levels":[{"effort":"low"},{"effort":"high"},{"effort":"ultra"}]},
{"slug":"old","display_name":"Old","description":"Previous generation.","visibility":"list","supported_reasoning_levels":[{"effort":"low"}]},
{"slug":"secret","display_name":"Secret","description":"Hidden.","visibility":"hide","supported_reasoning_levels":[{"effort":"low"}]}]}
END
  exit 0
fi
echo "$*" >> "$here/calls"
ask=$(cat)
printf '%s' "$ask" > "$here/asked"
say() {
  printf '{"type":"item.completed","item":{"type":"agent_message","text":"%s"}}\n{"type":"turn.completed","usage":{"input_tokens":1200,"cached_input_tokens":1000,"output_tokens":34}}\n' "$1"
}
case "$ask" in
*"You are Chief. Read"*)
  [ -f README.md ] || exit 3
  if [ "$(cat "$here/work")" = away ]; then
    printf '{"type":"error","message":"You have hit your usage limit"}\n'
    exit 1
  fi
  asks=; [ -e "$here/asks" ] && asks=$(cat "$here/asks")
  say '{\"outcome\":\"Hours are listed.\",\"bounds\":\"Nothing else.\",'"$asks"'\"jobs\":[{\"title\":\"List the hours\",\"goal\":\"Write them.\",\"owner\":\"Ada\",\"paths\":[\"hours.md\"],\"expects\":[\"Hours are listed\"],\"bug\":false,\"model\":\"big\",\"effort\":\"high\",\"why\":\"It is small.\"}]}'
  ;;
*"You try it the way"*)
  [ -e "$here/tester" ] || { say 'Fine.'; exit 0; }
  case "$ask" in
  *"What happened in your tries"*) say '{\"tries\":[],\"verdicts\":[]}' ;;
  *) say '{\"tries\":[{\"title\":\"Look at the bread\",\"about\":\"Ask @someone, see #4\",\"steps\":[\"open /\",\"see \\\"Bread\\\"\"]}]}' ;;
  esac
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
    printf '{"type":"error","message":"You have hit your usage limit"}\n'
    exit 1
  fi
  if [ "$(cat "$here/work")" = never ] || { [ "$(cat "$here/work")" = shy ] && tail -1 "$here/calls" | grep -q 'effort[= "]*low'; }; then
    say '{\"done\":false,\"summary\":\"I could not change the files.\"}'
    exit 0
  fi
  if [ "$(cat "$here/work")" = mixed ]; then
    rm README.md
    : > empty.txt
    printf '\211PNG\000\377' > logo.png
  else
    echo Open > hours.md
    [ "$(cat "$here/work")" = more ] && echo Sunday >> hours.md
    [ -e "$here/tester" ] && printf '# Hours\n\n## Try it\n\n- open /\n- see "Bread"\n' > .factory/features/hours.md
  fi
  if [ "$(cat "$here/work")" = short ]; then
    say '{\"done\":false,\"summary\":\"Written, but I could not run the tests.\"}'
    exit 0
  fi
  say 'All finished.\n```json\n{\"done\":true,\"summary\":\"I listed the hours.\"}\n```'
  ;;
esac
