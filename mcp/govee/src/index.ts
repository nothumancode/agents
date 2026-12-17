import { DurableObject } from "cloudflare:workers";
import { createMcpHandler } from "@modelcontextprotocol/server";
import { authorized } from "./access.ts";
import { govee, type Device } from "./govee.ts";
import { lights, merge, remember, resolve, type Index, type Preference, type Selector } from "./lamp-index.ts";
import { loadSkills, server } from "./server.ts";

const files = import.meta.glob<string>("../skills/govee/**/*.{md,json}", {
  query: "?raw", import: "default", eager: true,
});
let catalog: ReturnType<typeof loadSkills> | undefined;

// One shared household. Synchronous SQLite-backed KV keeps each update atomic.
export class LampIndex extends DurableObject {
  private read(): Index {
    return this.ctx.storage.kv.get<Index>("index") ?? { version: 1, lamps: {} };
  }

  discover(devices: Device[], selector?: Selector) {
    const index = this.read();
    const live = lights(devices);
    const rows = merge(index, live);
    this.ctx.storage.kv.put("index", index);
    if (!selector) return rows;
    const row = resolve(rows, selector, index.default);
    return { ...live.get(row.id), ...row };
  }

  save(input: Preference) {
    const index = this.read();
    const result = remember(index, input);
    this.ctx.storage.kv.put("index", index);
    return result;
  }
}

export default {
  async fetch(request, env, ctx) {
    if (new URL(request.url).pathname !== "/mcp") return new Response("Not found", { status: 404 });
    if (!await authorized(request.headers.get("Cf-Access-Jwt-Assertion"), env)) {
      return new Response("Forbidden", { status: 403 });
    }

    catalog ??= loadSkills(Object.fromEntries(
      Object.entries(files).map(([path, text]) => [path.slice("../skills/".length), text]),
    ));
    const skills = await catalog;
    const index = ctx.exports.LampIndex.getByName("household");
    return createMcpHandler(() => server(govee(env.GOVEE_API_KEY), index, skills)).fetch(request);
  },
} satisfies ExportedHandler<Env>;
