import { bindings, defineConfig, exports } from "cf/config";
import * as entrypoint from "./src/index.ts" with { type: "cf-worker" };

export default defineConfig({
  worker: ({ mode }) => ({
    name: "govee-mcp",
    entrypoint,
    compatibilityDate: "2026-11-13",
    domains: ["govee.nothuman.work"],
    workersDev: false,
    previewUrls: false,
    observability: { enabled: true },
    env: {
      ACCESS_TEAM_DOMAIN: bindings.text("nothumanlabs.cloudflareaccess.com"),
      ACCESS_AUD: bindings.text("57402ac8e00d429f4eb40c1008b9a546ffdf5ca5bb86f4b46fbe654f089b1824"),
      // A new Worker cannot receive a secret until it exists. Live calls fail closed without it.
      GOVEE_API_KEY: mode === "bootstrap" ? undefined : bindings.secret(),
    },
    exports: {
      LampIndex: exports.durableObject({ storage: "sqlite" }),
    },
  }),
});
