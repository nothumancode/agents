import test from "node:test";
import assert from "node:assert/strict";
import { lights, merge, remember, resolve } from "../src/lamp-index.ts";

const light = { type: "devices.types.light", sku: "H0000", device: "01", deviceName: "Desk" };
const second = { ...light, device: "02" };
const id = "H0000/01";
const other = "H0000/02";

test("retains preferences through absence and rename but not replacement", () => {
  const index = { version: 1, lamps: {} };
  assert.equal(merge(index, lights([light, { ...second, type: "fan" }])).length, 1);
  remember(index, { id, room: "Study", preset: { name: "read", settings: { brightness: 70, other: 1 } } });
  remember(index, { id, preset: { name: "read", settings: { brightness: 80 } } });
  assert.equal(merge(index, lights([second]))[0].room, null);
  const rows = merge(index, lights([{ ...light, deviceName: "Shelf" }]));
  assert.equal(resolve(rows, { room: "study" }).deviceName, "Shelf");
  assert.deepEqual(resolve(rows, {}).settings.read, { brightness: 80 });
  assert.throws(() => lights([light, light]), /Duplicate/);
});

test("never guesses a target, even with an absent default", () => {
  const index = { version: 1, lamps: {} };
  const live = lights([light, second]);
  merge(index, live);
  remember(index, { id, room: "Study", default: true });
  remember(index, { id: other, room: "Study" });
  const rows = merge(index, live);
  assert.equal(resolve(rows, {}, index.default).id, id);
  assert.equal(resolve(rows, { id: other }, index.default).id, other);
  assert.throws(() => resolve(rows, { name: "Desk" }, index.default), /Matched 2/);
  assert.throws(() => resolve(rows, { room: "study" }, index.default), /Matched 2/);
  assert.throws(() => resolve(rows, { room: "missing" }, index.default), /Matched 0/);
  assert.throws(() => resolve(rows, { id, name: "Desk" }), /one selector/);
  assert.throws(() => resolve(rows.slice(1), {}, index.default), /Matched 0/);
  remember(index, { id, default: false });
  assert.throws(() => resolve(rows, {}, index.default), /Matched 2/);
});

test("requires a discovered ID and a nonempty update", () => {
  const index = { version: 1, lamps: {} };
  merge(index, lights([light]));
  assert.throws(() => remember(index, { id: "__proto__", room: "Study" }), /Unknown/);
  assert.throws(() => remember(index, { id }), /Supply/);
  assert.throws(() => remember(index, { id, preset: { name: "test", settings: {} } }), /empty/);
});
