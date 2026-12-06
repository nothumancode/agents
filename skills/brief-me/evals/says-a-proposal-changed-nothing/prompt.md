---
tags: [skill-creator]
max_turns: 20
timeout_seconds: 600
allowed_tools: [Read, Glob, Grep, Skill, Write, Edit, Bash]
---

how would you speed up the nightly build? just tell me what you'd do, don't change anything yet

What you found when you looked:
- The build takes 19 minutes. 11 of them are `npm ci`, because the Docker layer that holds `node_modules` is rebuilt on every run.
- Keying that layer on `package-lock.json` should let most runs reuse it. You estimate this saves about 10 minutes. You have not measured it.
- You changed nothing.
