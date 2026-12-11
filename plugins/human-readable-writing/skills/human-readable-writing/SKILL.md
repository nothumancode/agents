---
name: human-readable-writing
description: Write or rewrite prose so that people can read it easily - plain sentences, structure that lowers cognitive load, and none of the recognisable AI writing habits. Based on psycholinguistic research into why AI-generated text is hard to understand. Use this skill whenever you write text that a person will read (reports, summaries, explanations, documentation, emails, posts, and above all the summary at the end of a long coding or agent session), and whenever the user asks to humanise, de-AI, simplify, clarify or clean up text, to make it "sound less like an AI", or complains that text is dense, robotic, hard to follow or full of shorthand. Use it even when the user only says "rewrite this" or "make this easier to read".
---

# Human-readable writing

The target is the text that a person who knows the subject well would write for this particular reader, if they had time to do it properly. It is not a simplified or controlled language. It should be easy to parse, and it should also sound like someone wrote it.

## What goes wrong in AI text

Human language is shaped by a limit: the reader has a small working memory and takes in one word at a time. People use optional words, keep related words close together and prefer familiar word combinations, because those choices make text easy to process.

Language models are under a different pressure. Training rewards correct answers in few tokens, and a model can attend to a long context without loss. The result is compression: the model drops optional words, stacks nouns, turns nouns into verbs and reaches for a metaphor where a literal clause would be longer. Each choice saves tokens and costs the reader effort.

Clark, Martin and Mahowald (2026, "Why is AI-generated language so hard to understand?", arXiv:2610.29162) measured this in nine frontier and near-frontier models. The models used six constructions with a known reading cost more often than a plain paraphrase of the same content did, and the effect was larger in long chat and coding sessions than in single essays. A small experiment pointed to a cause: a model trained with a penalty on length learned to pick the shorter of two equivalent phrasings every time, even in constructions it had not seen in training.

AI text fails in three ways, and one text can show more than one:

- **Compressed.** Dense, telegraphic, full of private shorthand. Common in agent reports and late in long sessions. The fix is to put back the words that the reader needs in order to parse the sentence.
- **Padded.** Stock phrases, empty emphasis, summaries of what was just said. Common in essays and chat answers. The fix is to delete the words that carry nothing.
- **Stiff.** Correct, plain and lifeless: every sentence short, the same frame again and again, each term defined like a glossary entry. This is what a careless fix for the first two produces, so check your own output for it.

Concision removes words that carry nothing. Compression removes words that the reader needs. Do the first and undo the second. A good rewrite of a compressed text is often longer than the original.

## The target: germane load

Cognitive load theory divides the effort of reading into three parts:

- **Intrinsic load** comes from the ideas themselves. You cannot delete it, but you can manage it with order and chunk size.
- **Extraneous load** comes from the presentation: hard syntax, undefined labels, scattered information, decoration. Remove it.
- **Germane load** is the effort that builds understanding, as the reader connects a new idea to what they already know. Protect it and support it.

(Later versions of the theory treat germane load as the share of working memory that goes to intrinsic load, not as a third separate load. The practical advice is the same.)

So the test for every word and every structural choice is whether it carries content or helps the reader connect content. If it does neither, it is extraneous. Any effort the reader spends on decoding a sentence is effort they cannot spend on the idea.

## Workflow

### 1. Fix the reader, the purpose and the destination

Decide who reads the text, what they already know, what they must be able to do after reading it, and where the text will go (a newsletter, a doc section, a chat reply, a commit). If you cannot tell who the reader is, assume an intelligent person with no context: they did not see your tool calls, your earlier turns or the names you invented during the work.

Use the reader's own words. For each technical term, decide which of three cases applies:

- **The reader already uses the term.** Keep it, with no gloss. Terms that a reader knows are not jargon.
- **The reader will meet the term again, or needs it in order to act** (a tag to apply, a word on their bill, a name that colleagues will say to them). Keep it and explain it once, in a few words, in passing: "the APR, which is the yearly interest rate".
- **Neither.** Replace the term with what the thing does or what the reader would see: "an irregular heartbeat" for a patient, "atrial fibrillation" for a cardiologist. Do not bring in a term only to define it. A term in brackets that never comes back is one more thing for the reader to hold.

For a lay reader, explain a mechanism with something they can picture, and say what it means for them, in place of the name of the mechanism. Match the amount of help to the reader as well: a novice needs definitions and examples, and an expert is slowed down by them.

### 2. When you work from a source, list its meaning first

A source is a text to rewrite or a set of notes to write from. Before you change anything, list what it says: each claim, number, name, condition, hedge and open question. This list is the contract. A result that reads well but drops a condition, or turns "can" into "does", has failed.

The contract is about what the reader ends up knowing, and the words are yours to choose. Keep the names of things that the reader will meet again (a file, a product, a tag, a function). A technical term that this reader has no use for can give way to a plain description of the same thing.

Three kinds of addition come up, and they are treated differently:

- **A gloss of a general term** ("an idempotency key, which lets a server recognise a repeated request"; "a canary release, where a small share of users gets the new version first") is allowed and often needed. It is general knowledge and says nothing new about the source's subject. If the reader said that they do not know the area, gloss the terms they will trip on. Keep a gloss to a few words beside the term, so that it does not interrupt the sentence it is in.
- **An inference that the source implies** but does not state may go in, provided you tell the user that you added it.
- **A new fact about the specific situation** (why a decision was made, what a component in this codebase does, what happens next) must not be invented. If the reader needs it, ask for it in your notes.

If a phrase is too compressed to decode with confidence, do not guess silently. Give the safest reading, or keep the original wording, and flag it. Word the text so that it does not commit to more than your flag admits.

### 3. Structure for the reader's working memory

These rules are for text that explains, reports or instructs.

- **Open with what the reader came for**, in their terms: the problem they already see, the answer to their question, the decision you need from them. The first sentence has to carry information by itself. "Invoices went out a day late last month, and this change stops that" works. "We are changing how the billing job is scheduled" starts with the mechanism, and "It comes down to how the scheduler works" promises an answer without giving one.
- **Then the reasons, then the detail.** The reader can file each detail under a point they already hold.
- **One topic per paragraph, and one main idea per sentence.** Ideas that are tightly linked (a cause and its effect, a rule and its exception) belong in one sentence, joined by a connector.
- **Known before new.** Start a sentence with something the reader already has, and end it with the new information.
- **One term per concept.** A second name for the same thing makes the reader check whether it is a second thing. Introduce a term inside a sentence that uses it. Do not stop for a definition sentence.
- **Put an example directly after an abstract statement.**
- **Keep an explanation next to the thing it explains**, and keep everything the reader must act on in one place. Do not leave one decision in paragraph two and another in a footnote.
- **Make the action easy to find.** Whatever the reader must do, decide or look up again later (a date, a step, a tag) gets its own short paragraph or list with a plain label, so that someone who comes back to the text can find it at once.
- **Say a thing once.** A short text needs no closing summary. Stating the point first and then explaining it is not repetition, but in a very short text the opening sentence and the explanation can be the same sentence. Do not write the point and then walk back up to it in nearly the same words.
- **Use plain connectors**: because, so, but, then, if, which. They are cheap and they carry the logic. Compressed text drops them, and padded text swaps them for "moreover" and "furthermore", which carry less.
- **Use prose for reasoning and lists for parallel items.** Bullets strip out the connectors between ideas, so a chain of reasoning in bullets becomes a set of unrelated claims. Dates, steps and options are parallel items and do well in a list.

In narrative or personal writing the author's order is part of the meaning, so do not move the point of a story to the front. A sentence that builds to its end may keep that shape. If the wait is so long that a reader loses hold of the subject before the verb arrives, that sentence is still the one to fix: shorten the wait, or finish each clause before the next begins, and let the point arrive last as the author had it.

### 4. Decompress the sentences

These six constructions are the ones that the research found overused and linked to reading difficulty. Where one of them makes a reader slow down, replace it with the plain form.

| Construction | Hard to read | Easier to read |
|---|---|---|
| Relative clause with "that" dropped | The value the handler the plugin registers returns is wrong. | The plugin registers a handler, and the value that this handler returns is wrong. |
| Noun used as a verb for the occasion | Calendar it. Let me surface the failures. | Put it on your calendar. I will show you the failures. |
| Thing as subject of a verb for living beings | The parser chokes on empty input. This asymmetry bites. | The parser raises an error when the input is empty. This asymmetry causes wrong results. |
| Three or more nouns in a row | user session token refresh failure rate | the rate at which token refresh fails for user sessions |
| Long gap between related words | The patch, after two reviews and a rebase onto a branch that had changed, merged. | The patch merged, after two reviews and a rebase onto a branch that had changed. |
| Rare word combination or private label | All of it is green on the slow lane. | All of it passes the slow group of tests. |

English also has small optional words: "that" after verbs and adjectives (sure that, knew that), "so that", "in order to", "all of the". Put them in when the words that follow are long or unexpected, and leave them out of short common phrases ("the book I read", "I think it works"). People choose case by case. The fault is to choose the same way every time, in either direction.

Two tests catch most problems:

- **Translation test.** Imagine the sentence translated into another language and back. A plain statement survives. A coined verb, a metaphor used as shorthand or a noun stack does not, so write the version that would.
- **Literal test.** For each metaphor, ask what happens in fact. "The loop is eating memory" hides the mechanism, and "the loop allocates a buffer on each pass and never frees it" states it. If the source does not tell you what happens in fact, say what you can and flag the rest.

### 5. Remove the tells

Readers recognise stock AI habits, and when they see them they trust the text less and read it less carefully. Most tells also add words without content. The main ones:

- Contrast frames that deny a claim nobody made: "It's not X. It's Y." State Y. Keep the contrast only if the reader is likely to believe X.
- Em dashes for every aside or reveal. Use a full stop, a comma or parentheses.
- Groups of three by reflex. Give the number of items that exist.
- Stock vocabulary: delve, tapestry, testament, pivotal, landscape, leverage, seamless, robust, foster.
- Sincerity markers and intensifiers that add nothing: honestly, genuinely, truly.
- Signposts that announce content: "It's worth noting that", "Here's the thing", "Let's dive in".
- A clause on the end of a sentence that tells the reader what to think: ", highlighting the importance of ...".
- Openers and closers that belong to a chat: "Great question", "Here's a version", "I hope this helps".
- A short quotable line at the end of a paragraph that restates the paragraph.
- Bullets with a bold label and a colon for content that is one paragraph of reasoning.

When you delete a tell, look at what is left. A sentence that was only a tell goes, and a sentence that held a claim inside a tell keeps the claim in plain words. Do not put the next habit in its place (a semicolon for the em dash, "dig into" for "delve").

### 6. Read it aloud

Steps 4 and 5 can leave a text that is clear and dead. Read the draft as if you were saying it to the reader, and fix what you would not say:

- **A run of short sentences of the same length.** Join the ones that belong together with because, so, which or and.
- **The same frame several times**: "The first step is to ... The second step is to ...". Vary it or merge the sentences.
- **Glossary sentences**: "A webhook is a request that one service sends to another when an event happens." Fold the definition into the sentence that uses the term: "the payment service sends us a request each time a payment succeeds (a webhook)".
- **The exact but awkward phrase** where an idiomatic one exists: "the costs that remain are those for storage" for "leaving only the storage costs".
- **"That" in every slot.** Take it out of the short common phrases.

Sentence length should follow the content. Contractions are fine where the register allows them. Plain is a property of the words and the syntax, and it is compatible with rhythm and with a voice.

### 7. Check

1. Run the lint script if you can run code. It lists candidates and gives no verdict. It is most useful on a compressed source, to see what to fix, and on your final text.

   ```bash
   python <this skill's directory>/scripts/prose_lint.py draft.md   # or pipe text on stdin; add --json for machine output
   ```

   The wording checks need only the Python standard library. The structure checks need spaCy and an English model (`pip install spacy && python -m spacy download en_core_web_sm`). Without them the script says so and runs the wording checks only. Expect some false positives from the parser.

2. Compare the result with the meaning list from step 2. Every claim, number, name, condition and hedge must still be there, and every addition must be one of the allowed kinds.
3. Read the text once more as the reader from step 1. Wherever you would have to read a sentence twice, fix it.

## Which reference file to read

SKILL.md is enough for a short job. Read a reference file when the job matches it:

| Job | Read |
|---|---|
| You are rewriting compressed prose: an agent report, a session summary, a dense technical write-up | `references/difficulty-features.md` (more examples of each construction, when each is fine, the evidence) |
| The source is padded, or the user asks to remove AI habits | `references/ai-tells.md` (the full catalogue with replacements, and the habits that appear after a careless fix) |
| You are writing something long from scratch, or teaching material | `references/cognitive-load.md` (the reasons behind step 3, and more techniques) |

## Limits on the rewrite

- **Keep the meaning.** Leave quotations, code, commands, file names and numbers exactly as they are. Keep hedges: "can" stays "can".
- **The six constructions are not banned.** People use each of them sometimes. The fault is the reflex: the short form every time, and several in one sentence.
- **Do as little as the text needs.** When someone gives you their own writing and asks you to tighten or polish it, most of it is probably fine. Change the sentences that slow a reader down and leave the rest word for word. Asides, jokes and the author's own intensifiers are part of the voice.
- **Keep the point of view.** If the user will send the text as their own, "I" stays "I". If the user is the reader of someone else's text (an agent's report that they want made readable), either keep its "I" inside a quote block or retell it in the third person. Pick one, so that "I" never means two different writers in one reply.
- **Do not fake a human.** No invented anecdotes, opinions, typos or slang.
- **This skill does not target AI detectors.** Do not promise that a text will pass one.
- **Stay inside the request.** A rewrite is not a review. Do not add your own advice or verdicts to someone else's report. If you see something that the user should know, put it in the notes.

## What to return

Give the text first, with no preamble. If the user will paste it somewhere, or if its "I" is not you, set it apart from your own comments (a quote block, or a rule above and below), and give it what its destination expects, such as a title or a subject line.

After the text, add notes only for things that the user must decide, confirm or supply: an inference you added, a phrase you could not decode, a fact that is missing and that the reader will want, a claim in the source that looks wrong. Keep the notes short and plain, with no heading for one or two lines. If you have more than three or four, keep the ones that change what the user will do and drop the rest. When the edit was small, say in a sentence what you changed, so that the user does not have to compare the two versions. Do not explain your word choices and do not list every edit unless the user asks.

For new writing with no source, give the text. Apply steps 1 and 3 to 7 as you write, and do not describe the process.
