# Learnings

## Account facts (verified 2026-12-16 via cf CLI, read-only)
- cf CLI 1.0.0-beta.32 logged in (OAuth) as rodat.human@gmail.com, account ada9bba8fd0d83c832a585517b6b3ea4. Full scopes.
- Team domain: nothumanlabs.cloudflareaccess.com. IdPs: onetimepin 2adfa985-..., Google 8d35e1d6-..., Clerk OIDC 39dc46f5-...
- Zones (free): nothuman.work, thehuman.sh, tomasroda.com, strawbery.dev, astrodog.work, thelioness.uk, dogsittingmanchester.com
- Existing MCP portal id `portal` at portal.nothuman.work (code_mode opt_in) with server `brain` (unauthenticated workers.dev). Portal Access app has NO policies. Server `browser` (bearer, status error 530) not in portal.
- Imagine app (imagine.nothuman.work) uses Access managed OAuth with DCR allowed_uris for claude/chatgpt.
- cf commands: `cf mcp portals|servers create/update/list`, `cf zero-trust access applications|policies|service-tokens ...`, `cf deploy` (Workers), `cf zones list`. Output: first line result_info, rest JSON (use `sed 1d | jq`).
- Skills ext spec: /tmp/skills-spec.mdx (raw from github modelcontextprotocol/ext-skills specification/beta/skills.mdx). skills/list, skills/get required; resources capability required; ttlMs+cacheScope+resultType "complete" required.
- Portal: skills advertised in initialize (2025-11-25) and server/discover (2026-07-28); portal prefixes URIs with server id: skill://<server-id>/<skill>/SKILL.md; no resources/directory/read.

## Portal + skills (verified)
- Portal only passes through skills from upstream servers (changelog 2026-12-14, docs). Portal API has no skills field. => "general skills" at portal need an upstream server. OPEN QUESTION to user (they said no skills-mcp/skills.nothuman.work).
- Existing brain server: unauthenticated public workers.dev URL, its Access app has no policy (hidden in portal). Flag to user; out of scope.

## SDK facts
- @modelcontextprotocol/server 2.5.0 (v2): exports createMcpHandler (web-standard, Workers OK), ./ext/skills (SkillCatalog.load(memorySkillFiles(record)).attach(mcpServer), skillEntry), ./validators/cf-worker. deps: zod ^4, @modelcontextprotocol/core.
- agents 0.37.0 peers @modelcontextprotocol/server 2.4.0 exact; big peer list. Decided: use official SDK directly, not agents.
- npm wrangler 4.175.0; nixpkgs wrangler 4.168.0; npm cf 1.1.0 vs nixpkgs cf 1.0.0-beta.32.
- cf deploy needs cloudflare.config.ts; build delegated to vite plugin or wrangler from package.json deps; `--prebuilt` deploys .cloudflare/output/v1.
- cloudflare.config.ts: `import { bindings, defineConfig, exports, triggers } from "cf/config"`; needs npm devDep `cf`, package.json "type":"module", Node (not Bun). worker fields: name, compatibilityDate, entrypoint (import * as entrypoint from "./src/index.ts" with { type: "cf-worker" }), domains, env (bindings.secret(), bindings.durableObject(), bindings.rateLimit(), bindings.secretsStoreSecret()), exports, observability, workersDev, previewUrls. `cf workers types` writes .cloudflare/types.

## Code plan for mcp/govee (not yet written as of handoff)
- Files: cloudflare.config.ts, vite.config.ts (cloudflare() plugin), tsconfig.json (allowImportingTsExtensions, noEmit, types vite/client, include .cloudflare/types), src/index.ts (fetch: /mcp -> access check -> createMcpHandler; export class LampIndex extends DurableObject), src/access.ts (RS256 verify via WebCrypto, JWKS https://<team>/cdn-cgi/access/certs, check aud/iss/exp/nbf, cache JWKS), src/govee.ts (base https://openapi.api.govee.com/router/api/v1/; GET user/devices; POST device/{state,scenes,diy-scenes,control} body {requestId, payload:{sku,device,capability?}}; header Govee-API-Key; AbortSignal.timeout(20000); error if .code!=null&&!=200; control error if capability.state.status!='success'; never leak key), src/lamp-index.ts (pure port of lamps.py: lights(), merge(), resolve(selector, default), remember(); index {version:1, lamps:{}, default?}), src/server.ts (McpServer factory, zod schemas, tools devices/lamps/lamp/remember(+default flag)/state/scenes(kind dynamic|diy)/control; SkillsExtension.load(memorySkillFiles(files),{cacheHint:{ttlMs:300000,cacheScope:'private'}}) lazily cached; attach per server), skills embedded via import.meta.glob('../skills/**/*',{query:'?raw',import:'default',eager:true}).
- cf config API: exports.durableObject({storage:"sqlite"}); in worker use ctx.exports.LampIndex (own exports; or bindings.durableObject({worker, exportName})). domains:["govee.nothuman.work"], workersDev:false, previewUrls:false, observability:{enabled:true}, env: GOVEE_API_KEY bindings.secret(), ACCESS_TEAM_DOMAIN text, ACCESS_AUD text (get from Access app after creating it). bindings.secret() may make deploy require secret: check.
- MCP SDK: import { McpServer, createMcpHandler } from "@modelcontextprotocol/server"; skills from "@modelcontextprotocol/server/ext/skills" (SkillsExtension.load, memorySkillFiles); cf-worker validator "@modelcontextprotocol/server/validators/cf-worker" (CfWorkerJsonSchemaValidator) maybe needed for workerd (ajv eval disallowed). registerTool(name,{title,description,inputSchema: z.object(...),annotations}, cb). createMcpHandler(factory,{legacy:'stateless'}).fetch(request).
- Node 24 type stripping for tests: `node --test test/*.test.ts`; pure modules must not import cloudflare:workers.
- Avoid big outputs: never `head` git status of skills/govee; d.ts greps print huge single lines.
