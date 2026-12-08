# Nostalgia Gamers fork

| Branch | What it is |
|---|---|
| `master` | Mirror of `rehlds/ReHLDS`. Fast-forward only, never commit here. |
| `nostalgia` | Default branch. `master` + our patches (one commit per fix). Releases come from here. |
| `fix/*`, `feature/*` | Work in progress, merged into `nostalgia`. |

Remotes: `origin` = this fork, `upstream` = rehlds/ReHLDS.

## Taking new upstream commits
```
git fetch upstream
git switch nostalgia && git rebase upstream/master   # git config rerere.enabled true
git push --force-with-lease origin nostalgia
ng/status.sh                                         # distance + our patch list
```
Our CI lives in new files only (`ng/`, `.github/workflows/ng-*.yml`), so rebases
do not conflict with upstream. Upstream's `build.yml` is disabled in Actions.
`ng-sync-upstream.yml` fast-forwards `master` daily and keeps an `upstream-sync`
issue open while `nostalgia` is behind.

## Releasing
Tags are `vX.Y.Z+<upstream sha>`: `X.Y.Z` is `ng/VERSION` (bump it when our patch
set changes), the sha is the upstream commit we are based on.
```
ng/release.sh && git push origin <tag>
```
The tag triggers `ng-build.yml` (GitHub-hosted runners), which attaches
`rehlds-<tag>-linux32.tar.gz` to a GitHub release.
