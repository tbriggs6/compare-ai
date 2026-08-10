# Task 3 — Transactional Anonymized Branch Creation

## Preconditions

- Repository checkout and `HEAD` were `original` at
  `1ca4963b885c51c1cae050012f143ef8f2e3d5f9`, equal to
  `origin/original`.
- The manifest baseline and all six `origin/{a,b}-{zephyr,fix-bugs,unit-tests}`
  refs matched their recorded commit IDs.
- The index and tracked worktree were clean. The only untracked paths were
  approved Task 1/2 artifacts and sanitizer files; all six target refs were
  absent.

## Allowlist TDD

The exact generated paths `analysis/anonymization-dry-run.json`,
`analysis/anonymization-apply.json`, and this report required allowlisting.
`GitPlumbingTests.test_known_generated_untracked_paths_are_allowed` first
failed with those exact rejected paths. After adding only those exact paths to
`ALLOWED_UNTRACKED`, it passed. No directory allowlist was added.

## Commands and results

```sh
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -p 'test_anonymize_branches.py' -v
```

Passed: 35 tests before apply; it was rerun after the focused allowlist change
and again passed all 35 tests.

```sh
PYTHONDONTWRITEBYTECODE=1 python3 tools/anonymize_branches.py --repo . --manifest analysis/anonymization-manifest.json > analysis/anonymization-dry-run.json
PYTHONDONTWRITEBYTECODE=1 python3 tools/anonymize_branches.py --repo . --manifest analysis/anonymization-manifest.json --apply > analysis/anonymization-apply.json
```

The dry run completed before apply. Apply completed once through the
sanitizer's `git update-ref --stdin` transaction.

## Created refs

| Target ref | Commit | Sanitized tree |
| --- | --- | --- |
| `anonymized/a-zephyr` | `465c89401d355347cb0d337b41078ac6cf05d10b` | `5ac4fbd92760853cb78cfe0baf5d81b9f889ceb9` |
| `anonymized/b-zephyr` | `ad695c4cb98a14139c79e6854085e560724269ec` | `c23291fa1534b23cced326786ce25990049cfe0a` |
| `anonymized/a-fix-bugs` | `7c3ec5cece2cf576959be805e78ab5a7014496cf` | `96df18dab529fc340b038ec57c0e4fab8d2d23bf` |
| `anonymized/b-fix-bugs` | `d1d5f6ccff2ab787720c6a5c9829dc50eb9330ec` | `722f40750c2d841ea84bde4e316c54d9c1370730` |
| `anonymized/a-unit-tests` | `bc2566470d3fad2838e6ad763f41058cbfea45d4` | `8bc48a1710067ca1c69bc0fd6a7fb2411c883a15` |
| `anonymized/b-unit-tests` | `342f05295acdafeaa066bcb4853947fb547f6b49` | `2dcb67b4fd9f50cb23e13854375641463f8847fe` |

## Verification

Each target is a real local `refs/heads/anonymized/*` branch with exactly one
commit parented directly by `origin/original`. Every commit has author and
committer `Anonymous <anonymous@example.invalid>`, timestamp
`2000-01-01T00:00:00Z`, and pair-matched neutral subjects. Each actual tree
equals both its fresh dry-run sanitized tree and the corresponding manifest
`target_tree_id`.

The before/after ref snapshot showed exactly the six target refs added; source
refs, `origin/original`, checkout (`original`), `HEAD`, index, and tracked
worktree state remained unchanged. No project branch builds or tests were run,
and nothing was pushed or normally committed.
