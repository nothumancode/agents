import type { Device, Target } from "./govee.ts";

type Entry = {
  deviceName: string;
  room: string | null;
  settings: Record<string, Record<string, unknown>>;
};
export type Index = { version: 1; lamps: Record<string, Entry>; default?: string };
export type Selector = { id?: string; name?: string; room?: string };
export type Preference = {
  id: string;
  room?: string;
  preset?: { name: string; settings: Record<string, unknown> };
  default?: boolean;
};

type Lamp = Target & Entry & { id: string; default: boolean };

export function lights(devices: Device[]) {
  const live = new Map<string, Device>();
  for (const item of devices) {
    if (item.type !== "devices.types.light") continue;
    const id = item.sku + "/" + item.device;
    if (live.has(id)) throw new Error("Duplicate light identifier in discovery.");
    live.set(id, item);
  }
  return live;
}

// Keep absent devices in storage, but never include them in live results.
export function merge(index: Index, live: Map<string, Device>): Lamp[] {
  return Array.from(live, ([id, item]) => {
    const entry = index.lamps[id] ??= { deviceName: "", room: null, settings: {} };
    entry.deviceName = item.deviceName ?? "";
    return { id, sku: item.sku, device: item.device, ...entry, default: index.default === id };
  });
}

export function resolve(rows: Lamp[], selector: Selector, defaultId?: string) {
  const { id, name, room } = selector;
  if ([id, name, room].filter(value => value !== undefined).length > 1) {
    throw new Error("Choose only one selector: id, name or room.");
  }
  const matches = rows.filter(row => {
    if (name !== undefined) return row.deviceName === name;
    if (room !== undefined) return row.room?.toLowerCase() === room.trim().toLowerCase();
    const target = id ?? defaultId;
    return target === undefined || row.id === target;
  });
  if (matches.length !== 1) {
    throw new Error("Matched " + matches.length + " lights. Use lamps and select a unique live ID.");
  }
  return matches[0];
}

export function remember(index: Index, { id, room, preset, default: preferred }: Preference) {
  if (!Object.hasOwn(index.lamps, id)) throw new Error("Unknown lamp. Use lamps and copy its id.");
  if (!room && !preset && preferred === undefined) throw new Error("Supply a room, preset or default flag.");
  const entry = index.lamps[id];
  if (preset) {
    if (!Object.keys(preset.settings).length) throw new Error("Preset settings must not be empty.");
    entry.settings = { ...entry.settings, [preset.name]: preset.settings };
  }
  if (room) entry.room = room;
  if (preferred) index.default = id;
  if (preferred === false && index.default === id) delete index.default;
  return { id, ...entry, default: index.default === id };
}
