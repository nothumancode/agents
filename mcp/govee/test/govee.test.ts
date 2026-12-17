import test from "node:test";
import assert from "node:assert/strict";
import { govee } from "../src/govee.ts";

const target = { sku: "H0000", device: "01" };
const command = { type: "devices.capabilities.on_off", instance: "powerSwitch", value: 0 };

test("sends only the intended payloads to the five Govee operations", async () => {
  const calls = [];
  const api = govee("fake", async (url, init) => {
    calls.push({ url, ...init });
    return Response.json({ code: 200, data: [], capability: { state: { status: "success" } } });
  });
  assert.deepEqual((await api.devices()).data, []);
  await api.state(target);
  await api.scenes(target, "dynamic");
  await api.scenes(target, "diy");
  await api.control(target, command);
  const paths = ["user/devices", "device/state", "device/scenes", "device/diy-scenes", "device/control"];
  const ids = new Set();
  calls.forEach((call, i) => {
    assert.equal(call.url, "https://openapi.api.govee.com/router/api/v1/" + paths[i]);
    assert.equal(call.method, i === 0 ? "GET" : "POST");
    assert.equal(call.headers["Govee-API-Key"], "fake");
    assert.equal(call.redirect, "manual");
    if (!i) return assert.equal(call.body, undefined);
    const { requestId, payload } = JSON.parse(call.body);
    assert.ok(requestId);
    ids.add(requestId);
    assert.deepEqual(payload, i === 4 ? { ...target, capability: command } : target);
  });
  assert.equal(ids.size, 4);
});

test("does not send without a key or forward error bodies and transport details", async () => {
  const api = response => govee("fake", async () => response);
  await assert.rejects(govee(undefined, () => assert.fail()).devices(), /GOVEE_API_KEY/);
  await assert.rejects(api(new Response("fake", { status: 401 })).devices(), { message: "Govee HTTP error 401" });
  await assert.rejects(api(Response.json({ code: 429, msg: "fake" })).devices(), { message: "Govee error: 429" });
  await assert.rejects(api(Response.json({ data: [{}] })).devices(), /device list/);
  await assert.rejects(govee("fake", async () => { throw Error("fake"); }).devices(), error => !error.message.includes("fake"));
  for (const body of [{}, { capability: { state: { status: "failed" } } }]) {
    await assert.rejects(api(Response.json(body)).control(target, command), /not confirmed/);
  }
});
