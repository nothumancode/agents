#!/usr/bin/env bash
# Edit images, or make a new image from reference images, with the OpenAI Images API.
# Needs bash, curl, jq and base64, and OPENAI_API_KEY in the environment.
set -euo pipefail

usage() {
  cat <<'EOF'
Usage: openai-edit.sh -o OUT -p PROMPT -i IMAGE [-i IMAGE ...] [key=value ...]

  -o OUT     File to write, e.g. out/room-blue.png. Its extension sets
             output_format unless you pass one. With n>1: OUT-1, OUT-2, ...
  -p PROMPT  The change to make. Use -p - to read it from standard input.
  -i IMAGE   A local input image (PNG, JPEG or WebP). Repeat for up to 16;
             a mask or markup applies to the first.
  key=@FILE  Upload a file field, e.g. mask=@mask.png or markup=@circle.png
  key=value  Any other request field from the API reference, sent as a form
             field. Examples: quality=high size=1536x1024 n=2 svg[model]=...

Default model: gpt-image-2.6-sunburst (override with model=...).
Env: OPENAI_API_KEY (required), OPENAI_BASE_URL (default https://api.openai.com/v1).
Prints the path of each file written. Never overwrites an existing file.
EOF
}

die() { echo "openai-edit: $*" >&2; exit 1; }

# A curl -F file field with a quoted filename and a content type from its extension.
file_field() {
  [ -f "$2" ] && [ -r "$2" ] || die "cannot read $2"
  local type=""
  case $(tr '[:upper:]' '[:lower:]' <<<"${2##*.}") in
    png) type=";type=image/png" ;; jpg|jpeg) type=";type=image/jpeg" ;; webp) type=";type=image/webp" ;;
  esac
  printf '%s=@"%s"%s' "$1" "$2" "$type"
}

out="" prompt="" model="gpt-image-2.6-sunburst" n=1 format="" stream=false images=0 form=()
while [ $# -gt 0 ]; do
  case $1 in
    -o) [ $# -ge 2 ] || die "-o needs a value"; out=$2; shift 2 ;;
    -p) [ $# -ge 2 ] || die "-p needs a value"; prompt=$2; shift 2 ;;
    -i) [ $# -ge 2 ] || die "-i needs a value"
        f=$(file_field 'image[]' "$2") || exit 1; form+=(-F "$f"); images=$((images + 1)); shift 2 ;;
    -h|--help) usage; exit 0 ;;
    model=*) model=${1#*=}; shift ;;
    *=@*) f=$(file_field "${1%%=*}" "${1#*=@}") || exit 1; form+=(-F "$f"); shift ;;
    *=*)
      case ${1%%=*} in
        n) n=${1#*=} ;; output_format) format=${1#*=} ;; stream) stream=${1#*=} ;;
      esac
      form+=(--form-string "$1"); shift ;;
    *) usage >&2; die "unknown argument: $1" ;;
  esac
done
[ "$prompt" = "-" ] && prompt=$(cat)
[ -n "$out" ] && [ -n "$prompt" ] || { usage >&2; die "-o and -p are required"; }
[ "$images" -gt 0 ] || { usage >&2; die "at least one -i IMAGE is required"; }
[ "$stream" != true ] || die "streaming is not supported here"
[ -n "${OPENAI_API_KEY:-}" ] || die "OPENAI_API_KEY is not set"
for tool in curl jq base64; do command -v "$tool" >/dev/null || die "needs $tool"; done
case ${out##*/} in *.?*) ext=${out##*.} ;; *) die "-o needs a file extension, e.g. .png" ;; esac
if [ -z "$format" ]; then
  case $(tr '[:upper:]' '[:lower:]' <<<"$ext") in
    jpg|jpeg) form+=(--form-string output_format=jpeg) ;;
    png|webp|gif|svg) form+=(--form-string "output_format=$(tr '[:upper:]' '[:lower:]' <<<"$ext")") ;;
  esac
fi

# Work out every output path before paying for the call.
paths=()
if [ "$n" -eq 1 ]; then paths=("$out"); else
  i=1; while [ "$i" -le "$n" ]; do paths+=("${out%.*}-$i.$ext"); i=$((i + 1)); done
fi
for p in "${paths[@]}"; do [ ! -e "$p" ] || die "$p exists; choose another -o"; done

resp=$(mktemp) && trap 'rm -f "$resp"' EXIT
status=$(curl -sS -o "$resp" -w '%{http_code}' \
  "${OPENAI_BASE_URL:-https://api.openai.com/v1}/images/edits" \
  -H @<(printf 'Authorization: Bearer %s\n' "$OPENAI_API_KEY") \
  --form-string "model=$model" \
  --form-string "prompt=$prompt" \
  "${form[@]}")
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
