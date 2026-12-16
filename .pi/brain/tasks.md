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
