# Zephyr Migration - Git Workflow

This document describes the branch strategy and workflow for migrating the project from Contiki-NG to Zephyr OS.

## Branch Strategy

### Main Branches

| Branch | Purpose | Parent | Merged Into |
|--------|---------|--------|-------------|
| `master` | Production, Contiki-NG baseline | - | release |
| `develop` | Integration branch for Zephyr | master | release, feature branches |
| `zephyr-migration` | Main Zephyr work | master | master (final merge) |

### Feature Branches (off `develop`)

| Branch | Phase | Status |
|--------|-------|--------|
| `zephyr-foundation` | Phase 1 | IN PROGRESS |
| `zephyr-core-modules` | Phase 2 | Pending |
| `zephyr-sensors` | Phase 3 | Pending |
| `zephyr-networking` | Phase 4 | Pending |
| `zephyr-testing` | Phase 5 | Pending |

### Hotfix Branches (off `master`)

For critical bugs in production Contiki-NG firmware:
- Branch: `hotfix/issue-xxx`
- Merge to: `master` + `develop`

---

## Current Status

```
master ──────────────────────────────────[fix-bugs]──[unit-tests]
                     \
                      └─ develop ──────── [zephyr-migration]
                                              \
                                               └─ [zephyr-foundation] (CURRENT)
```

### Existing Branches

1. **master** - Current production baseline
2. **fix-bugs** - Contiki-NG critical fixes (P0/P1 issues)
3. **unit-tests** - Sensor driver unit test suite
4. **develop** - (Create for Zephyr integration)

---

## Workflow for Zephyr Migration

### Setup (One Time)

```bash
# 1. Create develop branch from master
git checkout master
git pull origin master
git checkout -b develop
git push -u origin develop

# 2. Create zephyr-migration branch
git checkout -b zephyr-migration
git push -u origin zephyr-migration

# 3. Create Phase 1 feature branch
git checkout -b zephyr-foundation
git push -u origin zephyr-foundation
```

### Daily Work (Repeating)

```bash
# 1. Start day - pull latest
git checkout zephyr-foundation
git pull origin zephyr-foundation

# 2. Make changes to source files
# ... edit src/main.c, prj.conf, etc ...

# 3. Commit to feature branch
git add -A
git commit -m "feat: implement sensor thread structure

- Add thread priority constants
- Create thread entry points
- Initialize inter-thread communication

Relates to: Phase 1, Threading"

# 4. Push to origin
git push origin zephyr-foundation

# 5. Create PR for code review (when feature complete)
# github.com/project/pulls → New Pull Request
# From: zephyr-foundation → To: develop
```

### Phase Completion (When Ready to Merge)

```bash
# 1. Ensure all tests pass
west build -t test

# 2. Create Pull Request (if not already done)
# Review URL: github.com/project/pulls/PR_NUMBER

# 3. Once approved, merge to develop
git checkout develop
git pull origin develop
git merge --no-ff zephyr-foundation -m "Merge zephyr-foundation (Phase 1)"
git push origin develop

# 4. Create next phase branch off develop
git checkout -b zephyr-core-modules
git push -u origin zephyr-core-modules

# 5. Continue work on Phase 2
```

### Final Merge to Master (After Phase 5)

```bash
# 1. Ensure develop is fully tested
git checkout develop
git pull origin develop

# 2. Create release branch
git checkout -b release/zephyr-v1.0
git push -u origin release/zephyr-v1.0

# 3. Fix any final issues in release branch

# 4. Tag the release
git tag -a v1.0-zephyr -m "Zephyr OS migration complete"
git push origin v1.0-zephyr

# 5. Merge release back to master
git checkout master
git pull origin master
git merge --no-ff release/zephyr-v1.0 -m "Release: Zephyr OS v1.0"
git push origin master

# 6. Keep develop updated
git checkout develop
git merge --no-ff release/zephyr-v1.0
git push origin develop
```

---

## Commit Message Format

Follow conventional commits for clarity:

```
type(area): subject line (50 chars max)

Detailed explanation (72 char wrap). Describe:
- What changed and why
- Any breaking changes
- Related issues/PRs

Relates to: Phase X, Component Name
Fixes: #123
```

### Types
- `feat` - New feature
- `fix` - Bug fix
- `refactor` - Code restructuring
- `test` - Test updates
- `docs` - Documentation
- `chore` - Build, dependencies
- `perf` - Performance improvements

### Examples

```bash
git commit -m "feat(sensors): add MS5637 driver port to Zephyr

Port pressure sensor driver from Contiki-NG to Zephyr using native
I2C API. Simplifies initialization and improves error handling.

Relates to: Phase 3, Sensor Drivers"

git commit -m "fix(network): handle IPv6 address parsing

Previously ignored zone ID in link-local addresses. Now correctly
strips zone ID before converting to binary format.

Fixes: #42"

git commit -m "docs: update migration guide Phase 1

Add quick start instructions and troubleshooting section.

Relates to: Phase 1"
```

---

## Pull Request Process

### Creating a PR

1. **Push feature branch**
   ```bash
   git push origin zephyr-foundation
   ```

2. **Go to GitHub**
   - Click "Create Pull Request"
   - From: `zephyr-foundation` → To: `develop`

3. **Fill PR Template:**
   ```markdown
   ## Phase X: [Feature Name]
   
   **Description**
   Brief summary of what this implements.
   
   **Changes**
   - Bullet point 1
   - Bullet point 2
   
   **Testing**
   - How was this tested?
   - Any known issues?
   
   **Checklist**
   - [ ] Code builds
   - [ ] Tests pass
   - [ ] Follows code style
   - [ ] Documentation updated
   ```

### Review Checklist

As reviewer, check:
- [ ] Code compiles without warnings
- [ ] All tests pass
- [ ] Follows project style guide
- [ ] No security issues
- [ ] Documentation is clear
- [ ] Commit messages are descriptive

---

## Tags and Releases

### Version Format: `v1.0-zephyr-phase-N`

```bash
# After completing Phase 1
git tag -a v1.0-zephyr-phase-1 \
  -m "Zephyr foundation: Build system, threads, device types"

git tag -a v1.0-zephyr-phase-2 \
  -m "Zephyr core modules: Config, storage, echo, command services"

git tag -a v1.0-zephyr-phase-3 \
  -m "Zephyr sensors: All drivers ported and tested"

git tag -a v1.0-zephyr-phase-4 \
  -m "Zephyr networking: 6LoWPAN, RPL, mesh formed"

git tag -a v1.0-zephyr-final \
  -m "Zephyr migration complete: All phases integrated"

# Push tags
git push origin v1.0-zephyr-phase-1
```

---

## Keeping Branches in Sync

As development progresses, keep Zephyr branches in sync with master:

```bash
# If critical fixes needed in master
git checkout master
git pull origin master

# Publish to develop
git checkout develop
git merge master
git push origin develop

# Rebase feature branches (optional, cleaner history)
git checkout zephyr-foundation
git rebase develop
git push origin zephyr-foundation -f  # Force push (caution!)
```

---

## Common Workflows

### "I want to see my changes on the test device"

```bash
# Commit to your feature branch
git add -A
git commit -m "feat: add LED blink test"

# Push to branch
git push origin zephyr-foundation

# Build and flash (from project root)
west build -p auto
west flash

# Monitor
minicom -D /dev/ttyUSB0 -b 115200
```

### "I need to switch to master for a hotfix"

```bash
# Stash current work
git stash

# Switch and hotfix
git checkout master
git checkout -b hotfix/critical-issue
# ... fix ...
git commit -m "fix: critical timing issue"
git push origin hotfix/critical-issue

# Back to feature branch
git checkout zephyr-foundation
git stash pop
```

### "I want to review changes in another's branch"

```bash
# Fetch and check out
git fetch origin
git checkout zephyr-foundation  # Switch to branch

# See what changed
git log master..zephyr-foundation --oneline

# See detailed diff
git diff master...zephyr-foundation
```

---

## Disaster Recovery

### "I accidentally deleted a file"

```bash
git status  # See deleted file
git restore path/to/file
```

### "I committed to wrong branch"

```bash
# Create the right branch with those commits
git checkout correct-branch
git reset --soft HEAD~1  # Undo last commit, keep changes
# or just cherry-pick:
git checkout -b new-branch commit-hash
```

### "I want to undo the last commit"

```bash
# Keep changes locally
git reset --soft HEAD~1

# Discard changes entirely
git reset --hard HEAD~1
```

### "I need to combine commits"

```bash
# Interactive rebase (last 3 commits)
git rebase -i HEAD~3
# In editor: change "pick" to "squash" for commits to combine
```

---

## Tips

1. **Always pull before pushing**
   ```bash
   git pull origin zephyr-foundation
   # ... resolve conflicts if any ...
   git push origin zephyr-foundation
   ```

2. **Keep commits small and logical**
   - One feature per commit
   - Easy to review and revert if needed

3. **Use meaningful branch names**
   - `zephyr-foundation` (clear purpose)
   - NOT `zephyr-tmp`, `wip`, `test-branch`

4. **Check status before committing**
   ```bash
   git status          # See all changes
   git diff            # See content changes
   git add -p          # Interactively stage changes
   ```

5. **Test before pushing**
   ```bash
   west build          # Ensure it compiles
   west build -t test  # Run tests
   ```

---

## Reference Commands

```bash
# Status and comparison
git status                           # Current branch status
git log --oneline -10               # Last 10 commits
git diff develop                    # Compare to develop
git log develop..zephyr-foundation  # Commits not in develop

# Branches
git branch -a                       # List all branches
git branch -d zephyr-foundation     # Delete (if merged)
git checkout -b new-branch          # Create + checkout

# Stashing
git stash                           # Save work temporarily
git stash list                      # See stashed changes
git stash pop                       # Restore stashed work

# Updates
git fetch origin                    # Fetch from GitHub
git pull origin branch-name         # Fetch + merge
git rebase origin/branch-name       # Rebase on latest

# Tags
git tag -a v1.0 -m "message"       # Create tag
git push origin v1.0                # Push tag
git tag -l                          # List tags

# Cleaning
git clean -fd                       # Remove untracked files
git reset --hard HEAD               # Discard all changes
```

---

## Phase Merge Timeline

| Phase | Duration | Start | End | Merge to Develop |
|-------|----------|-------|-----|------------------|
| 1: Foundation | 2 weeks | w/c Feb 10 | w/c Feb 24 | ~Feb 25 |
| 2: Core Modules | 2 weeks | w/c Feb 24 | w/c Mar 10 | ~Mar 11 |
| 3: Sensors | 2 weeks | w/c Mar 10 | w/c Mar 24 | ~Mar 25 |
| 4: Networking | 2 weeks | w/c Mar 24 | w/c Apr 7 | ~Apr 8 |
| 5: Testing | 2 weeks | w/c Apr 7 | w/c Apr 21 | ~Apr 22 |
| **Final Merge** | 1 week | w/c Apr 22 | w/c Apr 29 | **~Apr 29** |

---

**Version:** 1.0  
**Status:** Ready for Phase 1  
**Last Updated:** February 10, 2026
