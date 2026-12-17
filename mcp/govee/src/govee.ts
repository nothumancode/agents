import { z } from "zod";

const base = "https://openapi.api.govee.com/router/api/v1/";
const device = z.looseObject({
  sku: z.string().trim().min(1),
  device: z.string().trim().min(1),
  type: z.string(),
  deviceName: z.string().nullish(),
});
const inventory = z.looseObject({ data: z.array(device) });

export type Device = z.infer<typeof device>;
export type Target = Pick<Device, "sku" | "device">;
export type Capability = { type: string; instance: string; value: unknown };

export function govee(key: string | undefined, send = fetch) {
  async function request(path: string, payload?: Target & { capability?: Capability }) {
    if (!key?.trim()) throw new Error("The Worker needs the GOVEE_API_KEY secret.");
    let response: Response;
    let body;
    try {
      response = await send(base + path, {
        method: payload ? "POST" : "GET",
        headers: { "Govee-API-Key": key, "Content-Type": "application/json" },
        body: payload && JSON.stringify({ requestId: crypto.randomUUID(), payload }),
        signal: AbortSignal.timeout(20_000),
        redirect: "manual",
      });
      if (response.ok) body = await response.json<{
        code?: number;
        capability?: { state?: { status?: string } };
      }>();
    } catch {
      // Do not relay request headers, exception text or an upstream error body to MCP.
      throw new Error("Govee did not return a valid response. Check state before retrying.");
    }
    if (!response.ok) throw new Error("Govee HTTP error " + response.status);
    if (!body || typeof body !== "object" || Array.isArray(body)) throw new Error("Invalid Govee response.");
    if (body.code != null && body.code !== 200) {
      throw new Error("Govee error: " + (Number.isInteger(body.code) ? body.code : "invalid code"));
    }
    if (payload?.capability && body.capability?.state?.status !== "success") {
      throw new Error("Control not confirmed by Govee. Check state before retrying.");
    }
    return body;
  }

  return {
    async devices() {
      const result = inventory.safeParse(await request("user/devices"));
      if (!result.success) throw new Error("Invalid Govee device list.");
      return result.data;
    },
    state: (target: Target) => request("device/state", target),
    scenes: (target: Target, kind: "dynamic" | "diy") =>
      request(kind === "diy" ? "device/diy-scenes" : "device/scenes", target),
    control: (target: Target, capability: Capability) => request("device/control", { ...target, capability }),
  };
}
