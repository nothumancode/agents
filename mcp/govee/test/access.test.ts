import test from "node:test";
import assert from "node:assert/strict";
import { authorized } from "../src/access.ts";

const config = { ACCESS_TEAM_DOMAIN: "team.example", ACCESS_AUD: "govee" };
const issuer = "https://team.example";
const now = Math.floor(Date.now() / 1000);
const keys = await crypto.subtle.generateKey({
  name: "RSASSA-PKCS1-v1_5", modulusLength: 2048, publicExponent: new Uint8Array([1, 0, 1]), hash: "SHA-256",
}, true, ["sign", "verify"]);
const jwk = await crypto.subtle.exportKey("jwk", keys.publicKey);
const encoded = value => Buffer.from(JSON.stringify(value)).toString("base64url");
async function jwt(claims = {}, header = {}) {
  const data = encoded({ kid: "current", alg: "RS256", ...header }) + "." +
    encoded({ iss: issuer, aud: ["another", "govee"], exp: now + 300, nbf: now - 10, ...claims });
  const sig = await crypto.subtle.sign("RSASSA-PKCS1-v1_5", keys.privateKey, Buffer.from(data));
  return data + "." + Buffer.from(sig).toString("base64url");
}

test("checks the signature and application claims, fetching the trusted key set only once", async () => {
  const urls = [];
  const send = async url => {
    urls.push(url);
    return Response.json({ keys: [{ ...jwk, kid: "current" }] });
  };
  const verify = token => authorized(token, config, send);
  const valid = await jwt();
  assert.equal(await verify(valid), true);
  assert.equal(await verify(await jwt({ aud: "govee" })), true);
  for (const claims of [{ exp: now - 1 }, { exp: null }, { nbf: now + 300 }, { iss: "https://wrong.example" }, { aud: ["wrong"] }]) {
    assert.equal(await verify(await jwt(claims)), false);
  }
  const parts = valid.split(".");
  parts[1] = encoded({ iss: issuer, aud: ["govee"], exp: now + 900 });
  for (const invalid of [null, "bad", parts.join("."), await jwt({}, { alg: "none" }), await jwt({}, { kid: "unknown" })]) {
    assert.equal(await verify(invalid), false);
  }
  assert.deepEqual(urls, [issuer + "/cdn-cgi/access/certs"]);
});

test("missing audience and unavailable keys fail closed", async () => {
  const token = await jwt();
  const failed = async () => new Response(null, { status: 503 });
  assert.equal(await authorized(token, { ...config, ACCESS_AUD: "" }, failed), false);
  assert.equal(await authorized(token, { ...config, ACCESS_TEAM_DOMAIN: "other.example" }, failed), false);
});
