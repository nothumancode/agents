---
name: image-editing
description: Change existing images with an image model API called through curl, for example recolour or restyle, add, remove or replace objects or the background, extend the canvas, edit only a masked area, or combine several reference images into a new one. Use whenever the user supplies or points to an image and wants a changed version of it, or wants a new image built from reference pictures such as products, people or a style sample. To create an image from text alone, use image-generation.
---

# Image editing

You can edit images by sending them with a prompt to a provider's image API. Each provider has a script here that uploads the images and saves the result, and a reference with its parameters and a link to its live docs.

| Provider | Needs | Script | Reference |
|---|---|---|---|
| OpenAI | `OPENAI_API_KEY` | `scripts/openai-edit.sh` | `references/openai.md` |

`scripts/` and `references/` are in this skill's folder. Run a script with `bash` and its full path from the project's directory, so that output paths land in the project. The scripts need only bash, curl, jq and base64.

## How to edit

1. Use a provider whose key is set. If none is, tell the user which variable to set; never ask them to paste a key into the chat.
2. Have the input images as local files. Download a URL with curl first.
3. Write the prompt as an instruction about the images: say what to change and what must stay the same. With several inputs, say what to take from each.
4. Run the script, giving it time: a call can take up to two minutes.
   ```sh
   bash <skill folder>/scripts/openai-edit.sh -o assets/room-blue.png -p "Paint the walls cobalt blue. Keep the furniture and light unchanged." -i assets/room.png
   ```
   Repeat `-i` for more input images. Upload a mask or other file field as `mask=@mask.png`, and pass any other request field from the reference as `key=value`. The script prints the path of each file it writes.
5. If you can view images, compare the result with the input before you report it. Check that what should be unchanged is.
6. Give the user the file path and say what you ran.

## Keep in mind

- Write the result to a new file. Replace an original only when the user asks; the script refuses to overwrite.
- Every call is billed to the key's owner, and each input image adds cost. Draft with low quality first.
- Edits regenerate the whole image, so small details elsewhere can drift. Say so if the user needs pixel-exact preservation, which an image model does not promise.
- Models and parameters change often. When the API rejects a model or field, read the live docs linked in the reference rather than guessing.
- A project may have its own skill or notes that fix the model, size, style or output folder. Follow them.
