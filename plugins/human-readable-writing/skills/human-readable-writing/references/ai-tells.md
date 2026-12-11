# AI tells and their replacements

A tell is a habit that readers have learned to link with AI text. This catalogue draws on the public "Signs of AI writing" guide kept by Wikipedia's WikiProject AI Cleanup, on studies of word overuse and of the dense, noun-heavy style of language models (Juzek and Ward, 2025; Reinhart et al., 2025), and on the features measured by Clark, Martin and Mahowald (2026).

Two cautions from those sources apply here:

- No single item proves anything. People wrote all of these first. The signal is density and reflex.
- Lists of tell words go out of date as models change. The patterns of structure last longer than the vocabulary. Give them more attention.

Remove a tell because it costs the reader something: words without content, a claim to parse and discard, or lost trust.

## Contents

1. Words and phrases
2. Sentence patterns
3. Paragraph and document patterns
4. Formatting
5. Chat residue
6. Compression tells
7. Replacement traps

## 1. Words and phrases

| Tell | Do this |
|---|---|
| delve, tapestry, testament, realm, landscape, pivotal, crucial, vibrant, intricate, multifaceted, nuanced, holistic | Use the plain word, or delete. "A pivotal moment" becomes "a turning point" only if it was one |
| leverage, harness, unlock, elevate, foster, embark, navigate, streamline, empower | use, get, raise, encourage, start, handle, simplify, let |
| seamless, robust, cutting-edge, game-changing, ever-evolving | Say what the thing does: "recovers from a dropped connection without user action" |
| stands as, serves as, plays a vital role in, is a testament to | "is", or state the effect |
| honestly, genuinely, truly, frankly, really, to be clear | Delete. They imply that the other sentences are less sincere |
| moreover, furthermore, additionally, notably, importantly | Delete, or use and, also, but, so |
| it's worth noting that, it's important to remember that | Delete and state the thing |
| a rich history, a wide range of, a variety of, a myriad of | Give the number or the examples |
| Hedge stacks: "may potentially", "can often sometimes" | One hedge, placed on the claim that is uncertain |

## 2. Sentence patterns

**Contrast frame.** "It's not X. It's Y." / "not just X, but Y" / "This isn't about X — it's about Y." The writer denies a claim that nobody made in order to add weight to Y. State Y. Keep the contrast only when the reader is likely to believe X.

**Em dash for every aside or reveal.** Language models use em dashes more than most writers of the same genre, and in places where a comma, parentheses, a colon or a full stop is normal. Use those.

**Triplets by reflex.** "fast, simple, and reliable". Three items because three sounds complete. Give the number of items that exist. If there are two, write two.

**Trailing participle that interprets.** ", highlighting the need for ...", ", underscoring its importance", ", reflecting a broader trend". The clause tells the reader what to think and adds no fact. Delete it, or state the consequence as its own sentence with evidence.

**Question, then answer.** "The result? A 40% drop." / "Why does this matter? Because ..." State the result.

**Colon reveal.** "Here's the thing: ..." / "The catch: ..." Delete the announcement.

**False range.** "from X to Y" where X and Y are not the ends of any scale ("from startups to sunsets"). List the items.

**Vague authority.** "experts say", "studies show", "many argue", with no source. Name the source or drop the claim.

**Balanced pair.** "While X, Y." used for every claim, so each paragraph concedes and then asserts. Use it only for a real tension.

**Adjective and adverb pairs.** "clear and concise", "quickly and efficiently". Keep the one that adds information.

## 3. Paragraph and document patterns

**Announcing opener.** "In today's fast-moving world ...", "Let's dive in", "In this article we will explore". Start with the first fact.

**Recap closer.** "In summary", "Overall", "Ultimately", followed by what the text already said. Delete it in a short text. In a long document, a summary at the top does the job better.

**Quotable last line.** A short sentence at the end of a paragraph that restates the paragraph as an aphorism. Delete it. End on the last fact.

**Inflated significance.** Ordinary facts described as historic, transformative or part of a wider movement. State the fact and its measured effect.

**Promotional tone.** Praise in place of description: stunning, renowned, must-see, world-class. Describe.

**Uniform rhythm.** Every paragraph has the same length and the same shape (claim, elaboration, moral). Let the content set the length.

**Forced balance.** A "challenges" or "on the other hand" section added by reflex. Include the other side when it exists and matters.

**Elegant variation.** A new name for the same thing in each sentence (the tool, the utility, the solution, the platform). Use one term.

## 4. Formatting

| Tell | Do this |
|---|---|
| A header on a three-paragraph answer | No header |
| Bullets with a bold label and a colon, for content that is one argument | Write the paragraph |
| Bold on many phrases | Bold at most the one thing the reader must not miss |
| Title Case In Every Heading | Sentence case, unless the house style differs |
| Emoji as section markers or bullets | Remove, unless the user's own style has them |
| A table for two items with one attribute | A sentence |
| Curly quotes and markdown in a place that shows plain text | Match the destination |

## 5. Chat residue

Text that will be pasted somewhere else must not carry the conversation with it.

- Openers: "Great question!", "Certainly!", "You're absolutely right", "Sure, here's ...".
- Closers: "I hope this helps", "Let me know if you'd like me to ...", "Feel free to ask".
- Self-reference: "As an AI ...", "Based on the information provided ...".
- Notes to the requester left in the deliverable: "[Your Name]", "Here is a revised version:".

## 6. Compression tells

These mark the dense agent style. They are the features in `difficulty-features.md` seen as habits:

- Sentences with no subject or article: "Checked the importer. Root cause is a stale index."
- Things that eat, swallow, bite, starve, want, promise, know or forget.
- "quietly" and "silently" for an effect that nobody saw: "is quietly dropping writes".
- "load-bearing", "papercut", "footgun", "sharp edge" and similar workshop slang, for a reader outside the workshop.
- Labels in quotation marks used as adjectives: that's "leave the job you hate" money.
- Slash pairs in place of a decision: "labels/names", "and/or".
- Arrows and symbols in place of verbs: "A → B", "~40", "w/".
- A label coined in turn 3 and used without definition in the final summary.
- Parenthetical stacks: several asides inside one sentence.

Fix them with the methods in `difficulty-features.md`.

## 7. Replacement traps

When one tell is removed, the next habit often takes its place. Check for these:

- Em dash removed, semicolon or " - " in the same position. Recast the sentence.
- "delve into" becomes "dig into". Delete the announcement and say the thing.
- Contrast frame becomes "rather than": "X rather than Y" where nobody proposed Y. State X.
- Recap closer removed, quotable last line added.
- Every sentence made short. A run of short declaratives of the same length reads as drilled and mechanical. Join ideas that belong together with because, so, which or and.
- The same sentence frame several times: "The first step is to ... The second step is to ...", "In March we will ... In April we will ...". Vary the frame or merge the sentences.
- Glossary sentences: "A webhook is a request that one service sends to another when an event happens." Fold the definition into the sentence that uses the term: "the payment service sends us a request each time a payment succeeds (a webhook)".
- The technically exact word where an everyday one does the job: "the costs that remain are those for storage" for "leaving only the storage costs".
- Added warmth: "Let's be real", "Look,". These are tells too.
