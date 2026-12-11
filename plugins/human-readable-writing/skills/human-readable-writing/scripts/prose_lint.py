#!/usr/bin/env python3
"""prose_lint.py - list constructions that make prose hard to read or that
readers recognise as AI habits.

Usage:
    prose_lint.py [FILE] [--json] [--no-parse] [--max N]
    cat draft.md | prose_lint.py

Wording checks need only the standard library. Structure checks (stacked
nouns, dropped "that", long subject-verb gaps, animate verbs with thing
subjects, coined verbs, subjectless sentences) need spaCy and an English
model. Without them the script runs the wording checks and says so.

Every finding is a candidate for a human or an agent to judge. The script
does not decide that a text is good or bad, and it does not detect AI text.
"""
import argparse
import json
import re
import sys

# --------------------------------------------------------------------------
# Text preparation
# --------------------------------------------------------------------------

def clean(raw):
    """Remove code and markup. Keep the line count so line numbers stay valid."""
    def blank(m):
        return "\n" * m.group(0).count("\n")
    t = re.sub(r"```.*?```", blank, raw, flags=re.S)
    t = re.sub(r"~~~.*?~~~", blank, t, flags=re.S)
    t = re.sub(r"`[^`\n]+`", "CODE", t)
    t = re.sub(r"!\[[^\]]*\]\([^)]*\)", "", t)
    t = re.sub(r"\[([^\]]+)\]\([^)]*\)", r"\1", t)
    t = re.sub(r"https?://\S+", "URL", t)
    t = re.sub(r"<[^>\n]+>", "", t)
    t = re.sub(r"(\*\*|__|\*|_)(?=\S)(.+?)(?<=\S)\1", r"\2", t)
    t = re.sub(r"^\s{0,3}#{1,6}\s+", "", t, flags=re.M)
    t = re.sub(r"^\s*(?:[-*+•]|\d+[.)])\s+", "", t, flags=re.M)
    t = re.sub(r"^\s*>\s?", "", t, flags=re.M)
    return t


def words(text):
    return re.findall(r"[A-Za-z0-9][A-Za-z0-9'’-]*", text)


def regex_sentences(text):
    """(line_number, sentence) pairs without a parser. A blank line or a new
    list item ends a sentence."""
    out = []
    for m in re.finditer(r"[^\n]+(?:\n(?!\s*\n)[^\n]+)*", text):
        block, start = m.group(0), text.count("\n", 0, m.start()) + 1
        pos = 0
        for s in re.split(r"(?<=[.!?])[\"')\]]?\s+(?=[A-Z0-9\"'(\[])", block):
            idx = block.find(s, pos)
            line = start + block.count("\n", 0, max(idx, 0))
            pos = max(idx, 0) + len(s)
            s = " ".join(s.split())
            if len(words(s)) >= 1:
                out.append((line, s))
    return out

# --------------------------------------------------------------------------
# Wording checks (standard library only)
# --------------------------------------------------------------------------

STOCK = (
    r"delv(?:e|es|ed|ing)|tapestry|testament|realm|landscape|pivotal|crucial|"
    r"vibrant|intricate|intricacies|multifaceted|nuanced|holistic|leverag(?:e|es|ed|ing)|"
    r"harness(?:es|ed|ing)?|unlock(?:s|ed|ing)?|elevat(?:e|es|ed|ing)|foster(?:s|ed|ing)?|"
    r"embark(?:s|ed|ing)?|streamlin(?:e|es|ed|ing)|empower(?:s|ed|ing)?|seamless(?:ly)?|"
    r"robust|cutting-edge|game-chang(?:er|ing)|ever-evolving|"
    r"stands? as|serves? as|plays? an? (?:vital|crucial|key|pivotal|significant) role|"
    r"at its core|a (?:wide|broad) range of|a myriad of|navigat(?:e|es|ing) the"
)

WORDING = [
    ("contrast-frame", "tell",
     r"\b(?:not|n['’]t) (?:just|only|merely|simply|about)\b[^.?!\n]{0,80}?(?:\bbut\b|—|–|;|, (?:it|that|they)(?:['’]s|['’]re| is| are))"
     r"|\b(?:is|are|was|it['’]s|that['’]s|this is) not\b[^.?!\n]{1,60}[.—–;]\s*(?:it|that|this)(?:['’]s| is| was)\b"
     r"|\b(?:isn['’]t|aren['’]t|wasn['’]t)\b[^.?!\n]{1,60}[.—–;,]\s*(?:it|that|this|they)(?:['’]s|['’]re| is| are| was)\b",
     "Denies a claim nobody made. State the positive claim."),
    ("trailing-participle", "tell",
     r",\s+(?:highlighting|underscoring|emphasi[sz]ing|reflecting|showcasing|ensuring|"
     r"demonstrating|illustrating|signal(?:l)?ing|marking|cementing|solidifying|fostering|paving|"
     r"underlining|reinforcing)\b",
     "The clause interprets and adds no fact. Delete it or state the consequence."),
    ("signpost", "tell",
     r"\b(?:it(?:['’]s| is) (?:worth|important to) (?:noting|note|mentioning|remember(?:ing)?|point(?:ing)? out)|"
     r"here['’]s the (?:thing|kicker|catch|deal)|let['’]s (?:dive|unpack|break (?:it|this) down|explore)|"
     r"the (?:short|honest|real) (?:version|answer|truth)|at the end of the day|when it comes to|"
     r"in today['’]s [\w-]+(?: [\w-]+)? (?:world|landscape|age|era))",
     "Announces content. Delete and state the content."),
    ("chat-residue", "tell",
     r"(?:^|\n)\s*(?:great|good|excellent|fantastic) (?:question|point|catch)\b|"
     r"\b(?:i hope this helps|let me know if|feel free to|happy to help|"
     r"you['’]re (?:absolutely |totally )?right|as an ai\b)|(?:^|\n)\s*(?:certainly|absolutely|sure)[!,]",
     "Belongs to the chat, not to the text. Remove."),
    ("recap-closer", "tell",
     r"(?:^|\n|(?<=[.!?] ))(?:in (?:summary|conclusion|short|essence)|overall|ultimately|to sum up|"
     r"the bottom line|all in all)[,:]",
     "Recap of what was just said. Delete in a short text."),
    ("heavy-connector", "tell",
     r"\b(?:moreover|furthermore|additionally|notably|importantly|crucially|interestingly)\b,",
     "Use and, also, but, so, or nothing."),
    ("intensifier", "tell",
     r"\b(?:genuinely|truly|honestly|frankly|incredibly|quite literally|to be (?:clear|honest|fair))\b",
     "Adds no content and implies the other sentences are less sincere. Delete."),
    ("stock-word", "tell", r"\b(?:" + STOCK + r")\b",
     "Stock vocabulary. Use the plain word or say what the thing does."),
    ("question-then-answer", "tell",
     r"(?:^|(?<=[.!] )|(?<=\n))[A-Z][\w'’]*(?: [\w'’-]+){0,5}\?[ \t]+(?=[A-Z])",
     "State the result without the question."),
    ("workshop-slang", "readability",
     r"\b(?:load-bearing|papercuts?|footguns?|sharp edges?|quietly|rabbit hole|"
     r"north star|low-hanging fruit|bikeshed(?:ding)?|yak[- ]shav(?:e|ing))\b",
     "Figurative shorthand. Say what happens in literal terms."),
    ("symbol-shorthand", "readability",
     r"(?:->|=>|→|⇒|\bw/o?\b|\bvs\.?\b|~\d|\b\w+/\w+\b(?<!and/or)(?<!CODE/CODE))",
     "Symbol or slash in place of words. Write the words."),
]

EMOJI = re.compile("[\U0001F300-\U0001FAFF☀-➿⭐✅❌]")


def wording_checks(raw, text, add):
    for name, group, pat, advice in WORDING:
        flags = re.I if name not in ("question-then-answer",) else 0
        for m in re.finditer(pat, text, flags):
            line = text.count("\n", 0, m.start()) + 1
            lo = text.rfind(" ", 0, max(0, m.start() - 30)) + 1
            hi = text.find(" ", min(len(text), m.end() + 30))
            snippet = " ".join(text[lo:hi if hi != -1 else len(text)].split())
            add(name, group, line, snippet, advice)
    for m in re.finditer(r"^[ \t]*[-*+•]\s+\*\*[^*\n]+(?::\*\*|\*\*\s*[:—–-])", raw, re.M):
        add("bold-label-bullet", "tell", raw.count("\n", 0, m.start()) + 1,
            m.group(0).strip(), "If the bullets form one argument, write a paragraph.")
    for m in EMOJI.finditer(raw):
        add("emoji", "tell", raw.count("\n", 0, m.start()) + 1,
            " ".join(raw[max(0, m.start() - 20):m.end() + 20].split()),
            "Remove unless the user's own style has them.")
    n_words = max(len(words(text)), 1)
    dashes = len(re.findall(r"—|\s–\s|\s--\s", text))
    if dashes >= 2 and dashes * 1000 / n_words > 3:
        add("em-dash-density", "tell", 0,
            "%d dashes, %.1f per 1,000 words" % (dashes, dashes * 1000 / n_words),
            "Use a full stop, comma or parentheses. Recast, do not swap in a semicolon.")

# --------------------------------------------------------------------------
# Structure checks (spaCy)
# --------------------------------------------------------------------------

ANIMATE_VERBS = set("""eat bite swallow chew choke starve bleed breathe scream shout whisper sing
dance cry sleep want know think believe love hate care promise forget remember complain refuse
decide hope trust expect notice understand struggle fight punish forgive steal cheat misunderstand
insist worry agree disagree admit pretend""".split())
ANIMATE_NOUNS = set("""person people user users team teams developer developers reader readers
writer writers author authors customer customers child children man men woman women student
students everyone someone anyone nobody reviewer reviewers maintainer maintainers engineer
engineers client clients parent parents teacher teachers friend friends family dog cat animal
animals company committee board staff manager owner owners agent model assistant""".split())
COINED_VERBS = set("""calendar footnote gate sunset bucket timebox whiteboard action solution
architect workshop bookend silo ballpark eyeball pencil version backstop bottleneck shortcut
sandbox greenlight dogfood""".split())
# Forms that are also the base form (put, set, cut, read, split, shut) are left
# out, because at the start of a sentence they are usually imperatives.
IRREGULAR_PAST = set("""swept ran found wrote rewrote built rebuilt made sent kept left took got
saw broke caught chose drew gave held hid led lost meant rode spent stuck taught told threw
understood went""".split())
REL_TAGS = {"WDT", "WP", "WP$", "WRB"}


def load_parser():
    try:
        import spacy
    except Exception:
        return None, "spaCy is not installed"
    for name in ("en_core_web_trf", "en_core_web_lg", "en_core_web_md", "en_core_web_sm"):
        try:
            return spacy.load(name), name
        except Exception:
            continue
    return None, "no spaCy English model is installed"


def structure_checks(nlp, text, add):
    stats = {"dep_lengths": [], "sentences": []}
    offset_line = 1
    for para in re.split(r"(\n\s*\n)", text):
        if not para.strip():
            offset_line += para.count("\n")
            continue
        for chunk_start, chunk in line_chunks(para):
            doc = nlp(chunk)
            base = offset_line + chunk_start
            for sent in doc.sents:
                toks = [t for t in sent if not t.is_punct and not t.is_space]
                if not toks:
                    continue
                line = base + chunk.count("\n", 0, sent.start_char)
                s_text = " ".join(sent.text.split())
                stats["sentences"].append((line, s_text, len(toks)))
                rank = {t.i: k for k, t in enumerate(toks)}
                for t in toks:
                    if t.head.i in rank and t.head is not t:
                        stats["dep_lengths"].append(abs(rank[t.i] - rank[t.head.i]))
                check_sentence(sent, toks, rank, line, s_text, add)
        offset_line += para.count("\n")
    return stats


def line_chunks(para):
    """Treat each line that looks like its own item (short, no end stop before
    the break) as separate, so list items do not merge into one sentence."""
    out, buf, start = [], [], 0
    lines = para.split("\n")
    for i, ln in enumerate(lines):
        if not buf:
            start = i
        buf.append(ln)
        nxt = lines[i + 1] if i + 1 < len(lines) else ""
        if not re.search(r"[.!?:;,]\s*$", ln) or not nxt.strip() or re.match(r"\s*[A-Z0-9]", nxt):
            out.append((start, "\n".join(buf)))
            buf = []
    if buf:
        out.append((start, "\n".join(buf)))
    return out


def check_sentence(sent, toks, rank, line, s_text, add):
    # Stacked nouns: three or more nouns in a row (hyphens allowed between).
    run = []
    def flush():
        nouns = [t for t in run if t.pos_ in ("NOUN", "PROPN")]
        if len(nouns) >= 3 and any(t.pos_ == "NOUN" for t in nouns):
            add("stacked-nouns", "readability", line,
                sent.doc[run[0].i:run[-1].i + 1].text,
                "Start from the last noun and move the others after it with a preposition or clause.")
    for t in sent:
        is_noun = t.pos_ in ("NOUN", "PROPN") and t.text not in ("CODE", "URL")
        joins = t.text in ("-", "‑") and run and t.i == run[-1].i + 1
        if is_noun and (not run or t.i == run[-1].i + 1):
            run.append(t)
        elif joins:
            run.append(t)
        else:
            while run and run[-1].pos_ not in ("NOUN", "PROPN"):
                run.pop()
            flush()
            run = [t] if is_noun else []
    while run and run[-1].pos_ not in ("NOUN", "PROPN"):
        run.pop()
    flush()

    for t in toks:
        # Object relative clause with no relativizer.
        if t.dep_ == "relcl" and t.head.i < t.i:
            has_subj = any(c.dep_ in ("nsubj", "nsubjpass") and c.i < t.i for c in t.children)
            span = sent.doc[t.head.i + 1:t.i]
            marked = any(x.tag_ in REL_TAGS or x.lower_ == "that" for x in span)
            if has_subj and not marked:
                add("dropped-that", "readability", line,
                    sent.doc[t.head.i:t.i + 1].text,
                    'Fine if short and common. Otherwise add "that" or recast.')
        # Long gap between subject and verb.
        if t.dep_ in ("nsubj", "nsubjpass") and t.head.i in rank:
            gap = abs(rank[t.head.i] - rank[t.i]) - 1
            if gap >= 9:
                add("subject-verb-gap", "readability", line,
                    "%s ... %s (%d words between)" % (t.text, t.head.text, gap),
                    "Bring the verb next to its subject. Move the rest to the end or a new sentence.")
        # Animate verb with a thing as subject.
        if t.pos_ == "VERB" and t.lemma_.lower() in ANIMATE_VERBS:
            for c in t.children:
                if c.dep_ != "nsubj":
                    continue
                thing = (c.pos_ == "NOUN" and c.lemma_.lower() not in ANIMATE_NOUNS
                         and c.ent_type_ not in ("PERSON", "ORG", "NORP", "GPE")) \
                        or c.lower_ in ("it", "this") or c.text == "CODE"
                if thing:
                    add("thing-does-living-verb", "readability", line,
                        sent.doc[min(c.i, t.i):max(c.i, t.i) + 1].text,
                        "Say what happens in literal terms, or name who acts.")
        # Noun used as a verb for the occasion (small list; also check by eye).
        if t.pos_ == "VERB" and t.lemma_.lower() in COINED_VERBS:
            add("coined-verb", "readability", line, t.text + " " + " ".join(
                c.text for c in t.children if c.dep_ in ("dobj", "prt")),
                "Use an ordinary verb, or the verb plus the noun.")
        if t.pos_ == "VERB" and t.lemma_.lower() == "surface" and any(c.dep_ == "dobj" for c in t.children):
            add("coined-verb", "readability", line, "surface (with an object)", "Use show, list or report.")
    # Sentence with no subject (telegraphic style). Small parser models tag
    # "Swept the cache" as an imperative, so test the surface form instead.
    root = sent.root
    first = toks[0]
    has_subj = any(c.dep_ in ("nsubj", "nsubjpass", "expl", "csubj") for c in root.children)
    past_form = re.match(r"^[A-Z][a-z]+ed$", first.text) or first.lower_ in IRREGULAR_PAST
    if past_form and not has_subj and len(toks) >= 3:
        add("no-subject", "readability", line, s_text[:80],
            "Telegraphic. Fine in a changelog. In a report, write the full sentence.")

# --------------------------------------------------------------------------
# Report
# --------------------------------------------------------------------------

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("file", nargs="?", help="text or markdown file (default: stdin)")
    ap.add_argument("--json", action="store_true", help="print JSON")
    ap.add_argument("--no-parse", action="store_true", help="skip the spaCy structure checks")
    ap.add_argument("--max", type=int, default=6, help="examples to print per check (default 6)")
    a = ap.parse_args()

    raw = open(a.file, encoding="utf-8").read() if a.file else sys.stdin.read()
    text = clean(raw)
    findings = []

    def add(check, group, line, snippet, advice):
        findings.append({"check": check, "group": group, "line": line,
                         "text": snippet.strip(), "advice": advice})

    wording_checks(raw, text, add)

    nlp, parser = (None, "skipped (--no-parse)") if a.no_parse else load_parser()
    if nlp:
        st = structure_checks(nlp, text, add)
        sents = st["sentences"]
        mean_dep = sum(st["dep_lengths"]) / max(len(st["dep_lengths"]), 1)
    else:
        sents = [(ln, s, len(words(s))) for ln, s in regex_sentences(text)]
        mean_dep = None
    for line, s, n in sents:
        if n > 30:
            add("long-sentence", "readability", line, "%d words: %s..." % (n, s[:70]),
                "Split at the first place where one idea ends.")

    n_words = len(words(text))
    n_sents = max(len(sents), 1)
    summary = {}
    for f in findings:
        summary[f["check"]] = summary.get(f["check"], 0) + 1
    stats = {
        "words": n_words, "sentences": len(sents),
        "mean_sentence_length": round(sum(n for _, _, n in sents) / n_sents, 1),
        "mean_dependency_length": round(mean_dep, 2) if mean_dep is not None else None,
        "findings_per_1000_words": round(len(findings) * 1000 / max(n_words, 1), 1),
        "parser": parser,
    }
    if a.json:
        json.dump({"stats": stats, "summary": summary, "findings": findings}, sys.stdout, indent=2, ensure_ascii=False)
        print()
        return

    print("prose_lint: %(words)d words, %(sentences)d sentences, mean %(mean_sentence_length)s words per sentence" % stats)
    if nlp:
        print("structure checks: on (%s), mean dependency length %.2f words" % (parser, mean_dep))
    else:
        print("structure checks: OFF - %s. Wording checks only." % parser)
    print("findings: %d (%.1f per 1,000 words)\n" % (len(findings), stats["findings_per_1000_words"]))
    for group, title in (("readability", "READABILITY - constructions linked to reading effort"),
                         ("tell", "TELLS - recognisable AI habits")):
        items = [f for f in findings if f["group"] == group]
        print(title)
        if not items:
            print("  none found\n")
            continue
        for check in sorted({f["check"] for f in items}, key=lambda c: -summary[c]):
            sub = [f for f in items if f["check"] == check]
            print("  %-24s %d   %s" % (check, len(sub), sub[0]["advice"]))
            for f in sub[:a.max]:
                loc = "L%d: " % f["line"] if f["line"] else ""
                print("      %s%s" % (loc, f["text"][:110]))
            if len(sub) > a.max:
                print("      ... and %d more" % (len(sub) - a.max))
        print()
    print("Each finding is a candidate. Judge it in context: people use all of these")
    print("constructions sometimes. Fix the ones that would make a reader slow down.")


if __name__ == "__main__":
    main()
