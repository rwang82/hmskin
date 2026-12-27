<!-- Thanks for the PR. Keep the checklist honest; delete what does not apply. -->

## What

<!-- One paragraph: what changes and why. Link the issue if there is one. -->

## How it was verified

- [ ] `build.cmd Release <platform>` ( or the configs this touches )
- [ ] `run_regression.cmd x64 Release` — headless gate, 0 failed
- [ ] `python tools\smoke_test.py` / `python tools\e2e_test.py` — if the demo or the manifest changed
- [ ] Docs updated ( README / doc / DESIGN.md ) when behaviour or the demo changed

## Screenshots

<!-- For any visual change: before / after, or the new chapter golden. -->

## Notes for the reviewer

<!-- Anything subtle: lifetime, DPI, backend-specific paths. -->
