# API design and evaluation: evidence and limits

Research date: 5 December 2026.

## What each source says

| Claim | Who | Strength | Source |
|---|---|---|---|
| Three kinds of reuse: layer, engine, component. Components are most valuable and hardest to design | Casey Muratori | 2004 talk, reposted by him; details here via a secondary transcription and Chris Hecker's summary | "Designing and Evaluating Reusable Components" |
| Five characteristics: granularity (A or BC), redundancy (A or B), coupling (A implies B), retention (A mirrors B), flow control (A invokes B). Coupling: less is always better. Flow control: more caller control is always better. No retention at the most granular tier | Muratori | Same | Same |
| "Integration discontinuity": the point where integrating the next feature costs more than it returns | Muratori | Same | Same |
| Needs shift during a project: low granularity and high retention are tolerable early; high granularity and low retention are needed by first beta | Muratori | Same | Same |
| Checklist items: retained constructs have immediate equivalents; users can supply their own data types; high-level calls have low-level equivalents; structures are transparent; convenience functions decompose into public ones; source is available; no large up-front investment; write usage code first; when wrapping, design as if the underlying API were perfect | Muratori | Secondary transcription of the talk | Notes repository |
| Write the usage code first; judged against that, Event Tracing for Windows requires far more steps and concepts than the task needs | Muratori | Primary (article, 2014-08-06) | "The Worst API Ever Made" |
| A cache API that reports its footprint and is placed into caller-allocated memory | Muratori | Primary (code read) | refterm `refterm_glyph_cache.h` |
| Granny's 2.x API, designed on these ideas, shipped in a very large number of products | Muratori | His own 2014 account | caseymuratori.com |

The checklist in this skill adds five items that follow from the five characteristics and from his code but are not in the transcribed checklist: caller control of memory, caller control of I/O and threading, optional callbacks, partial use, and no global state. Treat those as derived.

Blow and Hotz: no specific API-design framework was found for either. The skill is labelled single-source `[M]`.

## Attribution

- Chris Hecker persuaded Muratori to add flow control as the fifth characteristic, and has written his own summary of the talk.
- Immediate mode as a general API style (no retained mirror of caller state) comes from the same body of work.

## Corroboration (not the views of the three)

- John Ousterhout, "A Philosophy of Software Design": deep modules (simple interface, substantial functionality) and designing errors out of existence. Supports tiering and small surfaces.
- Standard libraries commonly follow the tier pattern: a reader interface, a bytes form and a file form for the same operation.

## Limits

- Transparent structures let callers break invariants. Where invariants protect safety or security, opacity is justified.
- Tiers enlarge the public surface, which enlarges the compatibility burden. Expose a finer tier when a real caller needs it, starting from the usage code.
- The talk dates from 2004 and draws on game-library integration. The criteria have aged well in the research reviewed, but no empirical study of them was found.

## Sources (raw URLs)

- Muratori's article index (the 2004 talk and the 2014 articles are listed here): https://caseymuratori.com/contents
- Talk repost, as returned by the research (title mapping not independently confirmed): https://caseymuratori.com/blog_0024
- "The Worst API Ever Made": https://caseymuratori.com/blog_0025
- Notes on the talk (secondary transcription): https://github.com/jceipek/designing-reusable-components/blob/master/ReusableComponents/ReusableComponents.md
- Chris Hecker's summary: https://www.chrishecker.com/API_Design
- "Integration discontinuity" note (secondary): https://oandre.gal/concepts/integration-discontinuity/
- refterm glyph cache header: https://github.com/cmuratori/refterm/blob/main/refterm_glyph_cache.h
