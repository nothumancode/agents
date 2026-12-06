# Immediate-mode UI: evidence, attribution and limits

Research date: 5 December 2026. This skill rests mainly on one source (Muratori) plus wide later adoption by others.

## What each source says

| Claim | Strength | Source |
|---|---|---|
| He developed the approach at RAD Game Tools around 2002 and named it "single-path immediate mode graphical user interface", borrowing the term from immediate-mode graphics | Reported (secondary) | Summaries of the 2005 video |
| He published a video explaining it in 2005 and reposted it in 2016, remarking that people arguing about the technique usually misunderstand it | Primary (his site) | caseymuratori.com |
| The UI is re-declared every frame by procedural calls; the library keeps minimal state: which widget is "hot" (about to be interacted with) and which is "active" (being interacted with), keyed by IDs | Primary (video), summarised | Same |
| In the Witness UI example, a layout struct with the current position is advanced by each call and the panel height is computed at the end | Primary (article, 2014) | "Semantic Compression" |
| In his API-design criteria, immediate mode is the form with no retention; retained convenience should be built on top of an immediate form | 2004 talk (via secondary transcription) | "Designing and Evaluating Reusable Components" |

Blow and Hotz: no specific statements on immediate-mode UI were found in the research. The research synthesis itself judged this topic single-source and narrow; it is included in the bundle because the technique is widely used and directly actionable.

## Attribution

- Sean Barrett described the technique in print in a 2005 magazine column and helped popularise it.
- Dear ImGui (Omar Cornut) and egui are widely used libraries built on the idea, with their own designs for IDs, layout, windows and caching.
- Ryan Fleury's UI series extends the approach with a per-frame widget tree, caching and automatic layout. Those techniques are his.
- The one-frame-late "hot" resolution, the ID scope stack and the draw-command list in this skill's implementation are common practice in such libraries; they are not claimed to be Muratori's formulation.

## Limits

- Accessibility APIs, input-method editors and native controls assume a retained tree. Immediate-mode libraries must build and maintain one to support them.
- Rebuilding every frame costs CPU. For idle applications, redraw only on input or animation.
- Layout that depends on content size needs two passes or uses the previous frame's sizes.
- ID collisions cause widgets to share state; unstable IDs cause widgets to lose it.
- The technique's fit for large, design-heavy consumer applications is debated; its fit for tools, editors and debug UIs is well established in practice.

## Sources (raw URLs)

- Muratori's article index: https://caseymuratori.com/contents
- Video repost, as returned by the research (title mapping not independently confirmed): https://caseymuratori.com/blog_0001
- "Semantic Compression": https://caseymuratori.com/blog_0015
- Notes on the 2004 API talk (secondary): https://github.com/jceipek/designing-reusable-components/blob/master/ReusableComponents/ReusableComponents.md
- Course document on immediate-mode GUIs (secondary): https://www.cse.chalmers.se/edu/year/2011/course/TDA361/Advanced%20Computer%20Graphics/IMGUI.pdf
- Ryan Fleury, UI series part 2 (his own extension of the idea): https://www.dgtlgrove.com/p/ui-part-2-build-it-every-frame-immediate
