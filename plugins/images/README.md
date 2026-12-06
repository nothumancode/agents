# Images

Two skills that let a coding agent make and change images through a provider's API.

| Skill | Use it to |
|---|---|
| [image-generation](skills/image-generation/SKILL.md) | Create an image from a text prompt |
| [image-editing](skills/image-editing/SKILL.md) | Change existing images, or build an image from reference images |

Each skill is instructions, a reference per provider with a link to its live docs, and a shell script per provider that sends the request and writes the image files. The scripts need bash, curl, jq and base64, nothing else.

## Install

- Claude Code: `/plugin install images --marketplace nothumancode/agents`
- Codex CLI: `codex plugin marketplace add nothumancode/agents`, then `codex plugin add images@nothumancode`
- One skill, any agent: `gh skill install nothumancode/agents image-generation` (or `image-editing`)

## Providers

| Provider | Needs | Default models |
|---|---|---|
| OpenAI | `OPENAI_API_KEY`; optional `OPENAI_BASE_URL` | `gpt-image-2.6-flare` to generate, `gpt-image-2.6-sunburst` to edit |

The scripts need network access to the provider. Every call is billed to the key's owner.

## Make it specific in a project

The skills are a baseline: they tell the agent the capability exists and how to call it, and fix nothing about style. Put project choices in the project, for example a project skill or an `AGENTS.md` / `CLAUDE.md` line such as "Generate icons as 1024x1024 PNG with a transparent background, Flare at medium quality, into `assets/icons/`". The skills tell the agent to follow such notes.

## Add a provider

In each skill:

1. Add `references/<provider>.md`: endpoint, auth, models, fields, response, cost, and links to the provider's docs.
2. Add `scripts/<provider>-generate.sh` or `scripts/<provider>-edit.sh` with the same interface as the OpenAI script: `-o OUT -p PROMPT`, `-i IMAGE` for edits, `key=value` passed through, the written paths printed one per line, and no overwriting.
3. Add a row to the provider table in `SKILL.md`, naming the key it needs.
