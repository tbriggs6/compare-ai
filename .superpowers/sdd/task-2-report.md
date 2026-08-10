# Task 2 — Branch Output Anonymization Sanitizer

## Scope

Implemented `tools/anonymize_branches.py` and its stdlib `unittest` coverage in the
primary working tree. The sanitizer reads immutable commits with Git plumbing,
uses a temporary `GIT_INDEX_FILE` to construct tree objects, and does not check
out source refs or update target refs during dry-run.

## TDD evidence

### RED: missing sanitizer

Command:

```sh
python3 -m unittest discover -s tests -p 'test_anonymize_branches.py' -v
```

Result: exit 1; all 14 initial tests errored with the expected
`FileNotFoundError` for `tools/anonymize_branches.py`.

### GREEN: initial implementation

Command:

```sh
python3 -m unittest discover -s tests -p 'test_anonymize_branches.py' -v
```

Result: exit 0; 14 tests passed after correcting the test helper's binary-output
assertion (the implementation had already preserved the blob).

### RED: batch comments

Command:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -p 'test_anonymize_branches.py' -v
```

Result: exit 1; `test_batch_rem_comments_are_removed_while_directives_remain`
failed because `REM remove this` was retained.

### GREEN: batch comments

Command:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -p 'test_anonymize_branches.py' -v
```

Result: exit 0; 15 tests passed after adding `.bat`/`.cmd` `REM` and `::`
comment handling.

### RED: shell token preservation

Command:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -p 'test_anonymize_branches.py' -v
```

Result: exit 1; `test_shell_hash_inside_an_unquoted_word_is_not_a_comment`
failed because `version#literal` was mistakenly blanked.

### GREEN: final suite

Command:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -p 'test_anonymize_branches.py' -v
```

Result: exit 0; 16 tests passed. Coverage includes C line/block comments,
string/character literal markers, CRLF preservation, baseline multisets,
shell shebangs/hash strings and hash-in-word tokens, PowerShell block comments,
batch comments, Markdown allowlist replacement, binary and mode preservation,
manifest mismatch, clean-state enforcement, allowed generated untracked paths,
unknown untracked rejection, and target overwrite protection.

## Syntax check

Command:

```sh
python3 -m py_compile tools/anonymize_branches.py
```

Result: exit 0.

## Six-ref dry run

The first dry run correctly rejected the generated untracked
`tests/__pycache__/test_anonymize_branches.cpython-310.pyc`; it was deleted, and
subsequent commands use `PYTHONDONTWRITEBYTECODE=1`.

Command:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 tools/anonymize_branches.py --repo . --manifest analysis/anonymization-manifest.json
```

Result: exit 0. The manifest source commits matched all six immutable source
refs, all six target refs were absent, and no refs were created. Sanitized trees:

| Source ref | Sanitized tree |
| --- | --- |
| `origin/a-zephyr` | `5ac4fbd92760853cb78cfe0baf5d81b9f889ceb9` |
| `origin/b-zephyr` | `c23291fa1534b23cced326786ce25990049cfe0a` |
| `origin/a-fix-bugs` | `96df18dab529fc340b038ec57c0e4fab8d2d23bf` |
| `origin/b-fix-bugs` | `722f40750c2d841ea84bde4e316c54d9c1370730` |
| `origin/a-unit-tests` | `8bc48a1710067ca1c69bc0fd6a7fb2411c883a15` |
| `origin/b-unit-tests` | `2dcb67b4fd9f50cb23e13854375641463f8847fe` |

The only identifier replacement reported was
`tests/baseline/README.md`: `cursor-first` → `the bug-fix branch` for
`origin/b-unit-tests`.

## Self-review and limitations

- The default mode is dry-run. `--apply` is present for Task 3: it creates one
  neutral commit per candidate with `origin/original` as parent, the fixed
  anonymous identity/timestamp, pair-matched subjects, and explicit target-ref
  overwrite protection. It was not invoked.
- Comment removal replaces comment bytes with spaces while retaining CR/LF
  bytes; blobs containing NUL bytes pass through unchanged.
- No branch builds or project tests were run. No commits, checkouts, ref
  updates, or pushes were performed.

## Review-finding regression cycle

### RED: review regression suite

Command:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -p 'test_anonymize_branches.py' -v
```

Result: exit 1; 7 failures and 1 error exposed incorrect target namespace and
non-atomic apply behavior, broad generated-file allowlisting, and unsafe parsing
of YAML, shell heredocs, CMake bracket forms, and Make recipe tokens.

### GREEN: review fixes

Command:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -p 'test_anonymize_branches.py' -v
```

Result: exit 0; 28 tests passed after adding exact approved mappings,
`refs/heads/anonymized/*` target handling, strict generated-artifact allowlists,
format-aware scanners, strict Markdown source-ref eligibility, and transactional
apply support.

An intermediate PowerShell block-comment regression produced one expected
failure (`removed == 3`, expected `2`) while refining the multiline scanner.
The scanner now tracks a block starting at byte offset zero correctly.

### Apply transaction coverage

The temporary-repository tests prove that apply:

- preflights every target before writing a ref, leaving existing targets and all
  other target branches unchanged if one target exists;
- creates six local `refs/heads/anonymized/*` branches only after all neutral
  commits are built; and
- writes targets with one `git update-ref --stdin` transaction using the
  preflighted expected old object IDs.

The real repository was not run with `--apply`.

### Final Task 2 verification

Commands:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 -c "compile(open('tools/anonymize_branches.py', 'rb').read(), 'tools/anonymize_branches.py', 'exec')"
PYTHONDONTWRITEBYTECODE=1 python3 tools/anonymize_branches.py --repo . --manifest analysis/anonymization-manifest.json
```

Result: syntax compilation does not create bytecode, and the six-ref dry run
exited 0. It validated the exact approved mapping, reported all six targets
absent, and created no refs.

## Final parser review cycle

### RED: focused regressions

Command:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_anonymize_branches.py SanitizerBytesTests.test_shell_punctuation_heredoc_and_tab_stripped_terminator_are_preserved SanitizerBytesTests.test_shell_ambiguous_heredoc_preserves_comment_looking_content SanitizerBytesTests.test_make_non_recipe_hashes_are_comments_and_recipes_use_shell_rules SanitizerBytesTests.test_make_non_recipe_escaped_hash_remains_data SanitizerBytesTests.test_markdown_identifier_is_unchanged_without_a_source_ref -v
```

Result: exit 1; four expected failures showed punctuation/`<<-` heredocs and
ambiguous heredocs were not preserved, non-recipe Make `#` was not removed, and
`source_ref=None` incorrectly enabled the Markdown replacement. The escaped
Make-hash test already passed, confirming its existing behavior.

### GREEN: focused regressions

The same focused command exited 0: all five tests passed after accepting
quoted/unquoted shell-word delimiters, retaining ambiguous heredoc tails,
applying `<<-` tab stripping only when requested, distinguishing Make recipe
and non-recipe syntax, and requiring the exact Markdown source ref.

### GREEN: final verification

Commands:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -p 'test_anonymize_branches.py' -v
PYTHONDONTWRITEBYTECODE=1 python3 -c "compile(open('tools/anonymize_branches.py', 'rb').read(), 'tools/anonymize_branches.py', 'exec')"
PYTHONDONTWRITEBYTECODE=1 python3 tools/anonymize_branches.py --repo . --manifest analysis/anonymization-manifest.json
```

Result: all 32 tests passed; syntax validation and the six-ref dry run both
exited 0. The dry run reported all six local anonymized targets absent and did
not update refs.

## Critical parser-safety cycle

### RED: focused safety regressions

Command:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_anonymize_branches.py SanitizerBytesTests.test_shell_multiple_heredocs_preserve_all_bodies_in_order SanitizerBytesTests.test_powershell_block_markers_inside_strings_and_here_strings_are_literal -v
```

Result: exit 1; both expected failures showed the shell scanner dropped the
second heredoc body and the PowerShell scanner removed `<# #>` markers inside
quoted strings.

### GREEN: focused safety regressions

The same focused command exited 0: both tests passed after queueing all parsed
heredoc delimiters in lexical order and scanning PowerShell line/block markers
only outside quotes, escaped characters, and here-strings.

### GREEN: final verification

Commands:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -p 'test_anonymize_branches.py' -v
PYTHONDONTWRITEBYTECODE=1 python3 -c "compile(open('tools/anonymize_branches.py', 'rb').read(), 'tools/anonymize_branches.py', 'exec')"
PYTHONDONTWRITEBYTECODE=1 python3 tools/anonymize_branches.py --repo . --manifest analysis/anonymization-manifest.json
```

Result: all 34 tests passed; syntax validation and the six-ref dry run both
exited 0, with all target refs still absent.

## Hash-config dispatch coverage

### GREEN: focused extension coverage

Command:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 tests/test_anonymize_branches.py SanitizerBytesTests.test_hash_config_extensions_preserve_literals_and_remove_comments -v
```

Result: exit 0; the new test exercised actual `.conf`, `.cfg`, `.ini`, and
`.toml` paths. Each removed inline and full-line boundary-valid comments while
preserving quoted hashes and adjacent fragment/non-comment hashes. No dispatch
gap was revealed, so no production change or RED cycle was required.
