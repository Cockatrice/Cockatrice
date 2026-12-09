# Reviewing Cockatrice upstream changes

This guide is the maintainer procedure for importing Cockatrice changes without overwriting Continuumatrice behavior. A clean merge is not evidence that a change is safe.

## Current baseline record

The checked-in history places the latest visible upstream-origin change before the Continuumatrice-specific commit sequence at local revision `601f6e03072ae7d2ac586fdb41c4e7a11d2d91c8`; the first visible Continuumatrice-specific commit is `b0bb57c348d08448d1d152e709c3be93fd8110f2` (`essence symbol update`). The local `601f6e0` commit was re-authored during import, so it is not itself a canonical Cockatrice revision. Cockatrice has a commit with the same upstream change title at `9fdbe45ffbe756ab43e0841b3df6151e2934b617`, but title matching alone does not prove tree equivalence.

**Pinned canonical upstream base: unresolved.** Before the first upstream sync, verify the candidate against upstream history (or compare its tree and patch sequence), then replace this note with the exact Cockatrice SHA and verification method. Do not use a guessed merge base.

## Add and inspect the upstream remote

Use a clean checkout and preserve the current Continuumatrice branch:

```bash
git remote add upstream https://github.com/Cockatrice/Cockatrice.git
git fetch --prune upstream
git remote -v
git branch --show-current
```

If upstream is already configured, verify its URL before fetching. Record the current Continuumatrice base branch and commit before creating an integration branch:

```bash
git rev-parse master
git switch -c upstream/review-YYYYMMDD master
```

### Resolve the source baseline

If Continuumatrice and upstream share commit ancestry, calculate and inspect the merge base:

\`\`\`bash
BASE=$(git merge-base master upstream/master)
printf 'Verified merge base candidate: %s\n' "$BASE"
git log --oneline --decorate --graph --boundary "$BASE..upstream/master"
git diff --stat "$BASE..upstream/master"
\`\`\`

If history was re-authored or cherry-picked and no reliable merge base exists, compare the known import boundary to Cockatrice directly. Verify both the resulting tree and the ordered patches; do not infer equivalence from matching commit subjects. Replace the sample SHA labels with the revisions you verified:

\`\`\`bash
LOCAL_BASE=local-import-boundary-sha
LOCAL_PARENT=local-parent-sha
CANDIDATE=candidate-upstream-sha
git show --format=fuller --stat "$LOCAL_BASE"
git show "$LOCAL_BASE^{tree}"
git show "$CANDIDATE^{tree}"
git range-diff "$CANDIDATE^..$CANDIDATE" "$LOCAL_PARENT..$LOCAL_BASE"
\`\`\`

A tree mismatch is expected when Continuumatrice changes are already present. Identify and account for those changes explicitly. Record the verified canonical Cockatrice SHA, the local comparison SHA, and the method in this document before importing upstream commits.

## Import and review

Fetch again immediately before the sync. Review the upstream range by commit and file, then integrate it on the disposable branch. Keep upstream changes and Continuumatrice adaptations as separate commits.

```bash
git log --reverse --oneline <verified-base>..upstream/master
git diff --name-status <verified-base>..upstream/master
git merge --no-ff --no-commit upstream/master
git diff --cached --check
git diff --cached
```

For every changed protected area below, write down whether it is an upstream improvement to keep, a conflict requiring a Continuumatrice adaptation, or an unrelated change to exclude. Do not accept a change solely because Git merged it. Resolve conflicts, build the supported targets, then commit the reviewed integration with the upstream base and range in the commit body.

## Protected Continuumatrice areas

| Area | Review locations | Required check |
| --- | --- | --- |
| Product identity and profile isolation | `cockatrice/src/main.cpp`, settings/cache paths, desktop and packaging files | Keep Continuumatrice executable, organization, settings, logs, URL scheme, and install identity separate from Cockatrice. |
| Card-data contract | `libcockatrice_card`, `doc/carddatabase_v4`, `tools/continuum-card-export` | Preserve native `continuumatrice_carddatabase` v4 and legacy Cockatrice XML input. Keep exporter/schema behavior aligned. |
| Essence identity | `libcockatrice_utility/.../essence_counter.h`, card properties, counter serialization | D remains canonical; P is normalized only at the documented legacy boundary. Do not reintroduce Magic color/cost assumptions. |
| Battlefield presentation | Front / Support / Command card-row presentation and XML `tablerow` | These are display bands over the shared table unless a separate rules change says otherwise. |
| Custom public piles | Limbo, Refuge, Oblivion client/server zone setup and protocol identifiers | Keep both local and dedicated server paths in agreement; check visibility, move/view actions, reconnect, and replay. |
| Server-owned Essence state | Essence pool UI, server counters, snapshots, and replay | Keep mutable match values server-authoritative; UI and card definitions must not become alternate state owners. |
| Magic-only integrations | Oracle/Scryfall download, Commander/EDHRec UI, Magic legality | Keep excluded from normal Continuumatrice behavior unless explicitly approved as a separate product feature. |

## Required validation before merge

- Confirm current CI results for desktop configure/build, lint/style, server configure/build, and CodeQL. If CI is unavailable, record exact local commands and outputs.
- Run the existing card database/parser checks against native and legacy XML fixtures.
- Run a two-player match covering Front/Support/Command display, Limbo/Refuge/Oblivion, Essence changes, disconnect/reconnect, and replay.
- Repeat the custom-state checks against the supported Continuum-Servatrice build when server code changed.
- Verify application/profile separation and confirm no Oracle/Magic catalogue update path was added.
- Record the tested commit SHA, platform, CI runs, and manual results in the PR and issue.

This checklist supplements the feature inventory and does not replace issue #16's pending live-match verification.