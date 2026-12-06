#!/usr/bin/env python3
"""Count logical lines of code: lines that contain code, not blanks, comments or docstrings.

Usage:
    count_code_lines.py PATH [PATH ...] [--max N] [--by-dir] [--exclude GLOB ...] [--json]

Python files are tokenised, so comments and docstrings never count.
C-family files (C, C++, Rust, Go, TypeScript, JavaScript, Swift, Java, Kotlin, C#, Zig)
have // and /* */ comments removed with a small scanner that respects string literals.
Exit status is 1 when --max is given and the total exceeds it.

Standard library only.
"""
from __future__ import annotations

import argparse
import fnmatch
import io
import json
import os
import sys
import token
import tokenize

C_FAMILY = {
    ".c", ".h", ".cc", ".cpp", ".cxx", ".hpp", ".hh", ".inl", ".m", ".mm",
    ".rs", ".go", ".ts", ".tsx", ".js", ".jsx", ".mjs", ".cjs",
    ".swift", ".java", ".kt", ".cs", ".zig",
}
NESTED_BLOCK_COMMENTS = {".rs", ".swift", ".kt"}
BACKTICK_STRINGS = {".go", ".ts", ".tsx", ".js", ".jsx", ".mjs", ".cjs"}
DEFAULT_EXCLUDES = [
    ".git", "node_modules", "target", "build", "dist", "out", "vendor", "third_party",
    "__pycache__", ".venv", "venv", ".tox", ".mypy_cache", ".next", "Pods", ".build",
]
NON_CODE_TOKENS = {
    token.COMMENT, token.NL, token.NEWLINE, token.INDENT, token.DEDENT,
    token.ENCODING, token.ENDMARKER,
}


def count_python(text: str) -> int:
    """Lines holding at least one code token, excluding docstring statements."""
    code_lines: set[int] = set()
    try:
        tokens = list(tokenize.generate_tokens(io.StringIO(text).readline))
    except (tokenize.TokenError, IndentationError, SyntaxError):
        return count_plain(text, "#")
    at_statement_start = True
    for index, tok in enumerate(tokens):
        if tok.type in NON_CODE_TOKENS:
            if tok.type in (token.NEWLINE, token.INDENT, token.DEDENT):
                at_statement_start = True
            continue
        if tok.type == token.STRING and at_statement_start:
            following = next((t for t in tokens[index + 1:] if t.type != token.COMMENT), None)
            if following is not None and following.type == token.NEWLINE:
                at_statement_start = False
                continue  # a statement that is only a string: a docstring
        at_statement_start = False
        code_lines.update(range(tok.start[0], tok.end[0] + 1))
    return len(code_lines)


def count_plain(text: str, line_comment: str | None = None) -> int:
    """Non-blank lines; lines starting with line_comment are skipped."""
    total = 0
    for line in text.splitlines():
        stripped = line.strip()
        if not stripped:
            continue
        if line_comment and stripped.startswith(line_comment):
            continue
        total += 1
    return total


def _rust_char_literal_length(text: str, i: int) -> int:
    """Length of a Rust char literal starting at text[i] == "'", or 0 if it is a lifetime."""
    n = len(text)
    if i + 2 < n and text[i + 1] != "\\" and text[i + 2] == "'":
        return 3
    if i + 1 < n and text[i + 1] == "\\":
        end = text.find("'", i + 2)
        if end != -1 and end - i <= 12 and "\n" not in text[i:end]:
            return end - i + 1
    return 0


def count_c_family(text: str, ext: str) -> int:
    """Remove comments with a scanner that respects strings, then count non-blank lines."""
    nested = ext in NESTED_BLOCK_COMMENTS
    backticks = ext in BACKTICK_STRINGS
    out: list[str] = []
    i, n, depth = 0, len(text), 0
    while i < n:
        ch = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if depth:
            if ch == "*" and nxt == "/":
                depth -= 1
                i += 2
            elif nested and ch == "/" and nxt == "*":
                depth += 1
                i += 2
            else:
                if ch == "\n":
                    out.append("\n")
                i += 1
            continue
        if ch == "/" and nxt == "/":
            while i < n and text[i] != "\n":
                i += 1
            continue
        if ch == "/" and nxt == "*":
            depth = 1
            i += 2
            continue
        if ch == '"' or (ch == "`" and backticks):
            quote = ch
            out.append("s")
            i += 1
            while i < n and text[i] != quote:
                if text[i] == "\\" and quote == '"':
                    i += 1
                elif text[i] == "\n":
                    out.append("\ns")       # a multi-line string still occupies code lines
                i += 1
            i += 1
            continue
        if ch == "'":
            if ext == ".rs":
                length = _rust_char_literal_length(text, i)
                out.append("c")
                i += length if length else 1
                continue
            out.append("c")
            i += 1
            while i < n and text[i] not in "'\n":
                if text[i] == "\\":
                    i += 1
                i += 1
            if i < n and text[i] == "'":
                i += 1
            continue
        out.append(ch)
        i += 1
    return sum(1 for line in "".join(out).splitlines() if line.strip())


def count_file(path: str) -> int | None:
    ext = os.path.splitext(path)[1].lower()
    if ext != ".py" and ext not in C_FAMILY:
        return None
    try:
        with open(path, encoding="utf-8", errors="replace") as handle:
            text = handle.read()
    except OSError:
        return None
    if ext == ".py":
        return count_python(text)
    return count_c_family(text, ext)


def is_excluded(rel_path: str, patterns: list[str]) -> bool:
    parts = rel_path.replace(os.sep, "/").split("/")
    for pattern in patterns:
        if any(fnmatch.fnmatch(part, pattern) for part in parts):
            return True
        if fnmatch.fnmatch(rel_path.replace(os.sep, "/"), pattern):
            return True
    return False


def walk(paths: list[str], excludes: list[str]):
    for root_path in paths:
        if os.path.isfile(root_path):
            yield root_path
            continue
        for dirpath, dirnames, filenames in os.walk(root_path):
            dirnames[:] = sorted(
                d for d in dirnames
                if not is_excluded(os.path.relpath(os.path.join(dirpath, d), root_path), excludes)
            )
            for name in sorted(filenames):
                full = os.path.join(dirpath, name)
                if not is_excluded(os.path.relpath(full, root_path), excludes):
                    yield full


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Count logical lines of code.")
    parser.add_argument("paths", nargs="+", help="files or directories")
    parser.add_argument("--max", type=int, default=None, help="fail (exit 1) if the total exceeds this")
    parser.add_argument("--by-dir", action="store_true", help="also print totals per top-level directory")
    parser.add_argument("--exclude", action="append", default=[], metavar="GLOB",
                        help="name or path glob to skip (repeatable)")
    parser.add_argument("--json", action="store_true", help="print machine-readable output")
    args = parser.parse_args(argv)

    excludes = DEFAULT_EXCLUDES + args.exclude
    per_file: dict[str, int] = {}
    for path in walk(args.paths, excludes):
        lines = count_file(path)
        if lines is not None:
            per_file[path] = lines

    total = sum(per_file.values())
    by_ext: dict[str, int] = {}
    by_dir: dict[str, int] = {}
    for path, lines in per_file.items():
        ext = os.path.splitext(path)[1].lower()
        by_ext[ext] = by_ext.get(ext, 0) + lines
        top = os.path.dirname(path) or "."
        by_dir[top] = by_dir.get(top, 0) + lines

    if args.json:
        print(json.dumps({"total": total, "files": len(per_file), "by_extension": by_ext,
                          "by_directory": by_dir if args.by_dir else None, "max": args.max}, indent=2))
    else:
        for ext in sorted(by_ext, key=by_ext.get, reverse=True):
            print(f"{by_ext[ext]:>9}  {ext}")
        if args.by_dir:
            print()
            for directory in sorted(by_dir, key=by_dir.get, reverse=True):
                print(f"{by_dir[directory]:>9}  {directory}")
        print(f"{total:>9}  total logical lines in {len(per_file)} files")

    if args.max is not None and total > args.max:
        print(f"over budget: {total} > {args.max}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
