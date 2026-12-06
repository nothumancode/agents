---
name: image-generation
description: Create new images from a text prompt by calling an image model API with curl. Use whenever a task needs a picture that does not exist yet, such as an illustration, icon, logo draft, mockup, texture, sprite, placeholder or animated GIF, or the user asks to make, draw, render or generate an image. To change an existing image or build one from reference images, use image-editing.
---

# Image generation

You can make images by calling a provider's image API. Each provider has a script here that sends the request and saves the files, and a reference with its parameters and a link to its live docs.

| Provider | Needs | Script | Reference |
|---|---|---|---|
| OpenAI | `OPENAI_API_KEY` | `scripts/openai-generate.sh` | `references/openai.md` |

`scripts/` and `references/` are in this skill's folder. Run a script with `bash` and its full path from the project's directory, so that output paths land in the project. The scripts need only bash, curl, jq and base64.

## How to generate

1. Use a provider whose key is set. If none is, tell the user which variable to set; never ask them to paste a key into the chat.
2. Write a full prompt. The model sees only the prompt, not the conversation: state the subject, style, composition, colours, any exact text to render and anything to leave out.
3. Run the script, giving it time: a call can take up to two minutes.
   ```sh
   bash <skill folder>/scripts/openai-generate.sh -o assets/fox.png -p "A red fox in fresh snow, watercolour" size=1536x1024 quality=high
   ```
   Any request field from the reference can be passed as `key=value`. The script prints the path of each file it writes.
4. If you can view images, look at the result before you report it. When it misses, adjust the prompt and run again, or fix a part of it with image-editing.
5. Give the user the file path and say what you ran.

## Keep in mind

- Every call is billed to the key's owner, more for higher quality and larger sizes. Draft with low quality, then make the final at the quality the use needs.
- Save where the user or project expects images, not in a temporary folder, and keep earlier attempts unless asked to remove them.
- Models and parameters change often. When the API rejects a model or field, read the live docs linked in the reference rather than guessing.
- A project may have its own skill or notes that fix the model, size, style or output folder. Follow them.
