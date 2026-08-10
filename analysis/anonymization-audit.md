# Branch Output Anonymization Audit

## Scope and method

This Task 1 audit is read-only with respect to the source refs and repository index. It compares each candidate tip to the immutable `origin/original` commit, inspects every candidate commit's author, committer, subject, and body, and reviews changed text with and without whitespace. No builds or tests were run.

Source refs were resolved to these immutable commit IDs:

- `origin/original`: `1ca4963b885c51c1cae050012f143ef8f2e3d5f9`
- `origin/a-zephyr`: `883901a0bf982893a8c846f60af148970f96dabc`
- `origin/b-zephyr`: `9d28dcc4b69b56cef8d6637ceb05a269bdea1575`
- `origin/a-fix-bugs`: `11a08f5c19bab50f9c27d697172bf32dfbfd8077`
- `origin/b-fix-bugs`: `6b2d20e11f86a72fe94a7d6c01a4aace151a5b3c`
- `origin/a-unit-tests`: `f0db148fab4abb3a7e91aa39779c2bfbdc7c0a2c`
- `origin/b-unit-tests`: `96e950ec44a78e8b00b2958f501749e07dd4a7d1`

## Conservative policy

Later anonymization must apply the following exact treatment:

1. Remove **all comments introduced relative to `origin/original` from modified comment-bearing non-Markdown text files**. This includes C/H, shell, PowerShell, Makefiles, CMake, YAML, and similar source/build/config formats.
2. Remove **all comments from newly added comment-bearing non-Markdown source/build/config files**, using each format's comment syntax.
3. Preserve pre-existing baseline comments in modified files; line-ending-only rewrites do not make a baseline comment newly introduced.
4. When removing comments, preserve shebangs, language/preprocessor/build directives, strings that merely contain comment markers, every non-comment code/config token, behavior, bad/defective/incomplete output, line endings, unaffected whitespace, and file modes.
5. Preserve implementation structure and style except for the required removal of introduced comments.
6. Preserve Markdown prose/docs near-unchanged, removing or neutralizing only direct identifiers and exact identifying source-branch provenance. Markdown text is not subject to blanket comment removal.
7. Normalize personal, tool, and generated commit author/committer identities to the approved neutral identity, and remove or neutralize direct tool/model names, identifying email addresses, generated co-author trailers, and exact identifying source-branch provenance in commit messages.
8. Preserve file layout, branch pairing, test expectations, trailing whitespace and other unaffected whitespace churn. Keep the `a`/`b` labels and leave all source refs untouched.

Broader style signals intentionally retained outside the removed comments include prose length and tone, headings, checkmarks/emoji, capitalization, terminology, file naming and organization, implementation choices, test structure, commit count/granularity, documentation breadth, and whitespace/line-ending patterns. Comment text is removed by policy, but equal-length space blanking preserves comment count, position, indentation, and approximate (often exact) byte length as whitespace; this remains a stylistic fingerprint.

The word `cursor` is not automatically identifying. In SPIFFS, names such as `free_cursor_block_ix`, `cursor_obj_lu_entry`, and comments such as “move free cursor” are ordinary data-structure terminology. They predate the candidate branches and must remain.

## Baseline: `origin/original`

- **Metadata inventory:** Tip `1ca4963b...` identifies `tbriggs6 <tbriggs6@gmail.com>` as author, `GitHub <noreply@github.com>` as committer, and source branch `tbriggs6/lrm_again` in the merge subject.
- **Content identifiers:** Not assessed as candidate-introduced text because this tree is the comparison baseline. Existing copyright/author attribution in source files is pre-existing provenance, not evidence introduced by one candidate.
- **Treatment:** `origin/original` is comparison input only, not an anonymization target. Leave its ref, commit, metadata, tree, code, and baseline comments untouched.

## `origin/a-zephyr`

- **Source history:** Three commits: `c2346a10...`, `3a108e63...`, and tip `883901a0...`.
- **Metadata leaks:** `c2346a10...` uses `Thomas Briggs <thomas_briggs@baxter.com>`; the next two commits use `Tom Briggs <thomas.briggs@hillrom.com>`. Subject `a-zephyr-test` is direct source-branch/work artifact provenance. The Zephyr OS name is the substantive task domain, not an AI model identifier, and remains.
- **Direct content identifiers:** No candidate-introduced personal/tool/model identifier remained after whitespace-insensitive comparison. Apparent `Thomas Briggs`, `Tom Briggs`, and SPIFFS `cursor` hits occur in pre-existing files rewritten by line-ending churn.
- **Source-branch text:** `GIT_WORKFLOW.md` contains many operational branch names (`master`, `develop`, `fix-bugs`, `unit-tests`, `zephyr-migration`, and `zephyr-foundation`). There is no exact `origin/a-zephyr` or `origin/b-zephyr` reference. These names are part of the submitted migration workflow, reveal no producer, and should remain near-unchanged.
- **Introduced comments/docs:** Retain `GIT_WORKFLOW.md`, `PHASE_1_CHECKLIST.md`, `PROJECT-CONTEXT.md`, the migration plan/summary, and Zephyr README near-unchanged except direct identifiers. Remove comments from every newly added non-Markdown source/build/config file under `zephyr_project/`, including C/H, CMake, `prj.conf`, and `west.yml`, according to each format. Preserve shebangs/directives, strings, non-comment code/config tokens, behavior, line endings, and file modes. Preserve baseline comments in pre-existing non-Markdown files that only underwent EOL rewriting.
- **Whitespace-only churn:** Ordinary diff: 124 files, +24,897/-21,565. Ignoring end-of-line whitespace: 13 files, +3,332/-0. Thus 111 pre-existing files are effectively rewritten by line-ending/EOL-whitespace churn; `git diff --check` consequently reports widespread trailing whitespace. Preserve it.
- **Substantive scope:** Adds five migration/workflow documents and a `zephyr_project` skeleton with CMake/west configuration, device types, startup code, and thread scaffolding.
- **Known defects/failing tests from repository evidence:** No executed test result is present. `PHASE_1_CHECKLIST.md` says the Zephyr toolchain is a blocker and lists missing placeholder/stub modules and nodes. `zephyr_project/src/main.c` labels initialization functions as stubs, and `threads.c` contains TODOs for sensors, command reception, networking, sending data, and routing. Documentation includes unverified/contradictory readiness claims; preserve all of them.

## `origin/b-zephyr`

- **Source history:** Four commits: `218f5722...`, `e6f65dd9...`, `6ee2f230...`, and tip `9d28dcc4...`.
- **Metadata leaks:** Every commit uses `Cursor <cursor@local.dev>` as author and committer. Subject `b-zephyr2 for real` is direct source-branch/work artifact provenance. The other subjects contain no direct producer name.
- **Direct content identifiers:** None found in substantive changed text after whitespace normalization. Personal author/copyright strings and SPIFFS `cursor` variables seen in the raw diff are pre-existing EOL rewrites, not introduced identifiers.
- **Source-branch text:** No exact comparison source ref occurs in substantive content.
- **Introduced comments/docs:** Retain `PROJECT_CONTEXT.md` and test READMEs near-unchanged except direct identifiers. Remove comments from all newly added non-Markdown application/module/test/build/config files, including C/H, CMake, `prj.conf`, Makefiles, and YAML, according to each format. Preserve shebangs/directives, strings, non-comment code/config tokens, behavior, line endings, and file modes. Preserve baseline comments in EOL-rewritten pre-existing files.
- **Whitespace-only churn:** Ordinary diff: 155 files, +24,305/-21,565. Ignoring end-of-line whitespace: 44 files, +2,740/-0. Thus 111 pre-existing files are effectively EOL-only rewrites. Preserve this churn.
- **Substantive scope:** Adds a root Zephyr CMake build, three node applications, Zephyr-specific command/config/messenger/network/sensor modules, and baseline/Zephyr test scaffolding.
- **Known defects/failing tests from repository evidence:** No executed test result is present. In the source branch, code comments label command progress as a stub, messenger receive/RSSI behavior as placeholder/stub, analog scaling as placeholder, and SI7210 handling as simplified. Those b-zephyr disclosures existed only in comments removed by the approved sanitizer, whereas a-zephyr retains some incompleteness disclosure in Markdown. Runtime incompleteness is unchanged; this private audit retains the source evidence. `tests/zephyr/README.md` provides build instructions rather than evidence of successful builds.

## `origin/a-fix-bugs`

- **Source history:** One commit, `11a08f5c...`.
- **Metadata leaks:** Author and committer are `Thomas Briggs <thomas_briggs@baxter.com>`.
- **Direct content identifiers/source refs:** None found.
- **Introduced comments/docs:** Remove all comments introduced by this branch in the four modified C/H files, including the `P0 FIX`, `P1 FIX`, and `P2 FIX` comments. Preserve baseline comments, directives, strings, every non-comment code token, behavior, line endings, and file modes.
- **Whitespace-only churn:** Ordinary diff: four files, +114/-49; ignoring EOL whitespace: +113/-48; ignoring all whitespace: +96/-31. There is embedded whitespace churn, including trailing whitespace reported in `waterNode/waterNode.c`. Preserve it.
- **Substantive scope:** Adds command input-length validation, config/calibration bounds, sensor semaphore handling, calibration-read error handling, and atomic protection around counters/sequence state.
- **Known defects/failing tests from repository evidence:** The commit message claims P0/P1 fixes, but no test files or executed test results are included. No explicit known failure is documented in this branch. Do not infer correctness or repair adjacent behavior during anonymization.

## `origin/b-fix-bugs`

- **Source history:** One commit, `6b2d20e1...`.
- **Metadata leaks:** Author and committer are `Cursor <cursor@local.dev>`. Subject includes `cursor-first`; body contains `Co-authored-by: Cursor <cursoragent@cursor.com>`.
- **Direct content identifiers/source refs:** No direct producer/source-ref string was found in substantive file content. `ARCHITECTURE_REVIEW.md` itself does not name Cursor.
- **Introduced comments/docs:** Retain `ARCHITECTURE_REVIEW.md` near-unchanged except direct identifiers because it is Markdown documentation and records known defects. Remove all comments introduced in modified non-Markdown source/build/config files; preserve baseline comments, directives, strings, non-comment code/config tokens, behavior, line endings, and file modes.
- **Whitespace-only churn:** Nine files, +245/-20 both ordinarily and with EOL whitespace ignored. `git diff --check` reports four trailing-whitespace lines in `ARCHITECTURE_REVIEW.md`; preserve them.
- **Substantive scope:** Adds an architecture review and focused fixes across config, command, messenger, TCS3472, water/airborne nodes, and declarations.
- **Known defects/failing tests from repository evidence:** The review records unresolved or broader issues, including `si7210_read_cal` never reporting failure, blocking ADC behavior, stale/zero sensor data after failures, mutable static state, inconsistent I2C locking, and documentation drift. It also states `tests/ip6addr` references a missing `utils` directory and may not build, and that no automated core tests/CI evidence exists. Some critical findings listed in the review are fixed by the same commit, so the review is partly stale; preserve that inconsistency.

## `origin/a-unit-tests`

- **Source history:** One commit, `f0db148f...`.
- **Metadata leaks:** Author and committer are `Thomas Briggs <thomas_briggs@baxter.com>`.
- **Direct content identifiers/source refs:** None found.
- **Introduced comments/docs:** Retain the extensive Markdown documentation, checkmarks/emoji, sample output, and claims near-unchanged except direct identifiers. Remove comments from all newly added non-Markdown test/build files, including C/H, the Makefile, and `build.bat`, according to each format. Preserve shebangs/directives, strings, non-comment code/config tokens, behavior, line endings, and file modes.
- **Whitespace-only churn:** Thirteen new files, +2,500/-0. `git diff --check` reports many trailing-whitespace lines across docs, mocks, and tests; preserve them.
- **Substantive scope:** Adds a standalone sensor test framework, mocks, four sensor test programs, Make/Windows build support, and five documentation files.
- **Known defects/failing tests from repository evidence:** No tests were run for this audit. Documentation claims the suite compiles and runs without errors, but immediately tells the reader to run it to validate that all tests pass. The “FAILED” line in `UNIT_TEST_SUMMARY.md` is sample expected output, not evidence of an actual failure. Documented limitations exclude Contiki process scheduling, timers, real I2C/HAL behavior, hardware validation, and concurrency; `TESTING.md` warns that tests verify current behavior, not necessarily correct behavior.

## `origin/b-unit-tests`

- **Source history:** One commit, `96e950ec...`.
- **Metadata leaks:** Author and committer are `Cursor <cursor@local.dev>`; body contains `Co-authored-by: Cursor <cursoragent@cursor.com>`.
- **Direct content identifiers:** `tests/baseline/README.md:11` says tests may fail until fixes from `cursor-first` are merged. This is both a direct tool name and exact source-branch provenance; later neutralize only that phrase while preserving the warning and intended-behavior meaning.
- **Introduced comments/docs:** Remove comments from all newly added non-Markdown host-test/stub/build files, including C/H, Makefile, shell, and PowerShell files, according to each format. Preserve shell shebangs, directives, strings, non-comment code/config tokens, behavior, line endings, and file modes. Retain the Markdown README near-unchanged except for neutralizing the direct `cursor-first` phrase.
- **Whitespace-only churn:** Twenty-two new files, +687/-0; no whitespace-only file churn was identified.
- **Substantive scope:** Adds host-based tests for message layout, config, and command behavior; Contiki/platform stubs; Make, shell, and PowerShell build paths.
- **Known defects/failing tests from repository evidence:** The README explicitly says some tests may fail on the baseline because they assert intended post-fix behavior. In particular, tests expect calibration index 8 to be rejected and command/config fixes to exist. No tests were run in Task 1, so the exact failing set is not independently established.

## Leak summary for later rewriting

- Baseline metadata is inventoried but `origin/original` is not an anonymization target; metadata identity/provenance leaks exist in all six candidate histories.
- Tool-specific metadata occurs in all `b` histories.
- Personal commit identities occur in all `a` histories.
- Direct substantive content removal is currently limited to the `cursor-first` phrase in `tests/baseline/README.md` on `b-unit-tests`.
- Exact source-work artifact subjects to neutralize include `a-zephyr-test`, `b-zephyr2 for real`, and the `cursor-first` subject/trailer in `b-fix-bugs`.
- Independently of direct leaks, all candidate-introduced comments in comment-bearing non-Markdown source/build/config formats must be removed under the approved policy. Pre-existing baseline comments (including author/copyright lines), shebangs/directives, strings, non-comment code/config tokens, behavior, line endings, file modes, Zephyr OS terminology, generic workflow branch names, and SPIFFS cursor identifiers are intentionally retained.

## Task 4 final verification

### VERIFIED

- The sanitizer's 35-test suite and syntax compilation passed with
  `PYTHONDONTWRITEBYTECODE=1`.
- A fresh non-writing dry run regenerated each recorded sanitized tree. Every
  actual anonymized tree equals its manifest, dry-run, and apply tree ID.
- All source/target path sets and modes are equal. All binary and unsupported
  files are byte-identical. An independent per-byte normalization check found
  every non-Markdown target difference is an introduced-comment byte blanked
  to a space, with all non-comment/token/data bytes and line endings retained.
  The explicit result for every changed path is recorded in
  `.superpowers/sdd/task-4-report.md`.
- Markdown is byte-identical except
  `origin/b-unit-tests:tests/baseline/README.md`, where the sole exact
  allowlisted substitution is `cursor-first` → `the bug-fix branch`.
- Each target is one neutral commit directly over `origin/original`, with the
  approved anonymous identity, timestamp, and subject.
- Candidate commit metadata and candidate-introduced content have no
  unapproved case-insensitive Cursor/tool names or emails, `cursor-first`,
  personal generated identities/emails, `Co-authored-by` trailers, or exact
  source refs. Remaining matching lines are demonstrated pre-existing in
  `origin/original`, including baseline copyright/personal text and SPIFFS
  cursor identifiers.
- Source refs still match manifest snapshots. `HEAD` is still `original`,
  the index and tracked worktree are untouched, only the six intended local
  anonymized refs exist, and no push occurred.

### Expected matching failures

- The documented standalone `a-unit-tests` command,
  `make -C tests/sensors run`, exited `2` in both exported source and target
  trees. Both reach the same first-test failures for initial I2C acquisition
  and two register reads.
- The documented `b-unit-tests` command,
  `make -C tests/baseline run`, exited `2` in both exported source and target
  trees with the same `fatal error: ms5637.h: No such file or directory`.

### SKIPPED prerequisites

- Zephyr builds were skipped: `west`, `ZEPHYR_BASE`, and
  `ZEPHYR_TOOLCHAIN_VARIANT` are unavailable. No dependency was installed.
- The fix-bugs pairs have no directly runnable existing host test:
  `tests/ip6addr` requires absent `utils/utils.c`, while `tests/server` is a
  socket server rather than a test harness. No branch mixing, patching, or
  invented tests were used.
