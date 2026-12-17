# Govee MCP Worker

Connect clients to [the portal](https://portal.nothuman.work/mcp). The portal authenticates to `https://govee.nothuman.work/mcp` with the Cloudflare Access service token `mcp-portal`. The Worker verifies the Access assertion and its application audience. Both workers.dev and preview URLs are disabled.

The portal and its Govee application use the same Access user policy, `portal:users`. All authorized users share one Govee account and one SQLite-backed Durable Object for rooms, presets and the default lamp. Discovery never imports the previous CLI's local index. The Worker bundles [the skill](skills/govee/SKILL.md) and its references with the tools.

## Set or replace the Govee key

From the repository root, run:

```sh
nix develop --command bash mcp/govee/set-key.sh
```

Paste the current key at the hidden prompt. The script sends it to `cf workers secrets update` over stdin. Do not put it in the repository or an MCP request. Generating a new Govee key invalidates earlier keys for that account. After setting it, call `devices` through the portal for a read-only check.

## Check and deploy

Use the root Nix development shell. It links Nix-built dependencies into this directory. After dependency changes, stage the package manifests and re-enter the shell (or run `direnv reload`). Keep the Vite plugin compatible with the build output version read by the pinned cf CLI.

```sh
nix develop
cd mcp/govee
cf workers types
npm run check
npm test
npm run test:worker
cf deploy
```

The Worker test builds the bundle and runs it in Miniflare with local signing keys and simulated Govee responses. Neither test command needs live credentials.

Normal deploys require `GOVEE_API_KEY`. Only for a new Worker, after setting up Access and its audience, use `cf deploy --mode bootstrap` once and then run the key command. Without the secret, skill reads and tool discovery work but live device requests fail before contacting Govee.

The portal, service token and Access policies are managed in Cloudflare, not by `cf deploy`. Rotate the service token before it expires, and update the stored Govee server headers in the portal. Never copy the token into Worker code.
