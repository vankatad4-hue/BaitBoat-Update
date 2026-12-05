---
name: flytec-firmware-ci
description: Build or inspect CI for Flytec Boat, Remote, and Sonar firmware when compile or regression evidence is requested.
---

# Flytec Firmware CI

Use for firmware host suites, PlatformIO builds, GitHub Actions review, or diagnosing a concrete build/check failure.

## Choose evidence that matches the request

- Do not run builds or tests unless the user asks for verification or the active task expressly requires them.
- Prefer GitHub Actions inspection for an exact commit when matching CI already exists. Confirm the full SHA and each workflow conclusion; a green run on a different commit is not exact-head evidence.
- For local PlatformIO, use the repository configuration and established D: package/cache location if available. Report disk/toolchain failures separately from source failures.
- Use no-flash build commands only. Never upload firmware as a side effect of compiling.
- Inspect job steps/logs for a failing check, make the smallest relevant fix, and verify only when requested or required by the task.

## Report precisely

Separate portable host tests, target compilation, package/inventory workflows, and physical acceptance. Host tests prove software contracts; compilation proves the selected build profile compiles; neither proves live RF, sensors, power switching, GPIO, display behavior, or hardware acceptance. Include exact commit and links where available. Do not mark a workflow passed while it is queued, running, or absent.