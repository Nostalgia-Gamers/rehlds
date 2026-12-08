# Shared by status.sh and release.sh. Source it, do not run it.
set -euo pipefail

# The ref that mirrors upstream rehlds/ReHLDS.
if git remote | grep -qx upstream; then
  git fetch -q upstream master
  UPSTREAM_REF=upstream/master
else
  git fetch -q origin master
  UPSTREAM_REF=origin/master
fi

NG_VERSION=$(tr -d '[:space:]' < "$(git rev-parse --show-toplevel)/ng/VERSION")
BASE=$(git merge-base HEAD "$UPSTREAM_REF")
BASE7=$(git rev-parse --short=7 "$BASE")
BEHIND=$(git rev-list --count "$BASE..$UPSTREAM_REF")
PATCHES=$(git rev-list --count --no-merges "$BASE..HEAD")
TAG="v${NG_VERSION}+${BASE7}"
