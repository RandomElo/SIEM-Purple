---
name: tdd
description: SIEM-Purple's mandatory test-driven development method, with how to write the failing test first for each part of the repo (C backend, React/TypeScript frontend, Python lab, shell scripts, Docker images, compose files, lab containers and VMs). Use before writing or changing any production code, feature, fix, frontend component, script or container/VM configuration, and whenever the tdd-garde hook refuses an edit.
---

This project is developed only in TDD. Every element of behavior you add or change gets its test first: backend, frontend, scripts, lab, Dockerfiles, compose files, VMs. No exceptions for "small" changes. Two project hooks (`.claude/settings.json`) enforce it: `tdd-rappel.js` reminds the rule on each prompt, `tdd-garde.js` refuses production-code edits until a test has been written or run since the last prompt. Never bypass the hook (no `sed -i`, heredoc or `cp` on production code through Bash).

## The cycle, one element at a time

1. **Red.** Write one test for one behavior. Show it. Run it and show the failure output. It must fail for the expected reason (assertion on the missing behavior), not because of a typo, an import error or a missing fixture. If it passes immediately, the test is wrong or the behavior already exists: say so.
2. **Green.** Write the minimum production code to make that test pass. Run it, show it passing.
3. **Refactor.** Clean up code and test, run the whole relevant suite, show it green.
4. Next element. Do not write several features' worth of tests, then all the code.

For a bug: first a test that reproduces the bug (red), then the fix.
For a refactor with no behavior change: run the existing tests first (they must cover the code you touch; if not, add characterization tests first), then refactor.

Announce each step in one short French line (`🔴 Test`, `🟢 Code`, `🧹 Nettoyage`) so the developer can follow.

## How to test each part of the repo

Follow the root `CLAUDE.md` (naming, `make` commands, fixtures in `contracts/fixtures/`). If a part has no test setup yet, setting it up is the first step of the task (a new dependency is decided by the three developers).

- **C backend**: `tests/test_<file>.c` declared with `siem_add_test()`, run by `make test` (Unity, ASan/UBSan). Test public functions, error returns and edge cases (empty, NULL, too long). Use the fixtures, never another module's internals.
- **React / TypeScript frontend**: Vitest + Testing Library, `<File>.test.tsx` next to the file. Test what the user sees and does (`render`, `screen.getByRole`, `userEvent`), not implementation details. A component change, a new prop, a new state, a style that carries meaning (an alert colored by severity, a hidden element) gets a test: assert the role, text, attribute, class or visibility. Hooks with `renderHook`, API calls with mocked `fetch` on data shaped by `contracts/api.md`.
- **Python lab**: tests in `lab/tests/`, run by `lab/tests/run_tests.sh`. Pure functions directly, side effects with fakes (see `lab/tests/shimlib.py`).
- **Shell scripts**: run the script in a temp directory with stubbed commands on `PATH` (a fake `docker`, `ssh`, `nmap` that logs its arguments), assert exit code, output and the commands it issued.
- **Dockerfile / image**: a test that builds the image and runs a command in it to assert what the change brings (package present, user, exposed port, entrypoint behavior, permissions), like `lab/tests/test_attacker_image.py`. See it fail on the current image, then change the Dockerfile.
- **docker-compose / network / lab VMs and containers**: two levels. Offline: parse the compose file and assert services, networks (`internal: true`), volumes, healthchecks. Real: `lab/tests/integration_test.sh` deploys the targets, runs the attacks and checks ground truth and telemetry. Run it yourself when Docker is available; mocked tests alone never prove a container change.
- **Claude hooks** (`.claude/hooks/`): `node --test .claude/hooks/tests/*.test.js`.

## When something seems untestable

Do not skip the test silently. Say why in one line and propose the closest test (integration test, snapshot of the output, script that checks the result). Only the developer can waive TDD, by writing « sans tdd » in the prompt.

## Out of scope

Plain questions, documentation (`*.md`), data and config files without behavior (`package.json`, `*.config.ts`, CSS alone).

## Before declaring done

Run the full relevant suite plus `make lint` and show the result. List which tests cover which change in the final summary.
