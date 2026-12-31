#!/bin/sh
here=$(dirname "$0")
echo "$*" >> "$here/ghcalls"
state=$(cat "$here/pull" 2>/dev/null || echo OPEN)
[ "$(cat "$here/slow" 2>/dev/null)" = "$1 $2" ] && touch "$here/reached" && sleep 2
case "$1 $2" in
"repo view")
  [ "$state" = OFFLINE ] && exit 1
  echo '{"defaultBranchRef":{"name":"main"},"viewerPermission":"ADMIN","mergeCommitAllowed":true,"squashMergeAllowed":true,"rebaseMergeAllowed":true}'
  ;;
"pr create")
  cat > "$here/body"
  echo "file://$here/hub/me/shop/pull/1"
  ;;
"pr edit")
  cat > "$here/body"
  ;;
"pr merge")
  hub="$here/hub/me/shop.git"
  how=$(cat "$here/merging" 2>/dev/null)
  branch=$(git -C "$hub" for-each-ref --format='%(refname:lstrip=2)' refs/heads/software-factory | head -1)
  [ "$how" = late ] && git -C "$hub" update-ref "refs/heads/$branch" "$(cat "$here/newer")"
  tip=$(git -C "$hub" rev-parse "refs/heads/$branch")
  [ "$how" != refuse ] && [ "$4 $5 $6" = "--merge --match-head-commit $tip" ] || exit 1
  made=$(git -C "$hub" -c user.name=Hub -c user.email=hub@localhost commit-tree "$tip^{tree}" -p main -p "$tip" -m Merge)
  if [ -e "$here/racer" ]; then
    as() { GIT_INDEX_FILE="$here/index" git -C "$hub" -c user.name=Hub -c user.email=hub@localhost "$@"; }
    blob=$(as hash-object -w "$here/racer")
    mix() { as read-tree "$1" && as update-index --add --cacheinfo "100644,$blob,$(cat "$here/racer")" && as write-tree; }
    first=$(as commit-tree "$(mix main)" -p main -m Racer)
    [ "$how" = after ] && made=$(as commit-tree "$(mix "$made")" -p "$made" -m Racer) || made=$(as commit-tree "$(mix "$tip")" -p "$first" -p "$tip" -m Merge)
  fi
  git -C "$hub" update-ref refs/heads/main "$made"
  echo MERGED > "$here/pull"
  [ "$how" = lost ] && touch "$here/silent" && exit 1
  exit 0
  ;;
"pr view")
  [ -e "$here/silent" ] && exit 1
  [ -e "$here/blind" ] && case "$*" in *statusCheckRollup*) exit 1 ;; esac
  branch=$(git -C "$here/hub/me/shop.git" for-each-ref --format='%(refname:lstrip=2)' refs/heads/software-factory | head -1)
  tip=$(git -C "$here/hub/me/shop.git" rev-parse --verify --quiet refs/pull/1/head || git -C "$here/hub/me/shop.git" rev-parse --verify --quiet "refs/heads/$branch")
  made=null
  spot=main
  [ "$(cat "$here/merging" 2>/dev/null)" = after ] && spot=main^1
  [ "$state" = MERGED ] && made="{\"oid\":\"$(git -C "$here/hub/me/shop.git" rev-parse $spot)\"}"
  echo "{\"mergeCommit\":$made,\"state\":\"$state\",\"headRefName\":\"$branch\",\"baseRefName\":\"main\",\"headRefOid\":\"$tip\",\"number\":1,\"statusCheckRollup\":$(cat "$here/checks" 2>/dev/null || echo "[]")}"
  ;;
*) exit 1 ;;
esac
