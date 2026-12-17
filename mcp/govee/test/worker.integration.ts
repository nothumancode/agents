// Run after cf build. Only the local Worker runtime receives these test credentials.
import { test } from "node:test";
import assert from "node:assert/strict";
import { createHash, generateKeyPairSync, sign } from "node:crypto";
import { readFileSync } from "node:fs";
import { Miniflare, Response } from "miniflare";

test("built Worker: Access, skill discovery and reads, and persistent household preferences", async t => {
  const { publicKey, privateKey } = generateKeyPairSync("rsa", { modulusLength: 2048 });
  const encode = data => Buffer.from(JSON.stringify(data)).toString("base64url");
  const jwt = encode({ alg: "RS256", kid: "test" }) + "." + encode({
    aud: ["test-aud"], iss: "https://team.example", exp: Math.floor(Date.now() / 1000) + 300,
  });
  const token = jwt + "." + sign("sha256", Buffer.from(jwt), privateKey).toString("base64url");
  const bundle = ".cloudflare/output/v0/workers/default/";
  const config = JSON.parse(readFileSync(bundle + "worker.config.json", "utf8"));
  const { mainModule } = config.manifest;
  const mf = new Miniflare({ workers: [{
    config: {
      name: config.name,
      compatibilityDate: config.compatibilityDate,
      manifest: { mainModule, modules: {
        [mainModule]: { type: "esm", contents: readFileSync(bundle + "bundle/" + mainModule, "utf8") },
      } },
      env: {
        ACCESS_TEAM_DOMAIN: { type: "text", value: "team.example" },
        ACCESS_AUD: { type: "text", value: "test-aud" },
        GOVEE_API_KEY: { type: "text", value: "test-key" },
      },
      exports: config.exports,
    },
    dev: { outboundService: { type: "fetcher", handler: async request => {
      if (request.url === "https://team.example/cdn-cgi/access/certs") {
        return Response.json({ keys: [{ ...publicKey.export({ format: "jwk" }), kid: "test" }] });
      }
      assert.equal(request.url, "https://openapi.api.govee.com/router/api/v1/user/devices");
      assert.equal(request.headers.get("Govee-API-Key"), "test-key");
      return Response.json({ data: [{ type: "devices.types.light", sku: "H0000", device: "01", deviceName: "Desk" }] });
    } } },
  }] });
  t.after(() => mf.dispose());
  const url = "https://govee.example/mcp";
  assert.equal((await mf.dispatchFetch(url)).status, 403);
  async function rpc(method, params = {}) {
    const response = await mf.dispatchFetch(url, {
      method: "POST",
      headers: {
        "Cf-Access-Jwt-Assertion": token,
        "Content-Type": "application/json",
        Accept: "application/json, text/event-stream",
        "MCP-Protocol-Version": "2025-11-25",
      },
      body: JSON.stringify({ jsonrpc: "2.0", id: 1, method, params }),
    });
    const body = await response.text();
    assert.equal(response.status, 200, body.slice(0, 300));
    const data = body.split("\n").find(line => line.startsWith("data: "));
    const message = JSON.parse(data ? data.slice(6) : body);
    assert.ok(!message.error && !message.result.isError, body.slice(0, 500));
    return message.result;
  }
  const { capabilities } = await rpc("initialize", {
    protocolVersion: "2025-11-25", capabilities: {}, clientInfo: { name: "test", version: "1" },
  });
  assert.ok(capabilities.extensions["io.modelcontextprotocol/skills"]);
  const { skills } = await rpc("skills/list");
  assert.deepEqual(skills.map(s => s.frontmatter.name), ["govee"]);
  const { skill } = await rpc("skills/get", { uri: skills[0].uri });
  assert.equal(skill.resources.length, 4);
  for (const { uri, digest } of skill.resources) {
    const { contents: [file] } = await rpc("resources/read", { uri });
    const bytes = file.text !== undefined ? Buffer.from(file.text) : Buffer.from(file.blob, "base64");
    assert.equal("sha256:" + createHash("sha256").update(bytes).digest("hex"), digest);
    assert.deepEqual(bytes, readFileSync(uri.replace("skill://", "skills/")));
  }
  const { tools } = await rpc("tools/list");
  assert.deepEqual(tools.map(tool => tool.name).sort(), ["control", "devices", "lamp", "lamps", "remember", "scenes", "state"]);
  const tool = async (name, args = {}) => JSON.parse((await rpc("tools/call", { name, arguments: args })).content[0].text);
  const [lamp] = await tool("lamps");
  assert.equal(lamp.id, "H0000/01");
  await tool("remember", { id: lamp.id, room: "Study", default: true });
  assert.equal((await tool("lamp", { room: "study" })).default, true);
});
