---
name: sync-main
description: Update RadioFoundry's fork main from upstream main and the Spectrum PR branch while preserving custom changes. Use when asked to catch main or the fork up with upstream.
---

<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->
<!-- Copyright (c) 2026 Sandro Kalatozishvili -->

# Sync fork main

Keep this fork's `main` as upstream main plus Spectrum and the owner's custom changes. The owner uses only DM-32.

## Branches

- `upstream/main`: the RadioFoundry base.
- `origin/feat/fm-spectrum-analyzer`: the Spectrum PR branch. The `radiofoundry-spectrum` worktree belongs to it.
- `origin/main`: the owner's custom integration branch. Do not submit it as an upstream PR.

Our main already includes Spectrum and the merged AES/Dual Watch fix. Preserve their ancestry and custom changes
through normal merges. Do not reconstruct the branch, replay old patches, rebase, reset or force-push. The `personal`
branch is no longer a sync source.

## Routine update

Inspect `git status --short --branch`, remotes and worktrees. Work in the existing `main` checkout when available.
Preserve uncommitted work; report any changes that block the merge rather than discarding or committing them.
Honor the user's commit and push constraints. If asked to prepare changes without committing, leave them uncommitted
and do not push; the normal merge-and-push sequence below does not override that request.

Fetch only the relevant branches:

```sh
git fetch upstream main
git fetch origin main
git fetch origin feat/fm-spectrum-analyzer
git switch main
```

Merge each source that has new commits, in this order:

```sh
git merge --no-edit origin/main
git merge --no-edit upstream/main
git merge --no-edit origin/feat/fm-spectrum-analyzer
```

An already included source needs no merge. If the Spectrum branch has been deleted after its upstream PR merged,
omit its fetch and merge. Continue from upstream main and the Spectrum ancestry already in our main; do not recreate
the old branch.

Resolve conflicts in the affected files, retaining upstream fixes and the intentional Spectrum and custom behavior.
Keep this skill, its gitignore exception and the fork preferences in AGENTS.md. Read the relevant spec only when a
conflict needs code decisions. If a resolution would change unclear custom behavior, ask for that decision instead
of guessing.

For a fork update request, publish with `git push origin main` unless the user requests local-only or uncommitted
work. Only publish the fork's main during this workflow; keep the Spectrum PR branch independent. If the push is
rejected because main advanced remotely, fetch and merge that update once before retrying. Report other rejections
or a second rejection; do not force-push.

## Validation

Routine conflict-free merges need no local firmware build or full test run. Check for unresolved conflicts, a clean
working tree and inclusion of the fetched source tips. Do not dispatch or wait for CI during routine synchronization.
Do not run full CI, a feature matrix, the complete host suite, gallery generation or builds for other boards unless
the user explicitly requests that broader scope.

If conflict resolutions or custom code changes need validation, use `BOARD=dm32` and targeted host tests for the
affected DM-32 behavior. Skill-only or documentation-only changes need no firmware build. Check the compiler only
when a build is needed:

```sh
make -s BOARD=dm32 print-cc
make -j8 BOARD=dm32
```

Use the existing compiler if available. If the DM-32 compiler is missing, report the skipped build; do not install a
toolchain or substitute another board as part of routine sync. Do not connect to hardware, flash or run RF tests
without an explicit request. Preserve the existing submodule and proprietary-material rules in AGENTS.md.

Report the resulting main commit or uncommitted changes, which sources advanced, any conflicts resolved, the push
result and only the validation performed or skipped. Keep routine updates brief.
