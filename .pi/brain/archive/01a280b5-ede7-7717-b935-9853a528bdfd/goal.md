# Goal
Serve this repo's skills (skills/*, plugins/*/skills/*) over MCP using the Skills extension (io.modelcontextprotocol/skills, SEP-2640),
from an upstream MCP server on Cloudflare, exposed to others through a Cloudflare MCP server portal, authenticated via Zero Trust (Access).
Source doc: https://developers.cloudflare.com/cloudflare-one/access-controls/ai-controls/mcp-portals/index.md

Constraints (user):
- Everything installed/managed by Nix (flake.nix devShell). Ask if anything is missing.
- cf CLI (in flake) is logged in to user's Cloudflare account; use it for deployments.
- AGENTS.md: confirm API endpoints / architecture choices with user before acting.

## User decisions (2nd message, 2026-12-16)
- Single entrypoint: existing portal portal.nothuman.work fronts all MCP servers the user deploys.
- portal.nothuman.work serves general skills (skills not belonging to an MCP server).
- govee becomes an MCP server at govee.nothuman.work/mcp (tools), with its skills served over that same server.
- Do NOT expose a skills-mcp or skills.nothuman.work MCP server.
- Code: my choice, but use Cloudflare features since hosted on Cloudflare.
- Portal access emails: tomas@nothuman.work, melissa@dogsittingmanchester.com
