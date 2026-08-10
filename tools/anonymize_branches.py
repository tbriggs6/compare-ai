#!/usr/bin/env python3
"""Build comment-anonymized Git trees without changing the working tree."""

import argparse
from collections import Counter
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile


MARKDOWN_SUFFIXES = {".md", ".markdown", ".mdown"}
C_SUFFIXES = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx"}
HASH_SUFFIXES = {".conf", ".cfg", ".ini"}
POWERSHELL_SUFFIXES = {".ps1", ".psm1", ".psd1"}
BATCH_SUFFIXES = {".bat", ".cmd"}
ALLOWED_UNTRACKED = {
    "analysis/anonymization-audit.md",
    "analysis/anonymization-apply.json",
    "analysis/anonymization-dry-run.json",
    "analysis/anonymization-manifest.json",
    "tools/anonymize_branches.py",
    "tests/test_anonymize_branches.py",
    ".superpowers/sdd/task-1-report.md",
    ".superpowers/sdd/task-2-report.md",
    ".superpowers/sdd/task-3-report.md",
    ".superpowers/sdd/task-4-report.md",
}
FIXED_TIMESTAMP = "2000-01-01T00:00:00Z"
APPROVED_MAPPINGS = (
    ("origin/a-zephyr", "anonymized/a-zephyr"),
    ("origin/b-zephyr", "anonymized/b-zephyr"),
    ("origin/a-fix-bugs", "anonymized/a-fix-bugs"),
    ("origin/b-fix-bugs", "anonymized/b-fix-bugs"),
    ("origin/a-unit-tests", "anonymized/a-unit-tests"),
    ("origin/b-unit-tests", "anonymized/b-unit-tests"),
)


class ManifestValidationError(ValueError):
    pass


class WorktreeSafetyError(RuntimeError):
    pass


class TargetRefExistsError(RuntimeError):
    pass


def git(repo, *args, input_bytes=None, env=None):
    command_env = os.environ.copy()
    if env:
        command_env.update(env)
    completed = subprocess.run(
        ["git", "-C", str(repo), *args],
        input=input_bytes,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=command_env,
    )
    if completed.returncode:
        raise RuntimeError(
            f"git {' '.join(args)} failed: {completed.stderr.decode(errors='replace').strip()}"
        )
    return completed.stdout


def resolve_ref(repo, ref):
    return git(repo, "rev-parse", "--verify", f"{ref}^{{commit}}").decode().strip()


def validate_manifest(repo, manifest_path):
    manifest = json.loads(Path(manifest_path).read_text(encoding="utf-8"))
    baseline = resolve_ref(repo, manifest["baseline_ref"])
    if baseline != manifest["baseline_commit_id"]:
        raise ManifestValidationError(
            f"baseline {manifest['baseline_ref']} resolved to {baseline}, "
            f"not {manifest['baseline_commit_id']}"
        )
    branches = manifest.get("branches", [])
    mappings = tuple((branch.get("source_ref"), branch.get("target_ref")) for branch in branches)
    if mappings != APPROVED_MAPPINGS:
        raise ManifestValidationError("manifest source/target mappings differ from the approved six")
    for branch in branches:
        actual = resolve_ref(repo, branch["source_ref"])
        if actual != branch["source_commit_id"]:
            raise ManifestValidationError(
                f"source {branch['source_ref']} resolved to {actual}, "
                f"not {branch['source_commit_id']}"
            )
    return manifest


def ensure_safe_worktree(repo):
    records = git(
        repo, "status", "--porcelain=v1", "-z", "--untracked-files=all"
    ).split(b"\0")
    unsafe = []
    for record in records:
        if not record:
            continue
        status = record[:2].decode("ascii")
        path = record[3:].decode("utf-8", errors="surrogateescape")
        if status == "??" and path in ALLOWED_UNTRACKED:
            continue
        unsafe.append(path)
    if unsafe:
        raise WorktreeSafetyError("tracked/index dirt or unknown untracked files: " + ", ".join(unsafe))


def target_full_ref(target_ref):
    return "refs/heads/" + target_ref


def assert_target_available(repo, target_ref, overwrite=False):
    full_ref = target_full_ref(target_ref)
    exists = subprocess.run(
        ["git", "-C", str(repo), "show-ref", "--verify", "--quiet", full_ref],
        env=os.environ.copy(),
    ).returncode == 0
    if exists and not overwrite:
        raise TargetRefExistsError(f"target ref already exists: {target_ref}")
    return exists


def path_kind(path):
    name = Path(path).name
    suffix = Path(path).suffix.lower()
    if suffix in MARKDOWN_SUFFIXES:
        return "markdown"
    if suffix in C_SUFFIXES:
        return "c"
    if suffix in POWERSHELL_SUFFIXES:
        return "powershell"
    if suffix in BATCH_SUFFIXES:
        return "batch"
    if suffix in {".sh", ".bash", ".zsh"}:
        return "shell"
    if suffix == ".py":
        return "python"
    if suffix in {".yaml", ".yml"}:
        return "yaml"
    if suffix == ".toml":
        return "toml"
    if suffix == ".cmake" or name == "CMakeLists.txt":
        return "cmake"
    if suffix == ".mk" or name in {"Makefile", "makefile", "GNUmakefile"}:
        return "make"
    if suffix in HASH_SUFFIXES or name in {"Makefile", "makefile", "GNUmakefile", "CMakeLists.txt"}:
        return "hash"
    return None


def blank_comment(data, start, end):
    return bytes(
        byte if byte in (10, 13) else 32
        for byte in data[start:end]
    )


def scan_c_comments(data):
    spans = []
    index = 0
    quote = None
    while index < len(data):
        byte = data[index]
        if quote:
            if byte == 92:
                index += 2
            elif byte == quote:
                quote = None
                index += 1
            else:
                index += 1
            continue
        if data[index:index + 2] == b'R"':
            opening = data.find(b"(", index + 2, index + 18)
            if opening >= 0:
                delimiter = data[index + 2:opening]
                closing = b")" + delimiter + b'"'
                close = data.find(closing, opening + 1)
                index = len(data) if close < 0 else close + len(closing)
                continue
        if byte in (34, 39):
            quote = byte
            index += 1
        elif data[index:index + 2] == b"//":
            end = index + 2
            while end < len(data) and data[end] not in (10, 13):
                end += 1
            spans.append((index, end))
            index = end
        elif data[index:index + 2] == b"/*":
            close = data.find(b"*/", index + 2)
            end = len(data) if close < 0 else close + 2
            spans.append((index, end))
            index = end
        else:
            index += 1
    return spans


def line_bounds(data):
    start = 0
    while start < len(data):
        end = start
        while end < len(data) and data[end] not in (10, 13):
            end += 1
        yield start, end
        start = end + 1 + (end + 1 < len(data) and data[end:end + 2] == b"\r\n")


def hash_comment_in_line(data, start, end, require_boundary):
    index = start
    quote = None
    while index < end:
        byte = data[index]
        if quote:
            if byte == 92:
                index += 2
            elif byte == quote:
                quote = None
                index += 1
            else:
                index += 1
            continue
        if byte in (34, 39):
            quote = byte
        elif byte == 92:
            index += 2
            continue
        elif byte == 35 and (
            not require_boundary or index == start or data[index - 1] in b" \t"
        ):
            return start + (index - start), end
        index += 1
    return None


def scan_shell_comments(data):
    spans = []
    heredocs = []
    preserve_rest = False
    quote = None
    for start, end in line_bounds(data):
        line = data[start:end]
        if preserve_rest:
            continue
        if heredocs:
            delimiter, strip_tabs = heredocs[0]
            terminator = line.lstrip(b"\t") if strip_tabs else line
            if terminator == delimiter:
                heredocs.pop(0)
            continue
        if start == 0 and line.startswith(b"#!"):
            continue
        matches = list(re.finditer(rb"<<(-?)\s*([^\s;|&]+)", line))
        for heredoc_match in matches:
            raw_delimiter = heredoc_match.group(2)
            if raw_delimiter[:1] in (b"'", b'"'):
                delimiter_quote = raw_delimiter[:1]
                if len(raw_delimiter) < 2 or not raw_delimiter.endswith(delimiter_quote):
                    preserve_rest = True
                    break
                delimiter = raw_delimiter[1:-1]
            elif any(token in raw_delimiter for token in (b"$", b"`", b"\\", b"(", b")")):
                preserve_rest = True
                break
            else:
                delimiter = raw_delimiter
            heredocs.append((delimiter, heredoc_match.group(1) == b"-"))
        if preserve_rest:
            continue
        span, quote = shell_comment_in_line(data, start, end, quote)
        if span:
            spans.append(span)
    return spans


def shell_comment_in_line(data, start, end, quote):
    index = start
    while index < end:
        byte = data[index]
        if quote is not None:
            if quote == 34 and byte == 92:
                index += 2
            elif byte == quote:
                quote = None
                index += 1
            else:
                index += 1
            continue
        if byte in (34, 39):
            quote = byte
        elif byte == 92:
            index += 2
            continue
        elif byte == 35 and (index == start or data[index - 1] in b" \t"):
            return (index, end), quote
        index += 1
    return None, quote


def scan_python_comments(data):
    spans = []
    index = 0
    quote = None
    triple = False
    while index < len(data):
        if quote:
            if triple and data[index:index + 3] == bytes([quote]) * 3:
                quote = None
                triple = False
                index += 3
            elif data[index] == 92:
                index += 2
            elif not triple and data[index] == quote:
                quote = None
                index += 1
            else:
                index += 1
            continue
        if data[index:index + 3] in (b"'''", b'"""'):
            quote = data[index]
            triple = True
            index += 3
        elif data[index] in (34, 39):
            quote = data[index]
            index += 1
        elif data[index] == 35:
            end = index
            while end < len(data) and data[end] not in (10, 13):
                end += 1
            spans.append((index, end))
            index = end
        else:
            index += 1
    return spans


def scan_yaml_comments(data):
    spans = []
    scalar_parent_indent = None
    scalar_indent = None
    for start, end in line_bounds(data):
        line = data[start:end]
        indent = len(line) - len(line.lstrip(b" "))
        if scalar_parent_indent is not None:
            if not line.strip():
                continue
            if scalar_indent is None and indent > scalar_parent_indent:
                scalar_indent = indent
                continue
            if scalar_indent is not None and indent >= scalar_indent:
                continue
            scalar_parent_indent = None
            scalar_indent = None
        span = hash_comment_in_line(data, start, end, require_boundary=True)
        if span:
            spans.append(span)
        header = re.search(rb":\s*[|>]([1-9]?)[+-]*\s*(?:#.*)?$", line)
        if header:
            scalar_parent_indent = indent
            scalar_indent = (
                scalar_parent_indent + int(header.group(1))
                if header.group(1)
                else None
            )
    return spans


def scan_toml_comments(data):
    spans = []
    delimiter = None
    for start, end in line_bounds(data):
        line = data[start:end]
        if delimiter:
            close = line.find(delimiter)
            if close < 0:
                continue
            delimiter = None
            continue
        opening = None
        for marker in (b'"""', b"'''"):
            if marker in line:
                opening = marker
                break
        if opening:
            first = line.find(opening)
            if line.find(opening, first + 3) < 0:
                delimiter = opening
                continue
        span = hash_comment_in_line(data, start, end, require_boundary=True)
        if span:
            spans.append(span)
    return spans


def scan_cmake_comments(data):
    spans = []
    index = 0
    quote = None
    while index < len(data):
        if quote:
            if data[index] == 92:
                index += 2
            elif data[index] == quote:
                quote = None
                index += 1
            else:
                index += 1
            continue
        bracket = re.match(rb"#?\[(=*)\[", data[index:])
        if bracket:
            marker = bracket.group(0)
            equals = bracket.group(1)
            close = b"]" + equals + b"]"
            end = data.find(close, index + len(marker))
            finish = len(data) if end < 0 else end + len(close)
            if marker.startswith(b"#"):
                spans.append((index, finish))
            index = finish
        elif data[index] in (34, 39):
            quote = data[index]
            index += 1
        elif data[index] == 35:
            end = index
            while end < len(data) and data[end] not in (10, 13):
                end += 1
            spans.append((index, end))
            index = end
        else:
            index += 1
    return spans


def scan_make_comments(data):
    spans = []
    for start, end in line_bounds(data):
        if data[start:end].startswith(b"\t"):
            span = hash_comment_in_line(data, start, end, require_boundary=True)
        else:
            span = hash_comment_in_line(data, start, end, require_boundary=False)
        if span:
            spans.append(span)
    return spans


def scan_powershell_comments(data):
    spans = []
    here_end = None
    block_end = None
    for start, end in line_bounds(data):
        line = data[start:end]
        stripped = line.lstrip()
        if here_end:
            if stripped == here_end:
                here_end = None
            continue
        if block_end is not None:
            close = data.find(b"#>", start, end)
            if close < 0:
                continue
            spans.append((block_end, close + 2))
            block_end = None
            continue
        here_opener = re.search(rb"@(['\"])\s*$", line)
        if here_opener:
            here_end = here_opener.group(1) + b"@"
            continue
        marker = powershell_comment_marker(data, start, end)
        if marker and marker[0] == "block":
            block = marker[1]
            close = data.find(b"#>", block + 2, end)
            if close >= 0:
                spans.append((block, close + 2))
            else:
                block_end = block
        elif marker:
            spans.append((marker[1], end))
    return spans


def powershell_comment_marker(data, start, end):
    quote = None
    index = start
    while index < end:
        byte = data[index]
        if quote is not None:
            if byte == 96:
                index += 2
            elif byte == quote:
                quote = None
                index += 1
            else:
                index += 1
            continue
        if byte in (34, 39):
            quote = byte
        elif byte == 96:
            index += 2
            continue
        elif data[index:index + 2] == b"<#":
            return "block", index
        elif byte == 35:
            return "line", index
        index += 1
    return None


def scan_batch_comments(data):
    spans = []
    line_start = 0
    while line_start < len(data):
        line_end = line_start
        while line_end < len(data) and data[line_end] not in (10, 13):
            line_end += 1
        line = data[line_start:line_end]
        trimmed = line.lstrip(b" \t")
        if trimmed.lower().startswith(b"rem") and (
            len(trimmed) == 3 or trimmed[3] in b" \t"
        ):
            spans.append((line_start, line_end))
        elif trimmed.startswith(b"::"):
            spans.append((line_start, line_end))
        line_start = line_end + 1
        if line_end < len(data) - 1 and data[line_end:line_end + 2] == b"\r\n":
            line_start += 1
    return spans


def comment_spans(path, data):
    kind = path_kind(path)
    if kind == "c":
        return scan_c_comments(data)
    if kind == "hash":
        return scan_yaml_comments(data)
    if kind == "shell":
        return scan_shell_comments(data)
    if kind == "powershell":
        return scan_powershell_comments(data)
    if kind == "python":
        return scan_python_comments(data)
    if kind == "yaml":
        return scan_yaml_comments(data)
    if kind == "toml":
        return scan_toml_comments(data)
    if kind == "cmake":
        return scan_cmake_comments(data)
    if kind == "make":
        return scan_make_comments(data)
    if kind == "batch":
        return scan_batch_comments(data)
    return []


def normalized_comment(data, span):
    text = data[span[0]:span[1]].decode("utf-8", errors="surrogateescape")
    return " ".join(text.split())


def sanitize_bytes(path, candidate, baseline=b"", source_ref=None):
    if b"\0" in candidate:
        return candidate, 0, []
    kind = path_kind(path)
    if kind == "markdown":
        if (
            path == "tests/baseline/README.md"
            and source_ref == "origin/b-unit-tests"
        ):
            result = candidate.replace(b"cursor-first", b"the bug-fix branch")
            return result, 0, ["cursor-first"] if result != candidate else []
        return candidate, 0, []
    if kind is None:
        return candidate, 0, []

    baseline_counts = Counter(
        normalized_comment(baseline, span) for span in comment_spans(path, baseline)
    )
    output = bytearray(candidate)
    removed = 0
    for span in comment_spans(path, candidate):
        normalized = normalized_comment(candidate, span)
        if baseline_counts[normalized]:
            baseline_counts[normalized] -= 1
            continue
        output[span[0]:span[1]] = blank_comment(candidate, *span)
        removed += 1
    return bytes(output), removed, []


def tree_entries(repo, treeish):
    raw = git(repo, "ls-tree", "-r", "-z", treeish)
    entries = {}
    for record in raw.split(b"\0"):
        if not record:
            continue
        metadata, path = record.split(b"\t", 1)
        mode, object_type, object_id = metadata.split()
        if object_type == b"blob":
            entries[path.decode("utf-8", errors="surrogateescape")] = (
                mode.decode(), object_id.decode()
            )
    return entries


def blob(repo, object_id):
    return git(repo, "cat-file", "blob", object_id)


def build_sanitized_tree(repo, source_commit, baseline_commit, source_ref, target_ref):
    source_entries = tree_entries(repo, source_commit)
    baseline_entries = tree_entries(repo, baseline_commit)
    modified_paths = []
    removed_counts = {}
    replacements = []
    with tempfile.TemporaryDirectory(prefix="anonymize-index-") as temporary:
        index_path = os.path.join(temporary, "index")
        index_env = {"GIT_INDEX_FILE": index_path}
        git(repo, "read-tree", source_commit, env=index_env)
        for path, (mode, source_blob) in source_entries.items():
            candidate = blob(repo, source_blob)
            baseline = blob(repo, baseline_entries[path][1]) if path in baseline_entries else b""
            sanitized, removed, found_replacements = sanitize_bytes(
                path, candidate, baseline, source_ref
            )
            if sanitized == candidate:
                continue
            new_blob = git(repo, "hash-object", "-w", "--stdin", input_bytes=sanitized).decode().strip()
            git(
                repo,
                "update-index",
                "--add",
                "--index-info",
                input_bytes=f"{mode} {new_blob}\t{path}\0".encode("utf-8", "surrogateescape"),
                env=index_env,
            )
            modified_paths.append(path)
            if removed:
                removed_counts[path] = removed
            for identifier in found_replacements:
                replacements.append({"path": path, "from": identifier, "to": "the bug-fix branch"})
        tree_id = git(repo, "write-tree", env=index_env).decode().strip()
    return {
        "source_ref": source_ref,
        "target_ref": target_ref,
        "source_tree_id": git(repo, "rev-parse", f"{source_commit}^{{tree}}").decode().strip(),
        "sanitized_tree_id": tree_id,
        "modified_paths": modified_paths,
        "removed_comment_counts": removed_counts,
        "identifier_replacements": replacements,
    }


def neutral_subject(source_ref):
    task = source_ref.removeprefix("origin/").split("-", 1)[-1]
    return f"Anonymized {task} candidate"


def create_neutral_commit(repo, tree_id, baseline_commit, source_ref):
    identity_env = {
        "GIT_AUTHOR_NAME": "Anonymous",
        "GIT_AUTHOR_EMAIL": "anonymous@example.invalid",
        "GIT_COMMITTER_NAME": "Anonymous",
        "GIT_COMMITTER_EMAIL": "anonymous@example.invalid",
        "GIT_AUTHOR_DATE": FIXED_TIMESTAMP,
        "GIT_COMMITTER_DATE": FIXED_TIMESTAMP,
    }
    return git(
        repo,
        "commit-tree",
        tree_id,
        "-p",
        baseline_commit,
        "-m",
        neutral_subject(source_ref),
        env=identity_env,
    ).decode().strip()


def dry_run(repo, manifest_path, overwrite=False, apply=False):
    ensure_safe_worktree(repo)
    manifest = validate_manifest(repo, manifest_path)
    baseline_commit = manifest["baseline_commit_id"]
    target_exists = {}
    target_old_values = {}
    for branch in manifest["branches"]:
        target_ref = branch["target_ref"]
        exists = assert_target_available(repo, target_ref, overwrite)
        target_exists[target_ref] = exists
        target_old_values[target_ref] = (
            resolve_ref(repo, target_full_ref(target_ref)) if exists else "0" * 40
        )
    summaries = []
    for branch in manifest["branches"]:
        summary = build_sanitized_tree(
            repo,
            branch["source_commit_id"],
            baseline_commit,
            branch["source_ref"],
            branch["target_ref"],
        )
        summary["target_exists"] = target_exists[branch["target_ref"]]
        summaries.append(summary)
    if apply:
        updates = []
        for summary in summaries:
            commit_id = create_neutral_commit(
                repo, summary["sanitized_tree_id"], baseline_commit, summary["source_ref"]
            )
            summary["target_commit_id"] = commit_id
            old_value = target_old_values[summary["target_ref"]]
            updates.append(
                f"update {target_full_ref(summary['target_ref'])} {commit_id} {old_value}\n"
            )
        git(repo, "update-ref", "--stdin", input_bytes="".join(updates).encode())
    return {"dry_run": not apply, "branches": summaries}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", type=Path, default=Path.cwd())
    parser.add_argument("--manifest", type=Path, default=Path("analysis/anonymization-manifest.json"))
    parser.add_argument("--overwrite", action="store_true")
    parser.add_argument("--apply", action="store_true", help="Create neutral commits and target refs.")
    args = parser.parse_args()
    manifest_path = args.manifest
    if not manifest_path.is_absolute():
        manifest_path = args.repo / manifest_path
    print(json.dumps(dry_run(args.repo, manifest_path, args.overwrite, args.apply), indent=2))


if __name__ == "__main__":
    main()
