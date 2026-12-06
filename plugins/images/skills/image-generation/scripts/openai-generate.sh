#!/usr/bin/env bash
# Generate images from a text prompt with the OpenAI Images API.
# Needs bash, curl, jq and base64, and OPENAI_API_KEY in the environment.
set -euo pipefail

usage() {
  cat <<'EOF'
Usage: openai-generate.sh -o OUT -p PROMPT [key=value ...]

  -o OUT     File to write, e.g. out/fox.png. Its extension sets output_format
             unless you pass one. With n>1 the files are OUT-1, OUT-2, ...
  -p PROMPT  What to draw. Use -p - to read the prompt from standard input.
  key=value  Any other request field from the API reference, sent as is.
             Values that parse as JSON (2, true, {"a":1}) are sent as JSON.
             Examples: size=1536x1024 quality=high background=transparent n=2

Default model: gpt-image-2.6-flare (override with model=...).
Env: OPENAI_API_KEY (required), OPENAI_BASE_URL (default https://api.openai.com/v1).
Prints the path of each file written. Never overwrites an existing file.
EOF
}

die() { echo "openai-generate: $*" >&2; exit 1; }

out="" prompt="" params=()
while [ $# -gt 0 ]; do
  case $1 in
    -o) [ $# -ge 2 ] || die "-o needs a value"; out=$2; shift 2 ;;
    -p) [ $# -ge 2 ] || die "-p needs a value"; prompt=$2; shift 2 ;;
    -h|--help) usage; exit 0 ;;
    *=*) params+=("$1"); shift ;;
    *) usage >&2; die "unknown argument: $1" ;;
  esac
done
[ "$prompt" = "-" ] && prompt=$(cat)
[ -n "$out" ] && [ -n "$prompt" ] || { usage >&2; die "-o and -p are required"; }
[ -n "${OPENAI_API_KEY:-}" ] || die "OPENAI_API_KEY is not set"
for tool in curl jq base64; do command -v "$tool" >/dev/null || die "needs $tool"; done
case ${out##*/} in *.?*) ext=${out##*.} ;; *) die "-o needs a file extension, e.g. .png" ;; esac

body=$(jq -n --arg prompt "$prompt" '{model: "gpt-image-2.6-flare", prompt: $prompt}')
for kv in ${params[@]+"${params[@]}"}; do
  body=$(jq --arg k "${kv%%=*}" --arg v "${kv#*=}" '.[$k] = ($v | try fromjson catch $v)' <<<"$body")
done
[ "$(jq '.stream == true' <<<"$body")" = false ] || die "streaming is not supported here"
case $(tr '[:upper:]' '[:lower:]' <<<"$ext") in
  jpg|jpeg) format=jpeg ;; webp|gif|svg|png) format=$(tr '[:upper:]' '[:lower:]' <<<"$ext") ;; *) format="" ;;
esac
[ -z "$format" ] || body=$(jq --arg f "$format" '.output_format //= $f' <<<"$body")

# Work out every output path before paying for the call.
n=$(jq '.n // 1' <<<"$body") paths=()
if [ "$n" -eq 1 ]; then paths=("$out"); else
  i=1; while [ "$i" -le "$n" ]; do paths+=("${out%.*}-$i.$ext"); i=$((i + 1)); done
fi
for p in "${paths[@]}"; do [ ! -e "$p" ] || die "$p exists; choose another -o"; done

resp=$(mktemp) && trap 'rm -f "$resp"' EXIT
status=$(curl -sS -o "$resp" -w '%{http_code}' \
  "${OPENAI_BASE_URL:-https://api.openai.com/v1}/images/generations" \
  -H @<(printf 'Authorization: Bearer %s\n' "$OPENAI_API_KEY") \
  -H 'Content-Type: application/json' \
  --data-binary @- <<<"$body")
if [ "$status" != 200 ]; then
  msg=$(jq -r '.error.message // empty' "$resp" 2>/dev/null || true)
  die "HTTP $status: ${msg:-$(head -c 500 "$resp")}"
fi

count=$(jq '.data | length' "$resp")
[ "$count" -gt 0 ] || die "no image in response: $(head -c 500 "$resp")"
mkdir -p "$(dirname "$out")"
i=0
while [ "$i" -lt "$count" ] && [ "$i" -lt "${#paths[@]}" ]; do
  jq -r ".data[$i].b64_json" "$resp" | base64 --decode > "${paths[$i]}"
  echo "${paths[$i]}"
  i=$((i + 1))
done
jq -r '.usage // empty | "tokens: \(.input_tokens) in, \(.output_tokens) out"' "$resp" >&2
