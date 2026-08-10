import importlib.util
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


REPO_ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = REPO_ROOT / "tools" / "anonymize_branches.py"


def load_sanitizer():
    spec = importlib.util.spec_from_file_location("anonymize_branches", MODULE_PATH)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


def git(repo, *args, input=None, env=None):
    completed = subprocess.run(
        ["git", "-C", str(repo), *args],
        input=input,
        capture_output=True,
        check=True,
        env=env,
    )
    return completed.stdout.decode().strip()


class SanitizerBytesTests(unittest.TestCase):
    def setUp(self):
        self.sanitizer = load_sanitizer()

    def sanitize(self, path, candidate, baseline=b"", source_ref=None):
        return self.sanitizer.sanitize_bytes(path, candidate, baseline, source_ref)

    def test_c_line_and_block_comments_are_blank_with_tokens_intact(self):
        candidate = b'int value = 1; // introduced\r\n/* introduced block */\r\nchar c = \'/\';\r\n'
        result, removed, replacements = self.sanitize("module.c", candidate)
        self.assertEqual(
            result,
            b"int value = 1;              \r\n                      \r\nchar c = '/';\r\n",
        )
        self.assertEqual(removed, 2)
        self.assertEqual(replacements, [])

    def test_c_markers_inside_string_and_character_literals_are_preserved(self):
        candidate = (
            b'const char *url = "https://example/#not-comment"; // remove\n'
            b"char slash = '/'; char quote = '\\''; /* remove */\n"
        )
        result, removed, _ = self.sanitize("module.h", candidate)
        self.assertIn(b'"https://example/#not-comment"', result)
        self.assertIn(b"char slash = '/'; char quote = '\\'';", result)
        self.assertEqual(removed, 2)

    def test_c_raw_strings_preserve_comment_markers(self):
        candidate = b'auto x = R"tag(// not /* a comment */)tag"; // remove\n'
        result, removed, _ = self.sanitize("module.cpp", candidate)
        self.assertIn(b"// not /* a comment */", result)
        self.assertEqual(removed, 1)

    def test_crlf_and_final_newline_are_preserved(self):
        candidate = b"x(); // comment\r\ny();\r\n"
        result, removed, _ = self.sanitize("source.cpp", candidate)
        self.assertEqual(result.count(b"\r\n"), candidate.count(b"\r\n"))
        self.assertTrue(result.endswith(b"\r\n"))
        self.assertEqual(removed, 1)

    def test_baseline_comment_multiset_preserves_only_matching_occurrences(self):
        baseline = b"int x; // retain\nint y; // retain\n"
        candidate = b"int x; // retain\nint y; // retain\nint z; // retain\n"
        result, removed, _ = self.sanitize("module.c", candidate, baseline)
        self.assertEqual(result.count(b"// retain"), 2)
        self.assertEqual(removed, 1)

    def test_shell_shebang_and_hash_inside_strings_are_preserved(self):
        candidate = b'#!/bin/sh\necho "# literal" # remove\n# remove\n'
        result, removed, _ = self.sanitize("build.sh", candidate)
        self.assertEqual(result.splitlines()[0], b"#!/bin/sh")
        self.assertIn(b'echo "# literal"', result)
        self.assertEqual(removed, 2)

    def test_shell_hash_inside_an_unquoted_word_is_not_a_comment(self):
        candidate = b"echo version#literal # remove\n"
        result, removed, _ = self.sanitize("build.sh", candidate)
        self.assertIn(b"version#literal", result)
        self.assertEqual(removed, 1)

    def test_shell_heredoc_body_is_preserved(self):
        candidate = b"cat <<'EOF'\n# literal body\nEOF\n# remove\n"
        result, removed, _ = self.sanitize("build.sh", candidate)
        self.assertIn(b"# literal body", result)
        self.assertEqual(removed, 1)

    def test_shell_punctuation_heredoc_and_tab_stripped_terminator_are_preserved(self):
        candidate = b"cat <<-'END-MARKER'\n# literal body\n\tEND-MARKER\n# remove\n"
        result, removed, _ = self.sanitize("build.sh", candidate)
        self.assertIn(b"# literal body", result)
        self.assertEqual(removed, 1)

    def test_shell_ambiguous_heredoc_preserves_comment_looking_content(self):
        candidate = b"cat <<$delimiter\n# preserve conservatively\n# also preserve\n"
        result, removed, _ = self.sanitize("build.sh", candidate)
        self.assertIn(b"# preserve conservatively", result)
        self.assertEqual(removed, 0)

    def test_shell_multiple_heredocs_preserve_all_bodies_in_order(self):
        candidate = (
            b"cat <<FIRST <<-'SECOND-MARK'\n"
            b"# first body\nFIRST\n# second body\n\tSECOND-MARK\n# remove\n"
        )
        result, removed, _ = self.sanitize("build.sh", candidate)
        self.assertIn(b"# first body", result)
        self.assertIn(b"# second body", result)
        self.assertEqual(removed, 1)

    def test_shell_multiline_quoted_strings_preserve_comment_looking_lines(self):
        candidate = (
            b"single='first line\n# single literal\nlast line'\n"
            b'double="first line\n# double literal\nlast line"\n'
            b"# remove\n"
        )
        result, removed, _ = self.sanitize("build.sh", candidate)
        self.assertIn(b"# single literal", result)
        self.assertIn(b"# double literal", result)
        self.assertEqual(removed, 1)

    def test_powershell_block_and_line_comments_are_removed(self):
        candidate = b'<# block\ncomment #>\nWrite-Host "# literal" # remove\n'
        result, removed, _ = self.sanitize("build.ps1", candidate)
        self.assertIn(b'Write-Host "# literal"', result)
        self.assertNotIn(b"block", result)
        self.assertEqual(removed, 2)

    def test_powershell_here_strings_are_preserved(self):
        candidate = b'@"\n# literal here string\n"@\n# remove\n'
        result, removed, _ = self.sanitize("build.ps1", candidate)
        self.assertIn(b"# literal here string", result)
        self.assertEqual(removed, 1)

    def test_powershell_assigned_here_strings_are_preserved(self):
        candidate = b'$text = @"\n# double literal\n"@\n$other = @\'\n# single literal\n\'@\n# remove\n'
        result, removed, _ = self.sanitize("build.ps1", candidate)
        self.assertIn(b"# double literal", result)
        self.assertIn(b"# single literal", result)
        self.assertEqual(removed, 1)

    def test_powershell_block_markers_inside_strings_and_here_strings_are_literal(self):
        candidate = (
            b'Write-Host "<# double #>"\n'
            b"Write-Host '<# single #>'\n"
            b'@"\n<# here #>\n"@\n'
            b"<# remove #>\n"
        )
        result, removed, _ = self.sanitize("build.ps1", candidate)
        self.assertIn(b"<# double #>", result)
        self.assertIn(b"<# single #>", result)
        self.assertIn(b"<# here #>", result)
        self.assertEqual(removed, 1)

    def test_yaml_requires_a_comment_boundary_and_preserves_escaped_hashes(self):
        candidate = b"url: https://example.test/a#fragment\nescaped: \\#value\nreal: value # remove\n"
        result, removed, _ = self.sanitize("config.yaml", candidate)
        self.assertIn(b"https://example.test/a#fragment", result)
        self.assertIn(b"\\#value", result)
        self.assertEqual(removed, 1)

    def test_yaml_block_scalars_preserve_comment_looking_body_lines(self):
        candidate = (
            b"literal: |-\n  # literal body\n  value # literal body\n"
            b"folded: >2+\n  # folded body\n  value # folded body\n"
            b"outside: value # remove\n"
        )
        result, removed, _ = self.sanitize("config.yaml", candidate)
        self.assertIn(b"# literal body", result)
        self.assertIn(b"# folded body", result)
        self.assertEqual(removed, 1)

    def test_hash_config_extensions_preserve_literals_and_remove_comments(self):
        candidate = (
            b'quoted = "# literal"\n'
            b"fragment = value#fragment\n"
            b"value = keep # remove\n"
            b"# whole-line remove\n"
        )
        for path in ("app.conf", "settings.cfg", "service.ini", "config.toml"):
            with self.subTest(path=path):
                result, removed, _ = self.sanitize(path, candidate)
                self.assertIn(b'"# literal"', result)
                self.assertIn(b"value#fragment", result)
                self.assertNotIn(b"# remove", result)
                self.assertEqual(removed, 2)

    def test_toml_multiline_strings_preserve_hashes(self):
        candidate = (
            b'basic = """\n# basic literal\n"""\n'
            b"literal = '''\n# literal string\n'''\n"
            b"value = 1 # remove\n"
        )
        result, removed, _ = self.sanitize("config.toml", candidate)
        self.assertIn(b"# basic literal", result)
        self.assertIn(b"# literal string", result)
        self.assertEqual(removed, 1)

    def test_python_triple_quoted_hashes_are_preserved(self):
        candidate = b'value = """# literal\nstill # literal"""\n# remove\n'
        result, removed, _ = self.sanitize("module.py", candidate)
        self.assertIn(b"still # literal", result)
        self.assertEqual(removed, 1)

    def test_cmake_bracket_strings_and_comments_are_parsed(self):
        candidate = b'set(x [[# literal]])\n#[[ remove ]]\nmessage("ok") # remove\n'
        result, removed, _ = self.sanitize("CMakeLists.txt", candidate)
        self.assertIn(b"[[# literal]]", result)
        self.assertNotIn(b"remove ]]", result)
        self.assertEqual(removed, 2)

    def test_make_non_recipe_hashes_are_comments_and_recipes_use_shell_rules(self):
        candidate = b"# remove\nall:\n\techo value#literal # remove\nvalue := keep# comment\n"
        result, removed, _ = self.sanitize("Makefile", candidate)
        self.assertIn(b"value#literal", result)
        self.assertNotIn(b"# comment", result)
        self.assertEqual(removed, 3)

    def test_make_non_recipe_escaped_hash_remains_data(self):
        candidate = b"value := keep\\#literal\n# remove\n"
        result, removed, _ = self.sanitize("Makefile", candidate)
        self.assertIn(b"keep\\#literal", result)
        self.assertEqual(removed, 1)

    def test_batch_rem_comments_are_removed_while_directives_remain(self):
        candidate = b"@echo off\r\nREM remove this\r\necho done\r\n"
        result, removed, _ = self.sanitize("build.bat", candidate)
        self.assertIn(b"@echo off", result)
        self.assertNotIn(b"remove this", result)
        self.assertEqual(removed, 1)

    def test_markdown_replaces_only_allowlisted_identifier_without_normalization(self):
        candidate = b"# Title  \r\nText `cursor-first`;  keep spaces.  \r\n"
        result, removed, replacements = self.sanitize(
            "tests/baseline/README.md",
            candidate,
            source_ref="origin/b-unit-tests",
        )
        self.assertEqual(
            result,
            b"# Title  \r\nText `the bug-fix branch`;  keep spaces.  \r\n",
        )
        self.assertEqual(removed, 0)
        self.assertEqual(replacements, ["cursor-first"])

    def test_markdown_identifier_is_unchanged_for_every_other_source(self):
        candidate = b"cursor-first\n"
        result, _, replacements = self.sanitize(
            "tests/baseline/README.md", candidate, source_ref="origin/a-unit-tests"
        )
        self.assertEqual(result, candidate)
        self.assertEqual(replacements, [])

    def test_markdown_identifier_is_unchanged_without_a_source_ref(self):
        candidate = b"cursor-first\n"
        result, _, replacements = self.sanitize("tests/baseline/README.md", candidate)
        self.assertEqual(result, candidate)
        self.assertEqual(replacements, [])

    def test_unallowlisted_markdown_and_binary_are_unchanged(self):
        markdown = b"# cursor identifiers remain\n"
        binary = b"\x00\xff// comment\n"
        self.assertEqual(self.sanitize("README.md", markdown)[0], markdown)
        self.assertEqual(self.sanitize("firmware.bin", binary)[0], binary)


class GitPlumbingTests(unittest.TestCase):
    def setUp(self):
        self.sanitizer = load_sanitizer()
        self.tempdir = tempfile.TemporaryDirectory()
        self.repo = Path(self.tempdir.name) / "repo"
        self.repo.mkdir()
        git(self.repo, "init", "-q")
        git(self.repo, "config", "user.name", "Test")
        git(self.repo, "config", "user.email", "test@example.invalid")

    def tearDown(self):
        self.tempdir.cleanup()

    def commit_file(self, path, content, mode=None, message="commit"):
        target = self.repo / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(content)
        if mode is not None:
            target.chmod(mode)
        git(self.repo, "add", path)
        git(self.repo, "commit", "-q", "-m", message)
        return git(self.repo, "rev-parse", "HEAD")

    def test_build_tree_preserves_binary_and_executable_mode(self):
        baseline = self.commit_file("script.sh", b"#!/bin/sh\ntrue\n", 0o755, "baseline")
        source = self.commit_file(
            "script.sh",
            b"#!/bin/sh\ntrue # remove\n",
            0o755,
            "candidate",
        )
        self.commit_file("blob.bin", b"\x00\xff// untouched\n", message="binary")
        source = git(self.repo, "rev-parse", "HEAD")

        summary = self.sanitizer.build_sanitized_tree(
            self.repo, source, baseline, "source", "target"
        )

        self.assertNotEqual(summary["source_tree_id"], summary["sanitized_tree_id"])
        mode = git(self.repo, "ls-tree", summary["sanitized_tree_id"], "script.sh").split()[0]
        self.assertEqual(mode, "100755")
        self.assertEqual(
            subprocess.check_output(
                ["git", "-C", str(self.repo), "show", f'{summary["sanitized_tree_id"]}:blob.bin']
            ),
            b"\x00\xff// untouched\n",
        )
        self.assertEqual(summary["removed_comment_counts"]["script.sh"], 1)

    def test_manifest_ref_mismatch_is_rejected(self):
        commit = self.commit_file("a.c", b"int x;\n")
        manifest = self.repo / "manifest.json"
        manifest.write_text(
            json.dumps(
                {
                    "baseline_ref": "HEAD",
                    "baseline_commit_id": commit,
                    "branches": [
                        {
                            "source_ref": "HEAD",
                            "source_commit_id": "0" * 40,
                            "target_ref": "anonymized/test",
                        }
                    ],
                }
            )
        )
        with self.assertRaises(self.sanitizer.ManifestValidationError):
            self.sanitizer.validate_manifest(self.repo, manifest)

    def test_manifest_requires_exact_approved_source_target_set(self):
        commit = self.commit_file("a.c", b"int x;\n")
        manifest = Path(self.tempdir.name) / "manifest.json"
        manifest.write_text(
            json.dumps(
                {
                    "baseline_ref": "HEAD",
                    "baseline_commit_id": commit,
                    "branches": [
                        {
                            "source_ref": "HEAD",
                            "source_commit_id": commit,
                            "target_ref": "anonymized/not-approved",
                        }
                    ] * 6,
                }
            )
        )
        with self.assertRaises(self.sanitizer.ManifestValidationError):
            self.sanitizer.validate_manifest(self.repo, manifest)

    def test_dirty_tracked_and_index_state_are_rejected(self):
        self.commit_file("a.c", b"int x;\n")
        (self.repo / "a.c").write_text("int changed;\n")
        with self.assertRaises(self.sanitizer.WorktreeSafetyError):
            self.sanitizer.ensure_safe_worktree(self.repo)
        git(self.repo, "restore", "a.c")
        (self.repo / "a.c").write_text("int staged;\n")
        git(self.repo, "add", "a.c")
        with self.assertRaises(self.sanitizer.WorktreeSafetyError):
            self.sanitizer.ensure_safe_worktree(self.repo)

    def test_known_generated_untracked_paths_are_allowed(self):
        self.commit_file("a.c", b"int x;\n")
        for path in (
            "analysis/anonymization-audit.md",
            "analysis/anonymization-apply.json",
            "analysis/anonymization-dry-run.json",
            "tools/anonymize_branches.py",
            "tests/test_anonymize_branches.py",
            ".superpowers/sdd/task-2-report.md",
            ".superpowers/sdd/task-3-report.md",
            ".superpowers/sdd/task-4-report.md",
        ):
            target = self.repo / path
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text("generated\n")
        self.sanitizer.ensure_safe_worktree(self.repo)

    def test_unrelated_files_in_generated_directories_are_rejected(self):
        self.commit_file("a.c", b"int x;\n")
        for path in ("analysis/notes.txt", "tools/other.py", ".superpowers/other.md"):
            target = self.repo / path
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text("unexpected\n")
            with self.assertRaises(self.sanitizer.WorktreeSafetyError):
                self.sanitizer.ensure_safe_worktree(self.repo)
            target.unlink()

    def test_unknown_untracked_path_is_rejected(self):
        self.commit_file("a.c", b"int x;\n")
        (self.repo / "unexpected.txt").write_text("no\n")
        with self.assertRaises(self.sanitizer.WorktreeSafetyError):
            self.sanitizer.ensure_safe_worktree(self.repo)

    def test_existing_target_ref_requires_overwrite(self):
        commit = self.commit_file("a.c", b"int x;\n")
        git(self.repo, "update-ref", "refs/heads/anonymized/test", commit)
        with self.assertRaises(self.sanitizer.TargetRefExistsError):
            self.sanitizer.assert_target_available(
                self.repo, "anonymized/test", overwrite=False
            )
        self.assertTrue(
            self.sanitizer.assert_target_available(
                self.repo, "anonymized/test", overwrite=True
            )
        )

    def approved_manifest(self, baseline, candidate):
        mappings = (
            ("origin/a-zephyr", "anonymized/a-zephyr"),
            ("origin/b-zephyr", "anonymized/b-zephyr"),
            ("origin/a-fix-bugs", "anonymized/a-fix-bugs"),
            ("origin/b-fix-bugs", "anonymized/b-fix-bugs"),
            ("origin/a-unit-tests", "anonymized/a-unit-tests"),
            ("origin/b-unit-tests", "anonymized/b-unit-tests"),
        )
        git(self.repo, "update-ref", "refs/remotes/origin/original", baseline)
        for source_ref, _ in mappings:
            git(self.repo, "update-ref", "refs/remotes/" + source_ref, candidate)
        manifest = {
            "baseline_ref": "origin/original",
            "baseline_commit_id": baseline,
            "branches": [
                {
                    "source_ref": source_ref,
                    "source_commit_id": candidate,
                    "target_ref": target_ref,
                }
                for source_ref, target_ref in mappings
            ],
        }
        path = Path(self.tempdir.name) / "approved-manifest.json"
        path.write_text(json.dumps(manifest))
        return path, mappings

    def test_apply_preflights_all_targets_without_partial_refs(self):
        baseline = self.commit_file("base.c", b"int base;\n", message="baseline")
        candidate = self.commit_file("base.c", b"int base; // remove\n", message="candidate")
        manifest, mappings = self.approved_manifest(baseline, candidate)
        git(self.repo, "update-ref", "refs/heads/anonymized/b-zephyr", candidate)

        with self.assertRaises(self.sanitizer.TargetRefExistsError):
            self.sanitizer.dry_run(self.repo, manifest, apply=True)

        self.assertEqual(
            git(self.repo, "rev-parse", "refs/heads/anonymized/b-zephyr"), candidate
        )
        for _, target_ref in mappings:
            if target_ref != "anonymized/b-zephyr":
                self.assertNotEqual(
                    subprocess.run(
                        ["git", "-C", str(self.repo), "show-ref", "--verify", "--quiet",
                         "refs/heads/" + target_ref]
                    ).returncode,
                    0,
                )

    def test_apply_creates_six_neutral_local_branches_transactionally(self):
        baseline = self.commit_file("base.c", b"int base;\n", message="baseline")
        candidate = self.commit_file("base.c", b"int base; // remove\n", message="candidate")
        manifest, mappings = self.approved_manifest(baseline, candidate)

        result = self.sanitizer.dry_run(self.repo, manifest, apply=True)

        self.assertFalse(result["dry_run"])
        subjects = {}
        for source_ref, target_ref in mappings:
            target = "refs/heads/" + target_ref
            commit = git(self.repo, "rev-parse", target)
            self.assertEqual(git(self.repo, "rev-parse", commit + "^"), baseline)
            self.assertEqual(
                git(self.repo, "show", "-s", "--format=%an <%ae>|%cn <%ce>|%aI|%cI", commit),
                "Anonymous <anonymous@example.invalid>|Anonymous <anonymous@example.invalid>|"
                "2000-01-01T00:00:00+00:00|2000-01-01T00:00:00+00:00",
            )
            subjects[source_ref] = git(self.repo, "show", "-s", "--format=%s", commit)
        self.assertEqual(subjects["origin/a-zephyr"], subjects["origin/b-zephyr"])
        self.assertEqual(subjects["origin/a-fix-bugs"], subjects["origin/b-fix-bugs"])
        self.assertEqual(subjects["origin/a-unit-tests"], subjects["origin/b-unit-tests"])


if __name__ == "__main__":
    unittest.main()
