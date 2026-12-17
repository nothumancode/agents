interface AccessConfig {
  ACCESS_TEAM_DOMAIN: string;
  ACCESS_AUD: string;
}

type SigningKey = JsonWebKey & { kid: string };
let cached: { issuer: string; keys: SigningKey[]; until: number } | undefined;

async function signingKey(issuer: string, kid: string, send: typeof fetch) {
  if (!cached || cached.issuer !== issuer || cached.until <= Date.now()) {
    const response = await send(issuer + "/cdn-cgi/access/certs", {
      redirect: "manual",
      signal: AbortSignal.timeout(5000),
    });
    if (!response.ok) throw new Error("Access keys unavailable");
    const { keys } = await response.json<{ keys: SigningKey[] }>();
    if (!Array.isArray(keys) || !keys.length) throw new Error("Missing Access keys");
    cached = { issuer, keys, until: Date.now() + 300_000 };
  }
  return cached.keys.find(key => key.kid === kid && key.kty === "RSA");
}

function decode(part: string) {
  const base64 = part.replaceAll("-", "+").replaceAll("_", "/");
  return Uint8Array.from(atob(base64), char => char.charCodeAt(0));
}

// Trust the configured Access application, never an issuer or key URL from the request.
export async function authorized(token: string | null, config: AccessConfig, send = fetch) {
  if (!token || !config.ACCESS_AUD || !config.ACCESS_TEAM_DOMAIN) return false;
  try {
    const parts = token.split(".");
    if (parts.length !== 3) return false;
    const [header, body, signature] = parts;
    const decoder = new TextDecoder();
    const { alg, kid } = JSON.parse(decoder.decode(decode(header)));
    if (alg !== "RS256" || typeof kid !== "string" || !kid) return false;
    const issuer = "https://" + config.ACCESS_TEAM_DOMAIN;
    const jwk = await signingKey(issuer, kid, send);
    if (!jwk) return false;
    const key = await crypto.subtle.importKey(
      "jwk", jwk, { name: "RSASSA-PKCS1-v1_5", hash: "SHA-256" }, false, ["verify"],
    );
    const data = new TextEncoder().encode(header + "." + body);
    if (!await crypto.subtle.verify("RSASSA-PKCS1-v1_5", key, decode(signature), data)) return false;

    const { aud, iss, exp, nbf } = JSON.parse(decoder.decode(decode(body)));
    const now = Date.now() / 1000;
    return iss === issuer && (Array.isArray(aud) ? aud.includes(config.ACCESS_AUD) : aud === config.ACCESS_AUD)
      && Number.isFinite(exp) && exp > now
      && (nbf === undefined || (Number.isFinite(nbf) && nbf <= now));
  } catch {
    return false;
  }
}
