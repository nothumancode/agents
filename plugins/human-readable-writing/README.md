# Human-Readable Writing

The [human-readable-writing skill](skills/human-readable-writing/SKILL.md) helps an agent write for a particular reader. For example, ask: “Rewrite this incident report for a customer. Keep the dates and distinguish what we know from what we suspect.”

## Install

| Client | Add the marketplace | Install the plugin |
|---|---|---|
| Claude Code | `/plugin marketplace add nothumancode/agents` | `/plugin install human-readable-writing@nothumancode` |
| Codex CLI | `codex plugin marketplace add nothumancode/agents` | `codex plugin add human-readable-writing@nothumancode` |

To install just the skill, run `gh skill install nothumancode/agents human-readable-writing`.

## Check a draft

From the plugin directory, run:

```sh
python3 skills/human-readable-writing/scripts/prose_lint.py draft.md
```

The linter lists passages to review; it does not rewrite the file or decide whether AI wrote it. Wording checks use only Python’s standard library. Sentence structure checks also need spaCy and an English model. Without them, the linter still runs the wording checks.
