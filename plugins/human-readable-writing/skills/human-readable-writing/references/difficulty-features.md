# The six difficulty features

Source: Clark, Martin and Mahowald (2026), "Why is AI-generated language so hard to understand?", arXiv:2610.29162. Some examples are taken or adapted from the model outputs that the paper quotes (its Figure 1 and Table 2). The rest are written for this skill.

## Contents

1. What the study measured
2. Dropped relativizer in object relative clauses
3. Denominal verbs
4. Inanimate subjects with animate verbs
5. Stacked nouns
6. Long dependencies
7. Rare word combinations
8. Optional words in general
9. When the risk is highest

## 1. What the study measured

The authors collected text from 14 models in three settings: 12-turn chats, agentic coding sessions on real repositories, and single persuasive essays. They compared each text with two references: human text of the same genre, and a paraphrase of the same text made by machine translation into Japanese and back. The paraphrase keeps the content and replaces the wording with common forms. So a feature that falls after the round trip is a feature that the model chose when a plainer option existed.

Main results:

- Compared with human writing, all nine frontier and near-frontier models used more inanimate subjects with animate verbs and more low-frequency word sequences. Most also used longer dependencies, more stacked nouns and more reduced object relatives in conversation.
- Compared with the round-trip paraphrase, the models overused rare word sequences, denominal verbs, inanimate subjects and object relatives without "that". They underused object relatives with "that". The two results together show a preference for the form without the optional word.
- Effects were smaller in single essays than in multi-turn chat and coding.
- Small pre-frontier base models showed little or none of this. Within one open model family the effect grew from the base model to the instruction-tuned model to the reasoning model. This points to post-training as the source.
- The effect is not fixed. A newer model in one family scored lower than its predecessor on 19 of 21 comparisons.

The length-penalty experiment: a small model was fine-tuned to turn structured events into sentences, with a penalty per token. Both the short and the long member of a syntactic pair were correct answers. With any penalty above zero and no regularisation toward the base model, the model chose the short member almost every time (over 98% for the two "that" pairs). It also dropped "that" in two constructions that were not in training. Human writers do not behave this way: they choose between the members by context.

## 2. Dropped relativizer in object relative clauses

An object relative clause modifies a noun that is the object of the clause: "the report that the auditor wrote". English lets the writer drop "that". Object relatives are already harder than subject relatives, because the word order is unusual and the reader must hold the noun until the verb arrives. Without "that", the reader gets two noun phrases in a row and no signal that a clause has started.

| Hard | Easier |
|---|---|
| The setting the migration the vendor shipped changed controls retries. | The vendor shipped a migration. That migration changed the setting that controls retries. |
| Any order the nightly export the finance team runs had missed stayed unpaid. | The finance team runs a nightly export. Any order that this export had missed stayed unpaid. |
| That's one of the best genres you could pick. | (Fine as it is: short, common, pronoun subject.) |

How to fix:

- Add "that" or "which".
- Turn the clause into a passive or a subject relative: "the house that was built by the contractors".
- If one clause sits inside another, split the sentence.

When the reduced form is fine: the clause is short, its subject is a pronoun, and the phrase is common ("the book I read", "everything you need").

## 3. Denominal verbs

A denominal verb is a noun used as a verb. Many are standard: to email, to bottle, to google, to ship. The problem is the one made for the occasion: "calendar it" (the paper's example), "footnote that caveat", "let me sandbox this idea", "we should timebox it". The reader has to work out which action relates to the noun, and words that can be noun or verb slow parsing.

| Hard | Easier |
|---|---|
| Calendar it. | Put it on your calendar. |
| I'll surface the three failures. | I will list the three failures. |
| We can gate the rollout on the error rate. | We can continue the rollout only while the error rate stays low. |
| Let's bucket these by owner. | Let's group these by owner. |

How to fix: use the ordinary verb plus the noun ("put ... in a bottle"), or a plain verb that names the action.

When it is fine: the verb is in general dictionaries with that meaning, or it is a standard term in the reader's field (to fork a repository, to cache a result).

## 4. Inanimate subjects with animate verbs

The sentence gives a thing an action that normally needs a living agent: "where this asymmetry bites", "the conversation is eating its own tail" (the last two are the paper's examples). Readers use animacy as a cue when they parse, and a mismatch can force a second reading. The metaphor also stands in for the mechanism, so the reader learns less.

| Hard | Easier |
|---|---|
| The parser chokes on empty input. | The parser raises an error when the input is empty. |
| The scheduler forgets jobs that were queued before a restart. | Jobs that were queued before a restart are lost, because the scheduler keeps its queue only in memory. |
| The docstring promises they are skipped. | According to the docstring, they are skipped. |
| The time objection misunderstands how service works. | People who raise the time objection misunderstand how service works. |

How to fix: state what happens in literal terms, or name the person or group who acts.

When it is fine: fixed expressions that nobody reads as metaphor ("the data shows", "the law says", "the process ran"), and deliberate figurative writing in fiction or rhetoric. One figure that earns its place is a choice. One per sentence is a reflex.

## 5. Stacked nouns

Three or more nouns in a row where the early ones modify the last: "horror movie soundtrack generator" (the paper's example), "reader-patience budget", "payment webhook signature check failure". The reader cannot tell how the nouns group until the last one, and some stacks have two readings.

| Hard | Easier |
|---|---|
| header-driven row skip logic | the logic that skips a row when its header is missing |
| user session token refresh failure rate | the rate at which token refresh fails for user sessions |
| community service honor cord | an honor cord for community service |

How to fix: move modifiers after the head noun with a preposition or a clause. Start from the last noun and work back.

When it is fine: the stack is an established name that the reader knows as one unit ("machine learning model", "pull request review").

## 6. Long dependencies

Words that depend on each other should be near each other: subject and verb, verb and object, a noun and its modifier. Each word between them is a word the reader must hold in memory. Dependency length is one of the best supported predictors of reading difficulty, and human languages keep it short.

| Hard | Easier |
|---|---|
| A lattice built with duplicate points, or a symbol set with labels or names that collide, can overwrite internal mappings. | Two inputs can overwrite internal mappings: a lattice built with duplicate points, and a symbol set with labels or names that collide. |
| All five expression shapes, namely attribute access, subscript, calls, nested calls and string literals, now render correctly. | All five expression shapes now render correctly. The shapes are attribute access, subscript, calls, nested calls and string literals. |

How to fix:

- Put the verb close to its subject. Move lists, conditions and asides to the end, or to a second sentence.
- Do not put one clause inside another. Finish the first clause, then start the next.
- Keep the object next to the verb.

When it is fine: a writer of narrative or personal prose sometimes delays the point on purpose, so that the sentence builds to it. That is the author's choice. If the gap is so long that the reader loses the subject, shorten the gap and keep the point at the end. In explanatory text there is no such reason, so fix it.

## 7. Rare word combinations

The study counted word pairs that never occur in a large reference corpus, and scored how surprising each text was to a simple language model. Predictable word sequences are read faster. Models produced more rare sequences than people did.

Rare sequences come from three habits:

- **Private labels.** Names coined during the work and then used as if the reader knew them: "the slow lane" for one group of tests, "the lazy-intermediate behaviour", "the sibling scalar-like type".
- **Compound modifiers made on the spot.** "supply-constrained markets", "speed-runnable", "reader-patience budget".
- **Dropped function words.** Telegraphic sentences without subject or article: "Checked the importer. Root cause is a stale index."

How to fix:

- Replace a private label with its description. If the reader will need the label again, define it once and then use it.
- Unpack the compound into a clause: "markets where supply is limited".
- Write full sentences with a subject and articles. Telegraphic style is acceptable in a changelog or a commit title, where the reader expects it.

## 8. Optional words in general

English has many pairs where one member is one or two words shorter. The longer member often gives the reader an earlier signal of the structure.

| Short | Long |
|---|---|
| knew the answer was wrong | knew that the answer was wrong |
| was sure the door was locked | was sure that the door was locked |
| spoke slowly so we could follow | spoke slowly so that we could follow |
| left early to catch the train | left early in order to catch the train |
| ate all the cookies | ate all of the cookies |
| the old house's roof | the roof of the old house |
| gave his wife a gift | gave a gift to his wife |

Neither column is correct in every case. People include the optional word more often when the words after it are less predictable. Use the long member when what follows is long, technical or unexpected. Use the short one when the phrase is short and common ("the book I read", "I think it works"). The fault is to use either one every time: a text with "that" in every possible slot reads as stiff as a text with none reads dense. When the user asks you to tighten a text, the short member in a short common phrase is a fair cut.

## 9. When the risk is highest

- Late in a long session. The study found larger effects in multi-turn settings than in single essays. Labels build up over the turns and the writer forgets that they are private.
- In summaries of agent or coding work. The writer has the full context and the reader has none.
- When the instruction says "be concise". Remove content the reader does not need, and keep the sentences whole.
