# API design: one small API in three tiers, per language

All code is original and illustrative. The example is a `key = value` settings reader. Every version has the same three tiers:

- **Fine tier**: pull one entry at a time from text the caller already holds. No allocation, no I/O, no stored state beyond a cursor.
- **Middle tier**: parse a whole text into a collection.
- **Coarse tier**: load a file. Built only from the public tiers below it.

A caller with its own file system, memory or data structures uses the fine tier. A caller who wants a result in one line uses the coarse tier. Neither hits a wall.

Contents: C · Rust · Python · TypeScript · Go · Swift

## C

```c
#include <stddef.h>
#include <stdio.h>

typedef struct { const char *data; size_t count; } str;      /* pointer + count, not null-terminated */
typedef struct { str key, value; } kv_entry;
typedef struct { str rest; } kv_cursor;                       /* transparent: the caller can copy or rewind it */

static str str_trim(str s) {
    while (s.count && (s.data[0] == ' ' || s.data[0] == '\t' || s.data[0] == '\r')) { s.data++; s.count--; }
    while (s.count && (s.data[s.count - 1] == ' ' || s.data[s.count - 1] == '\t' || s.data[s.count - 1] == '\r')) s.count--;
    return s;
}

/* Fine tier: returns 1 and fills *out, or 0 at the end. Entries point into the caller's text. */
static int kv_next(kv_cursor *c, kv_entry *out) {
    while (c->rest.count) {
        size_t n = 0;
        while (n < c->rest.count && c->rest.data[n] != '\n') n++;
        str line = { c->rest.data, n };
        size_t skip = (n < c->rest.count) ? n + 1 : n;
        c->rest.data += skip;
        c->rest.count -= skip;
        line = str_trim(line);
        if (!line.count || line.data[0] == '#') continue;
        size_t eq = 0;
        while (eq < line.count && line.data[eq] != '=') eq++;
        if (eq == line.count) continue;                        /* no '=': not an entry */
        out->key = str_trim((str){ line.data, eq });
        out->value = str_trim((str){ line.data + eq + 1, line.count - eq - 1 });
        return 1;
    }
    return 0;
}

/* Middle tier: fills a caller-provided array. Returns the number of entries in the text,
   which may exceed cap; the caller can then retry with a larger array. */
static size_t kv_parse(str text, kv_entry *entries, size_t cap) {
    kv_cursor c = { text };
    kv_entry e;
    size_t n = 0;
    while (kv_next(&c, &e)) { if (n < cap) entries[n] = e; n++; }
    return n;
}

/* Coarse tier: the caller still owns the file buffer, so entries stay valid as long as it does. */
static size_t kv_load_file(const char *path, char *buffer, size_t buffer_cap, kv_entry *entries, size_t cap) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    size_t got = fread(buffer, 1, buffer_cap, f);
    fclose(f);
    return kv_parse((str){ buffer, got }, entries, cap);
}
```

Checklist against this API: structures transparent; no retention; no callbacks; no allocation; file form has a bytes form; coarse call decomposes into public calls.

## Rust

```rust
use std::collections::HashMap;
use std::path::Path;

pub struct Entry<'a> { pub key: &'a str, pub value: &'a str }

/// Fine tier: borrowed entries from text the caller holds. No allocation, no I/O.
pub fn entries(text: &str) -> impl Iterator<Item = Entry<'_>> {
    text.lines().filter_map(|line| {
        let line = line.trim();
        if line.is_empty() || line.starts_with('#') { return None; }
        let (key, value) = line.split_once('=')?;
        Some(Entry { key: key.trim(), value: value.trim() })
    })
}

/// Middle tier: an owned map.
pub fn parse(text: &str) -> HashMap<String, String> {
    entries(text).map(|e| (e.key.to_owned(), e.value.to_owned())).collect()
}

/// Coarse tier.
pub fn load_file(path: &Path) -> std::io::Result<HashMap<String, String>> {
    Ok(parse(&std::fs::read_to_string(path)?))
}
```

Rust notes: take `&str`/`&[u8]` and return borrowed data in the fine tier; let callers choose the collection; do not require an async runtime, `Arc`, or a builder to reach the fine tier; keep public struct fields public when they are plain data.

## Python

```python
def entries(text):
    """Fine tier: yield (key, value) pairs from text the caller holds."""
    for line in text.splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        key, sep, value = line.partition("=")
        if sep:
            yield key.strip(), value.strip()


def parse(text):
    """Middle tier."""
    return dict(entries(text))


def load_file(path):
    """Coarse tier."""
    with open(path, encoding="utf-8") as handle:
        return parse(handle.read())
```

Python notes: a generator gives the caller flow control (pull, stop early, filter). Return plain tuples, dicts and lists; avoid a class unless it holds state between calls. Accept text or bytes, not only paths.

## TypeScript

```ts
export type Entry = { key: string; value: string };

/** Fine tier: pull entries from text the caller holds. */
export function* entries(text: string): Generator<Entry> {
  for (const raw of text.split("\n")) {
    const line = raw.trim();
    if (line === "" || line.startsWith("#")) continue;
    const eq = line.indexOf("=");
    if (eq < 0) continue;
    yield { key: line.slice(0, eq).trim(), value: line.slice(eq + 1).trim() };
  }
}

/** Middle tier. */
export function parse(text: string): Map<string, string> {
  const out = new Map<string, string>();
  for (const e of entries(text)) out.set(e.key, e.value);
  return out;
}

/** Coarse tier: the only part that touches the platform. */
export async function loadFile(path: string): Promise<Map<string, string>> {
  const { readFile } = await import("node:fs/promises");
  return parse(await readFile(path, "utf8"));
}
```

TypeScript notes: keep the core synchronous and free of platform imports so it runs in any runtime; put I/O in a thin wrapper; exchange plain objects, not class instances that must be constructed by your library.

## Go

```go
package kv

import (
	"bytes"
	"io"
	"os"
)

type Entry struct{ Key, Value []byte }

// Scanner is the fine tier: pull one entry at a time. Entries alias the input.
type Scanner struct{ rest []byte }

func NewScanner(text []byte) Scanner { return Scanner{rest: text} }

func (s *Scanner) Next() (Entry, bool) {
	for len(s.rest) > 0 {
		line, rest, _ := bytes.Cut(s.rest, []byte{'\n'})
		s.rest = rest
		line = bytes.TrimSpace(line)
		if len(line) == 0 || line[0] == '#' {
			continue
		}
		key, value, ok := bytes.Cut(line, []byte{'='})
		if !ok {
			continue
		}
		return Entry{bytes.TrimSpace(key), bytes.TrimSpace(value)}, true
	}
	return Entry{}, false
}

// Parse is the middle tier.
func Parse(text []byte) map[string]string {
	out := make(map[string]string)
	s := NewScanner(text)
	for e, ok := s.Next(); ok; e, ok = s.Next() {
		out[string(e.Key)] = string(e.Value)
	}
	return out
}

// ParseReader accepts any source of bytes.
func ParseReader(r io.Reader) (map[string]string, error) {
	text, err := io.ReadAll(r)
	if err != nil {
		return nil, err
	}
	return Parse(text), nil
}

// LoadFile is the coarse tier.
func LoadFile(path string) (map[string]string, error) {
	text, err := os.ReadFile(path)
	if err != nil {
		return nil, err
	}
	return Parse(text), nil
}
```

Go notes: no package-level state; no goroutines the caller did not start; return concrete types; accept `[]byte` and `io.Reader` before file paths.

## Swift

```swift
import Foundation

struct Entry { var key: Substring; var value: Substring }

/// Fine tier: a lazy sequence over text the caller holds.
func entries(_ text: String) -> some Sequence<Entry> {
    text.split(separator: "\n", omittingEmptySubsequences: true).lazy.compactMap { raw -> Entry? in
        let line = raw.trimmingPrefix(while: \.isWhitespace)
        guard !line.isEmpty, line.first != "#", let eq = line.firstIndex(of: "=") else { return nil }
        return Entry(key: line[..<eq], value: line[line.index(after: eq)...])
    }
}

/// Middle tier.
func parse(_ text: String) -> [String: String] {
    var out: [String: String] = [:]
    for e in entries(text) {
        out[e.key.trimmingCharacters(in: .whitespaces)] = e.value.trimmingCharacters(in: .whitespaces)
    }
    return out
}

/// Coarse tier.
func loadFile(_ url: URL) throws -> [String: String] {
    try parse(String(contentsOf: url, encoding: .utf8))
}
```

Swift notes: value types and functions first; closures optional; avoid delegate protocols for simple results. The Swift example was not compiled.
