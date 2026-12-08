#!/usr/bin/env bash
# How far is this fork from upstream, and what do we carry on top of it?
source "$(dirname "$0")/lib.sh"

echo "version      : $NG_VERSION"
echo "next tag     : $TAG"
echo "upstream base: $BASE7 ($(git log -1 --format=%cs "$BASE"))"
echo "behind       : $BEHIND upstream commits ($UPSTREAM_REF)"
echo "our patches  : $PATCHES"
echo
git log --no-merges --format='  %h %s' "$BASE..HEAD"
