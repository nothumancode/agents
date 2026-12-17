import { McpServer } from "@modelcontextprotocol/server";
import { SkillsExtension, memorySkillFiles } from "@modelcontextprotocol/server/ext/skills";
import { z } from "zod";
import type { govee } from "./govee.ts";
import type { LampIndex } from "./index.ts";

export function loadSkills(files: Record<string, string>) {
  return SkillsExtension.load(memorySkillFiles(files), {
    cacheHint: { ttlMs: 300_000, cacheScope: "private" },
    strict: true,
  });
}

const text = z.string().trim().min(1);
const target = { sku: text, device: text };
const readOnly = { readOnlyHint: true };
function result(value: unknown) {
  return { content: [{ type: "text" as const, text: JSON.stringify(value) }] };
}

export function server(api: ReturnType<typeof govee>, index: DurableObjectStub<LampIndex>, skills: SkillsExtension) {
  const mcp = new McpServer({ name: "govee", version: "1.0.0" });
  skills.attach(mcp);

  mcp.registerTool("devices", {
    description: "List all Govee devices with live capability definitions and allowed values.",
    inputSchema: z.strictObject({}),
    annotations: readOnly,
  }, async () => result(await api.devices()));

  mcp.registerTool("lamps", {
    description: "Refresh the household lamp index and list live lights with IDs, rooms, presets and default.",
    inputSchema: z.strictObject({}),
    annotations: readOnly,
  }, async () => result(await index.discover((await api.devices()).data)));

  mcp.registerTool("lamp", {
    description: "Resolve one live lamp with capabilities. Use one exact id, name or case-insensitive room. Omit for the default or sole light.",
    inputSchema: z.strictObject({ id: text.optional(), name: text.optional(), room: text.optional() }),
    annotations: readOnly,
  }, async selector => result(await index.discover((await api.devices()).data, selector)));

  mcp.registerTool("remember", {
    description: "Save a confirmed room, replace one named preset, or set/clear this lamp as the shared default. Does not control the device.",
    inputSchema: z.strictObject({
      id: text.describe("SKU/DEVICE from lamps"),
      room: text.optional(),
      preset: z.strictObject({ name: text, settings: z.record(text, z.json()) }).optional(),
      default: z.boolean().optional(),
    }),
    annotations: { readOnlyHint: false, idempotentHint: true, openWorldHint: false },
  }, async input => result(await index.save(input)));

  mcp.registerTool("state", {
    description: "Read device state. Check online first; offline values may be historical.",
    inputSchema: z.strictObject(target),
    annotations: readOnly,
  }, async input => result(await api.state(input)));

  mcp.registerTool("scenes", {
    description: "List dynamic or DIY scene options for one device. Use the whole selected option value.",
    inputSchema: z.strictObject({ ...target, kind: z.enum(["dynamic", "diy"]) }),
    annotations: readOnly,
  }, async ({ kind, ...input }) => result(await api.scenes(input, kind)));

  mcp.registerTool("control", {
    description: "Apply one advertised capability to a specific device. Verify readable settings with state.",
    inputSchema: z.strictObject({
      ...target,
      capability: z.strictObject({ type: text, instance: text, value: z.json() }),
    }),
    annotations: { readOnlyHint: false, destructiveHint: true },
  }, async ({ capability, ...input }) => result(await api.control(input, capability)));

  return mcp;
}
