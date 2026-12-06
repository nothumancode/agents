# agents
Agent dotfiles and skills.

## Layout

| Path | What it is |
|---|---|
| `skills/` | Every skill in this repo, for `gh skill install` |
| `plugins/lean-code/` | The Lean Code plugin: 17 engineering skills ([README](plugins/lean-code/README.md)) |
| `plugins/images/` | The Images plugin: image generation and editing through provider APIs ([README](plugins/images/README.md)) |
| `.claude-plugin/marketplace.json` | Plugin marketplace for Claude Code, claude.ai, Claude desktop and Cowork |
| `.agents/plugins/marketplace.json` | Plugin marketplace for Codex and ChatGPT |
| `dist/` | Lean Code bundles for uploading by hand |

The real files for plugin skills live in the plugin, at `plugins/<plugin>/skills/<skill>/`. Each `skills/<skill>` entry for them is a symlink to that folder. A real copy in both places would give `gh skill` two skills with the same name, and it then refuses `--all`. A symlink inside the plugin would break Codex, which drops symlinks when it copies a plugin. To add a plugin skill, create the folder in the plugin, then run `ln -s ../plugins/<plugin>/skills/<skill> skills/<skill>`.

## Install single skills (any agent)

```sh
gh skill install nothumancode/agents concrete-first-design   # one skill
gh skill install nothumancode/agents --all                   # every skill
```

`gh skill` reads the real folders under `plugins/*/skills/`, so the plugin skills install on their own, without the plugin. Add `--agent <name> --scope user` to choose the agent and install for every project.

## Install a plugin

The plugins are `lean-code` and `images`. The examples use `lean-code`.

### Claude

- **Claude Code:** `/plugin marketplace add nothumancode/agents`, then `/plugin install lean-code@nothumancode`. To do it in one step from a shell: `claude plugin install lean-code --marketplace nothumancode/agents`.
- **claude.ai, Claude desktop and Cowork:** go to Customize > Plugins > Add > Add marketplace and enter `nothumancode/agents`. You can also choose Add > Upload plugin and upload `dist/lean-code.plugin` instead (Lean Code only).

### OpenAI

- **Codex CLI:** `codex plugin marketplace add nothumancode/agents`, then `codex plugin add lean-code@nothumancode`.
- **ChatGPT, for a workspace admin:** go to Admin console > Plugins > Add, and either choose Import marketplace and enter this repository, or choose Upload plugin and upload `dist/lean-code-openai.zip` (Lean Code only).

The files in `dist/` are copies of `plugins/lean-code/` and do not update themselves. If you change a skill, rebuild them.
