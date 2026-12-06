# OpenAI image generation

Checked against the docs on 2026-12-06. The docs win where they differ.

- API reference: https://developers.openai.com/api/reference/resources/images (Markdown: add `/index.md`)
- Guide, with prompting tips, sizes, SVG and GIF output: https://developers.openai.com/api/docs/guides/image-generation (Markdown: add `.md`)
- Pricing: https://developers.openai.com/api/docs/pricing#image-generation

## Request

`POST https://api.openai.com/v1/images/generations` with a JSON body and `Authorization: Bearer $OPENAI_API_KEY`. The script reads `OPENAI_BASE_URL` to use a proxy or a compatible gateway instead.

```sh
curl -sS https://api.openai.com/v1/images/generations \
  -H "Authorization: Bearer $OPENAI_API_KEY" -H "Content-Type: application/json" \
  -d '{"model": "gpt-image-2.6-flare", "prompt": "A cute baby sea otter", "size": "1024x1024"}' |
  jq -r '.data[0].b64_json' | base64 --decode > otter.png
```

## Models

`model` is required. GPT-Image-2.6 has two:

- `gpt-image-2.6-flare`: fast, for everyday images and iteration. The script's default.
- `gpt-image-2.6-sunburst`: for detailed work and precise edits.

Older ones still listed: `gpt-image-2.5-flare`, `gpt-image-2.5-sunburst`, `gpt-image-2`, `gpt-image-1.5`, `gpt-image-1-mini`, `chatgpt-image-latest`. `gpt-image-1` was shut down on 2026-10-23, and the DALL·E models and the variations endpoint are retired. An organisation may need API Organization Verification before GPT Image models work.

## Fields

| Field | Values | Notes |
|---|---|---|
| `prompt` | text, up to 32,000 characters | Required. Put style here; there is no `style` field for GPT Image models. |
| `size` | `auto` (default), `1024x1024`, `1536x1024`, `1024x1536`, or `WIDTHxHEIGHT` | Custom sizes: both sides multiples of 16, ratio between 1:3 and 3:1, no side over 3840, 655,360 to 8,294,400 pixels. |
| `quality` | `low`, `medium`, `high`, `xhigh`, `max`, `auto` (default) | `xhigh` and `max` on Sunburst and Flare only. `low` for drafts. |
| `complexity` | `low`, `medium`, `high` | Planning effort, separate from rendering quality. Defaults to `high` on 2.6. |
| `background` | `transparent`, `opaque`, `auto` (default) | Transparent needs `png` or `webp`. |
| `output_format` | `png` (default), `jpeg`, `webp`, `gif`, `svg` | The script sets it from the output file's extension. `jpeg` is fastest. |
| `output_compression` | 0 to 100 | `jpeg` and `webp` only. |
| `n` | 1 to 10 | Number of images. |
| `moderation` | `auto` (default), `low` | |
| `frame_count`, `frame_duration_ms` | 2 to 16 frames (default 9); 20 ms and up per frame (default 200) | `gif` only. Describe the motion and the loop in the prompt. |
| `svg` | `{"model": ..., "reasoning": {"effort": ...}}` | `svg` output only, and only if the project has SVG model selection; otherwise omit. SVG needs `n=1`. |
| `stream`, `partial_images` | | Server-sent events. The script does not handle them. |
| `safety_identifier` | up to 128 characters | A hashed id of your end user, for apps that serve other people. |

## Response

`data[].b64_json` holds each image as base64; GPT Image models never return URLs. For `svg` it decodes to SVG XML, for `gif` to the animation. `usage` gives input and output tokens. Errors come back as `{"error": {"message": ...}}` with a 4xx or 5xx status; a refused prompt is one of these.

## Cost and time

Output tokens cost $30 per million on GPT-Image-2.6 as of 2026-12. On 2026-12-06 a `low` quality 1024x1024 image from Flare used 824 output tokens, about $0.025. Higher quality and larger sizes use more. Complex prompts can take up to two minutes.
