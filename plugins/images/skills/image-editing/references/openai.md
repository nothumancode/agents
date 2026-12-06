# OpenAI image editing

Checked against the docs on 2026-12-06. The docs win where they differ.

- API reference: https://developers.openai.com/api/reference/resources/images (Markdown: add `/index.md`)
- Guide, with references, masks, markup, SVG and GIF output: https://developers.openai.com/api/docs/guides/image-generation#edit-images (Markdown: drop the anchor and add `.md`)
- Pricing: https://developers.openai.com/api/docs/pricing#image-generation

## Request

`POST https://api.openai.com/v1/images/edits` with `Authorization: Bearer $OPENAI_API_KEY`. The script reads `OPENAI_BASE_URL` to use a proxy or a compatible gateway instead. Two body forms:

- **Multipart**, for local files; the script uses this. Each input is an `image[]` file field.
  ```sh
  curl -sS https://api.openai.com/v1/images/edits -H "Authorization: Bearer $OPENAI_API_KEY" \
    -F model=gpt-image-2.6-sunburst -F "image[]=@lotion.png" -F "image[]=@soap.png" \
    --form-string 'prompt=A gift basket holding both items' |
    jq -r '.data[0].b64_json' | base64 --decode > basket.png
  ```
- **JSON**, for images already online or uploaded: `"images": [{"image_url": "https://... or data:image/png;base64,..."}]` or `[{"file_id": "file-..."}]`; `mask` and `markup` take the same object.

## Models

Without `model` the API uses `gpt-image-2.6-sunburst`, which is meant for precise edits; the script sends the same default. `gpt-image-2.6-flare` is faster for iteration. Older ones: `gpt-image-2.5-sunburst`, `gpt-image-2.5-flare`, `gpt-image-2`, `gpt-image-1.5`, `gpt-image-1-mini`. `gpt-image-1` was shut down on 2026-10-23. The variations endpoint is retired; ask an edit for a variation instead.

## Fields

| Field | Values | Notes |
|---|---|---|
| `prompt` | text, up to 32,000 characters | Required. |
| `image[]` | 1 to 16 PNG, JPEG or WebP files | Required. A mask or markup applies to the first. |
| `mask` | PNG with an alpha channel | Fully transparent pixels mark where to edit. Same size and format as the first image. A guide, not an exact boundary. |
| `markup` | transparent PNG the size of the first image | Drawn circles, arrows or notes that point at what to change; say in the prompt to remove them. GPT-Image-2.5 and later. Not with `mask`. |
| `size` | `auto` (default), `1024x1024`, `1536x1024`, `1024x1536`, or `WIDTHxHEIGHT` | With `auto` the output may differ from the input size: a 1024x1024 input came back 1254x1254. Pass the input's size to keep it. Same custom-size limits as generation. |
| `quality` | `low`, `medium`, `high`, `xhigh`, `max`, `auto` (default) | `xhigh` and `max` on Sunburst and Flare only. |
| `input_fidelity` | `low`, `high` | How closely to keep faces and features. `gpt-image-1.5`; `gpt-image-1-mini` takes only `low`. Omit for `gpt-image-2` and later. |
| `complexity` | `low`, `medium`, `high` | Planning effort, separate from quality. |
| `background` | `transparent`, `opaque`, `auto` (default) | Transparent needs `png` or `webp`. |
| `output_format` | `png` (default), `jpeg`, `webp`, `gif`, `svg` | The script sets it from the output file's extension. |
| `output_compression` | 0 to 100 | `jpeg` and `webp` only. |
| `n` | 1 to 10 | |
| `moderation` | `auto` (default), `low` | |
| `frame_count`, `frame_duration_ms` | as for generation | `gif` only; the inputs guide the animation. |
| `svg[model]` | | `svg` output only, if the project has SVG model selection. |
| `stream`, `partial_images` | | Server-sent events. The script does not handle them. |

## Response

Same as generation: `data[].b64_json` holds each image as base64, `usage` the tokens, and errors come back as `{"error": {"message": ...}}`.

## Cost and time

Input images are billed as input tokens, and output tokens cost $30 per million on GPT-Image-2.6 as of 2026-12. On 2026-12-06 a `low` quality edit of one 1024x1024 image with Sunburst used 1,052 input and 962 output tokens, about $0.03 for the output alone. Complex edits can take up to two minutes.
