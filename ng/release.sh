#!/usr/bin/env bash
# Create the release tag vX.Y.Z+<upstream base sha> for the current commit.
#   X.Y.Z  = ng/VERSION, our patch-set version. Bump it when our patches change.
#   <sha>  = the upstream commit nostalgia is based on (merge-base with upstream).
# The tag is only created locally; push it to trigger the release build:
#   git push origin <tag>
source "$(dirname "$0")/lib.sh"

[ "$(git branch --show-current)" = nostalgia ] || { echo "run this on the nostalgia branch" >&2; exit 1; }
[ -z "$(git status --porcelain)" ] || { echo "working tree is dirty" >&2; exit 1; }
if git rev-parse -q --verify "refs/tags/$TAG" >/dev/null; then
  echo "tag $TAG already exists: bump ng/VERSION or rebase onto a newer upstream" >&2
  exit 1
fi

git tag -a "$TAG" -m "ReHLDS $NG_VERSION on upstream $BASE7 ($PATCHES patches, $BEHIND commits behind upstream)"
echo "created $TAG ($PATCHES patches, $BEHIND behind upstream)"
echo "push it with: git push origin $TAG"
