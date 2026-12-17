# Tasks
Plan (user msg 2): govee -> MCP server govee.nothuman.work/mcp (tools + govee skill over MCP), behind Access; add to existing portal portal.nothuman.work; portal policy emails tomas@nothuman.work, melissa@dogsittingmanchester.com. GOVEE_API_KEY via Cloudflare secret (user populates).
- [ ] Toolchain test: cf deploy with cloudflare.config.ts + Nix-managed node_modules (importNpmLock)
- [ ] mcp/govee: Worker (official MCP SDK v2.5 createMcpHandler + ext/skills memorySkillFiles), Access JWT check, Govee client, Durable Object (SQLite) lamp index, tools
- [ ] Rewrite govee SKILL.md for tools; move references; remove skills/govee (incl. committed .direnv)
- [ ] Local tests
- [ ] Deploy: custom domain govee.nothuman.work, workers_dev off, secret GOVEE_API_KEY (ask user to set)
- [ ] Access: service token `mcp-portal`, policy for upstream self-hosted app on govee.nothuman.work; register MCP server (bearer custom headers); Access app type mcp policy; portal policy `portal:users`; add server to portal
- [ ] E2E verify
- [ ] ASK user: general skills need an upstream (portal cannot host skills). Recommend internal-only upstream reachable only via portal.
- [x] (2026-12-16) mcp/govee/package.json + package-lock.json (deps: @modelcontextprotocol/server 2.5.0, zod 4.6.7; dev: @cloudflare/vite-plugin 2.1.1, cf 1.0.0-beta.32, typescript 5.9.3, vite 8.4.4). flake.nix: packages.govee-mcp-node-modules via pkgs.importNpmLock.buildNodeModules, devShell adds nodejs + shellHook symlink mcp/govee/node_modules. nix build OK -> /nix/store/91zdkbfw...-govee-mcp-node-modules-0.0.0
Design (decided, mention to user): upstream auth = Access self-hosted app on govee.nothuman.work, non_identity policy w/ new service token `mcp-portal`; MCP server auth_type bearer custom headers CF-Access-Client-Id/Secret; Worker verifies Cf-Access-Jwt-Assertion (WebCrypto RS256, JWKS nothumanlabs.cloudflareaccess.com/cdn-cgi/access/certs, aud). Lamp index -> SQLite Durable Object (single "household"). GOVEE_API_KEY = bindings.secret(). Skill files embedded via import.meta.glob ?raw, SkillCatalog.load(memorySkillFiles). Tools: devices, lamps, lamp, remember, state, scenes(kind), control. Move skills/govee -> mcp/govee/skills/govee (rewrite for tools), delete scripts/tests/flake/.direnv from git.
General skills on portal: portal cannot host skills; needs an upstream. ASK user at end.
- [x] Moved skill: git mv skills/govee/{SKILL.md,references/guide.md,openapi.json,supported-models.md} -> mcp/govee/skills/govee/; git rm --cached rest of skills/govee (56,076 staged deletions incl .direnv); working dir skills/govee removed (needed chmod -R u+w). events.md (MQTT, needs key) dropped. scripts/lamps.py, test_lamps.py, flake.nix deleted (logic to port into Worker).
- NEXT: write mcp/govee code (see design + code plan in learnings.md), tsc check, node tests, build.
