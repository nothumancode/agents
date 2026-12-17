#!/usr/bin/env bash
# Send the key to cf through stdin, not command arguments, shell history or a file.
set +x
set -euo pipefail
unset key
IFS= read -r -s -p 'Govee API key: ' key
printf '\n' >&2
[[ $key == *[![:space:]]* ]] || { echo 'No key supplied.' >&2; exit 1; }
printf %s "$key" | node --input-type=module -e '
  import { readFileSync } from "node:fs";
  process.stdout.write(JSON.stringify({
    name: "GOVEE_API_KEY", type: "secret_text", text: readFileSync(0, "utf8")
  }));
' | cf workers secrets update GOVEE_API_KEY --worker govee-mcp --body @/dev/stdin > /dev/null
echo 'Updated GOVEE_API_KEY on govee-mcp.'
