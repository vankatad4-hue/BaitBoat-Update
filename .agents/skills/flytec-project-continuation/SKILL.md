---
name: flytec-project-continuation
description: Continue Flytec firmware and hardware work from the active branch, keeping requirements, evidence, and checkpoints consistent.
---

# Flytec Project Continuation

Use this skill when resuming or coordinating work across the Flytec Boat, Remote, Sonar, map, or PCB work.

## Start from the repository state

- Confirm the active branch is platformio-unified-r30h20, inspect working-tree changes and local/upstream divergence, then read the current files rather than relying on old chat summaries.
- Read docs/MASTER_PROJECT_SPECIFICATION.md, docs/CONTINUATION_CHECKPOINT_VER001.md, PROJECT_REVISION_AND_UPDATES.md, and the relevant subsystem checkpoint. For map work, also read docs/MAP_CONTINUATION_CHECKPOINT_VER001.md.
- Reconcile recent local and upstream commits before editing. Preserve user changes and never force-push.
- Distinguish current requirements, candidate designs, historical notes, CI evidence, and physical acceptance.

## Preserve project invariants

- Keep Boat VER014 and Remote VER028 unless the owner explicitly requests a release.
- Keep production radio workers and unapproved hardware paths disabled.
- Do not claim physical acceptance from host tests, target compilation, simulation, or UI status.
- Continue useful software work to the hardware boundary; record the exact evidence needed beyond that boundary.

## Close out work

- Update the existing continuation/revision documents rather than creating a milestone file for each increment.
- Record exact source SHA and exact CI run links/status; state clearly when no local build, test, flash, or hardware check was performed.
- Commit and push only after checking the diff and synchronizing with the current branch. Never report GitHub as synced until the remote branch confirms the pushed commit.