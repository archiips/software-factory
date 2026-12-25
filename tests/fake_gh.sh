#!/bin/sh
here=$(dirname "$0")
echo "$*" >> "$here/ghcalls"
state=$(cat "$here/pull" 2>/dev/null || echo OPEN)
case "$1 $2" in
"repo view")
  [ "$state" = OFFLINE ] && exit 1
  echo '{"defaultBranchRef":{"name":"main"},"viewerPermission":"ADMIN"}'
  ;;
"pr create")
  cat > "$here/body"
  echo "file://$here/hub/me/shop/pull/1"
  ;;
"pr edit")
  cat > "$here/body"
  ;;
"pr view")
  branch=$(git -C "$here/hub/me/shop.git" for-each-ref --format='%(refname:lstrip=2)' refs/heads/software-factory | head -1)
  echo "{\"state\":\"$state\",\"headRefName\":\"$branch\",\"baseRefName\":\"main\"}"
  ;;
*) exit 1 ;;
esac
