# Task 4 — Final Verification

## Verdict

`DONE` — identity sanitation and tree-fidelity checks passed. The differential
project checks exposed matching source/target failures only; no failure was
patched or otherwise changed.

## Sanitizer

```sh
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -p 'test_anonymize_branches.py' -v
PYTHONDONTWRITEBYTECODE=1 python3 -c "compile(open('tools/anonymize_branches.py', 'rb').read(), 'tools/anonymize_branches.py', 'exec')"
```

Both commands exited `0`; the suite ran 35 tests. A fresh non-writing
`--overwrite` dry run regenerated all six recorded sanitized tree IDs without
updating target refs.

## Fidelity and metadata

- Every source/target pair has the identical recursive path set and file modes.
- Every unmodified, binary, and unsupported blob is byte-identical.
- An independent byte-level normalization check inspected all 74 modified paths:
  every non-Markdown change is only a non-newline source byte replaced with a
  space, preserving all other token/data bytes and line endings. The one
  Markdown exception is exactly
  `tests/baseline/README.md` on `b-unit-tests`,
  `cursor-first` → `the bug-fix branch`.
- Actual target trees match the manifest, recorded dry run, recorded apply, and
  fresh dry run:
  `5ac4fbd92760853cb78cfe0baf5d81b9f889ceb9`,
  `c23291fa1534b23cced326786ce25990049cfe0a`,
  `96df18dab529fc340b038ec57c0e4fab8d2d23bf`,
  `722f40750c2d841ea84bde4e316c54d9c1370730`,
  `8bc48a1710067ca1c69bc0fd6a7fb2411c883a15`, and
  `2dcb67b4fd9f50cb23e13854375641463f8847fe`.
- Each target is exactly one commit over `origin/original`, with parent
  `1ca4963b885c51c1cae050012f143ef8f2e3d5f9`, `Anonymous
  <anonymous@example.invalid>` author/committer metadata, fixed timestamp, and
  the manifest's neutral subject.

### Explicit allowlisted differences

All following non-Markdown paths are `ALLOWLISTED_INTRODUCED_COMMENT_BLANKS`;
all other paths are byte-identical.

```text
origin/a-zephyr: zephyr_project/CMakeLists.txt, zephyr_project/prj.conf, zephyr_project/src/device_types.h, zephyr_project/src/main.c, zephyr_project/src/threads.c, zephyr_project/src/threads.h, zephyr_project/west.yml
origin/b-zephyr: CMakeLists.txt, app/airborne_node/prj.conf, app/airborne_node/src/main.c, app/spinet_node/prj.conf, app/spinet_node/src/main.c, app/water_node/prj.conf, app/water_node/src/main.c, modules/command/CMakeLists.txt, modules/command/command_z.c, modules/command/command_z.h, modules/command/message_z.h, modules/config/CMakeLists.txt, modules/config/config_z.c, modules/config/config_z.h, modules/messenger/CMakeLists.txt, modules/messenger/messenger_z.c, modules/messenger/messenger_z.h, modules/net_echo/CMakeLists.txt, modules/net_echo/echo_z.c, modules/net_echo/echo_z.h, modules/sensors/CMakeLists.txt, modules/sensors/analog_z.c, modules/sensors/analog_z.h, modules/sensors/daylight_z.c, modules/sensors/daylight_z.h, modules/sensors/ms5637_z.c, modules/sensors/ms5637_z.h, modules/sensors/si7020_z.c, modules/sensors/si7020_z.h, modules/sensors/si7210_z.c, modules/sensors/si7210_z.h, modules/sensors/tcs3472_z.c, modules/sensors/tcs3472_z.h, modules/sensors/vaux_z.c, modules/sensors/vaux_z.h, tests/baseline/Makefile, tests/baseline/message_struct_test.c, tests/zephyr/build_apps/testcase.yaml
origin/a-fix-bugs: modules/command/command.c, modules/config/config.c, modules/sensors/sensors.h, waterNode/waterNode.c
origin/b-fix-bugs: waterNode/waterNode.c
origin/a-unit-tests: tests/sensors/Makefile, tests/sensors/build.bat, tests/sensors/sensor_mocks.h, tests/sensors/test_analog.c, tests/sensors/test_ms5637.c, tests/sensors/test_si7020.c, tests/sensors/test_si7210.c, tests/sensors/test_utils.h
origin/b-unit-tests: tests/baseline/Makefile, tests/baseline/build.ps1, tests/baseline/build.sh, tests/baseline/config_io_stub.c, tests/baseline/main.c, tests/baseline/messenger_stub.c, tests/baseline/stubs/compower_test.h, tests/baseline/stubs/contiki-lib.h, tests/baseline/stubs/contiki_net_test.h, tests/baseline/stubs/contiki_test.h, tests/baseline/stubs/log_test.h, tests/baseline/test_command.c, tests/baseline/test_config.c, tests/baseline/test_message_sensor.c, tests/baseline/test_runner.h
origin/b-unit-tests: tests/baseline/README.md — ALLOWLISTED_MARKDOWN_REPLACEMENT only
```

## Leak and ref safety

Case-insensitive metadata and candidate-introduced-content scans found no
unapproved Cursor/tool names or emails, `cursor-first`, personal generated
identities/emails, `Co-authored-by` trailers, or exact source refs. The 456
remaining matches are source-line matches proven pre-existing in
`origin/original` (including baseline personal copyright text and SPIFFS
cursor identifiers); target commit metadata is clean.

The final source snapshot matches the manifest: `HEAD` remains `original` at
`1ca4963b885c51c1cae050012f143ef8f2e3d5f9`; all seven `origin/*` commits
match their recorded IDs; the index and tracked worktree are untouched; and
the only local target refs are the six `anonymized/*` branches. No push,
checkout, worktree, branch change, commit, or source-tree modification was
performed.

## Differential exported-tree checks

Each tree was exported with `git archive` into a disposable `/tmp` directory,
built there, then removed.

- `a-unit-tests`: `make -C tests/sensors run` exited `2` for both source and
  target. Both built the same first test and reported the same three failed
  assertions: initial I2C acquisition and first/second register reads.
  This is an expected matching failure.
- `b-unit-tests`: `make -C tests/baseline run` exited `2` for both source and
  target. Both stop with `fatal error: ms5637.h: No such file or directory`.
  This is the documented expected matching include failure.
- Zephyr pairs: `cmake` and `ninja` exist, but `west`, `ZEPHYR_BASE`, and
  `ZEPHYR_TOOLCHAIN_VARIANT` are absent. Safe Zephyr builds were therefore
  `SKIPPED`; dependencies were not installed.
- Fix-bugs pairs: `tests/ip6addr` requires missing `utils/utils.c`; the only
  other fixture is a socket server rather than an existing host test. Existing
  direct host tests are therefore `SKIPPED` without mixing branches or
  inventing a test harness.

## Final checks

JSON validation and final ref/index/worktree safety checks were rerun after
the report artifacts were written. All verification artifacts remain
uncommitted and private; disposable exports and build outputs were removed.

## Reviewer finding follow-up: exact Task 4 allowlist

The report itself was initially absent from `ALLOWED_UNTRACKED`, so the real
final-artifact state would make a later sanitizer dry run reject the required
report. TDD evidence:

```sh
# RED: exit 1
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_anonymize_branches.py \
  GitPlumbingTests.test_known_generated_untracked_paths_are_allowed -v
# WorktreeSafetyError: ... .superpowers/sdd/task-4-report.md

# GREEN: exit 0
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_anonymize_branches.py \
  GitPlumbingTests.test_known_generated_untracked_paths_are_allowed -v
```

The focused test now creates the exact
`.superpowers/sdd/task-4-report.md` artifact and confirms the real
`ensure_safe_worktree` behavior. The minimal production change adds only that
exact path to `ALLOWED_UNTRACKED`; no directory allowance was introduced.

Post-fix verification: the full 35-test suite and syntax check passed, and
`PYTHONDONTWRITEBYTECODE=1 python3 tools/anonymize_branches.py --repo . \
--manifest analysis/anonymization-manifest.json --overwrite` completed as a
non-writing dry run with all six targets already present.

## Final-review follow-up

### Audit correction

`analysis/anonymization-audit.md` now states the precise residual fingerprint:
comment text is removed, but equal-length space blanking retains comment count,
position, indentation, and approximate or exact byte length as whitespace. It
also records that b-zephyr's source-only stub/placeholder/simplified disclosures
were removed with comments, while a-zephyr retains some incompleteness
disclosure in Markdown; runtime incompleteness was not changed.

### RED: parser constructs

Command:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_anonymize_branches.py SanitizerBytesTests.test_yaml_block_scalars_preserve_comment_looking_body_lines SanitizerBytesTests.test_toml_multiline_strings_preserve_hashes SanitizerBytesTests.test_shell_multiline_quoted_strings_preserve_comment_looking_lines SanitizerBytesTests.test_powershell_assigned_here_strings_are_preserved -v
```

Result: exit 1; all four tests failed. YAML block scalar content, TOML triple
strings, shell multiline quotes, and assigned PowerShell here-strings were
mistaken for comment-bearing text.

### GREEN: parser constructs

The same focused command exited 0 after adding scalar/string state handling and
separate TOML dispatch. A subsequent full run exposed three existing heredoc
regressions caused by a shared quote-state variable; renaming that temporary
delimiter variable restored the queued-heredoc behavior.

### GREEN: final verification

```sh
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -p 'test_anonymize_branches.py' -v
PYTHONDONTWRITEBYTECODE=1 python3 -c "compile(open('tools/anonymize_branches.py', 'rb').read(), 'tools/anonymize_branches.py', 'exec')"
PYTHONDONTWRITEBYTECODE=1 python3 tools/anonymize_branches.py --repo . --manifest analysis/anonymization-manifest.json --overwrite
```

Result: all 39 tests passed; syntax and non-writing overwrite dry run exited
0. The reconstructed tree IDs remained exactly
`5ac4fbd92760853cb78cfe0baf5d81b9f889ceb9`,
`c23291fa1534b23cced326786ce25990049cfe0a`,
`96df18dab529fc340b038ec57c0e4fab8d2d23bf`,
`722f40750c2d841ea84bde4e316c54d9c1370730`,
`8bc48a1710067ca1c69bc0fd6a7fb2411c883a15`, and
`2dcb67b4fd9f50cb23e13854375641463f8847fe`.
