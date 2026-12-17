# agents
Agent dotfiles and skills.

## Layout

| Path | What it is |
|---|---|
| `skills/` | Skills that belong to no plugin |
| [`mcp/govee/`](mcp/govee/) | Cloudflare Worker serving Govee tools and the Govee skill through the MCP portal |
| `plugins/lean-code/` | The Lean Code plugin: 17 engineering skills ([README](plugins/lean-code/README.md)) |
| `plugins/images/` | The Images plugin: image generation and editing through provider APIs ([README](plugins/images/README.md)) |
| `plugins/human-readable-writing/` | The Human-Readable Writing plugin: write and revise prose for a specific reader ([README](plugins/human-readable-writing/README.md)) |
| `.claude-plugin/marketplace.json` | Plugin marketplace for Claude Code, claude.ai, Claude desktop and Cowork |
| `.agents/plugins/marketplace.json` | Plugin marketplace for Codex and ChatGPT |
| `dist/` | Lean Code bundles for uploading by hand |

A plugin skill lives only in its plugin, at `plugins/<plugin>/skills/<skill>/`. `gh skill` finds skills there as well as in `skills/`, so a plugin skill needs no copy or link in `skills/`. A copy would give `gh skill` two skills with the same name, and it then refuses `--all`.

## Connect to the MCP portal

Use `https://portal.nothuman.work/mcp` as the remote MCP endpoint. Sign in through Cloudflare Access. The Govee skill comes from the server, not the local `skills/` directory. To discover it, use a client that supports the [MCP Skills extension](https://skills.extensions.modelcontextprotocol.io/specification/beta/skills).

## Install single skills (any agent)

```sh
gh skill install nothumancode/agents concrete-first-design   # one skill
gh skill install nothumancode/agents --all                   # every skill
```

`gh skill` reads the real folders under `plugins/*/skills/`, so the plugin skills install on their own, without the plugin. Add `--agent <name> --scope user` to choose the agent and install for every project.

## Install a plugin

The plugins are `lean-code`, `images`, and `human-readable-writing`. The examples use `lean-code`.

### Claude

- **Claude Code:** `/plugin marketplace add nothumancode/agents`, then `/plugin install lean-code@nothumancode`. To do it in one step from a shell: `claude plugin install lean-code --marketplace nothumancode/agents`.
- **claude.ai, Claude desktop and Cowork:** go to Customize > Plugins > Add > Add marketplace and enter `nothumancode/agents`. You can also choose Add > Upload plugin and upload `dist/lean-code.plugin` instead (Lean Code only).

### OpenAI

- **Codex CLI:** `codex plugin marketplace add nothumancode/agents`, then `codex plugin add lean-code@nothumancode`.
- **ChatGPT, for a workspace admin:** go to Admin console > Plugins > Add, and either choose Import marketplace and enter this repository, or choose Upload plugin and upload `dist/lean-code-openai.zip` (Lean Code only).

The files in `dist/` are copies of `plugins/lean-code/` and do not update themselves. If you change a skill, rebuild them.
