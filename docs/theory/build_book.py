# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
r"""Checks "The DSP Behind NeonSynth" against the source and prints it to PDF.

    python docs/theory/build_book.py --check             # checks only
    python docs/theory/build_book.py                     # checks, then writes the PDF to docs/theory/
    python docs/theory/build_book.py --out build/book    # ... or to another folder

The check fails (exit 1) when the book does not match the code it ships with:
  * "Target instrument" must name a release of the same minor version as CMakeLists.txt
    (same X.Y), no newer than it: an edition for v1.11.0 holds for v1.11.1, as patch
    releases change no theory (Julian, 23 Nov 2026), but not for v1.12.0;
  * every link to the repository at a tag (github.com/kv244/NeonSynth/.../vX.Y.Z) must
    name a tag of that minor version, no newer than CMakeLists.txt (the files it names
    exist at that tag; a patch release may have moved them since);
  * every relative link and image must point at a file that exists, and a link to
    a #section (in the book or another Markdown file) at a heading that exists;
  * every \eqref must name a labelled equation, and no label may be used twice;
  * each listing in Chapter 21 and §20.10 (an HTML comment `<!-- listing: NAME.py -->`, or NAME.c, and the
    code block after it) must be the file of that name in docs/theory/listings, minus its licence header, and every listing
    file must appear in the chapter (the files are run against the VST3 by tests/run_listings.py);
  * every citation in the text, [Author year], must name an entry of Appendix G (References), and
    every entry must be cited at least once outside the appendix;
  * the cover (docs/theory/images/cover.json), when there is one, must have been drawn
    for the edition's version (see below).
The book in the repository is never changed; the PDF is built from it as it is, and is
named and footed with the edition's own version (the "Target instrument" line).

The PDF is laid out for print (v1.17.2), as docs/build_manual.py lays out the manual: A4,
mirrored margins for binding, a full-page cover when docs/theory/images/cover.svg exists,
every Part on a new right-hand page and every chapter (## M1., ## 1., ## Appendix A.) on a new page,
page numbers in the outside corner, the chapter in the footer, and a Contents with page
numbers. It is printed twice: the first print finds each heading's page (pypdf reads it
back), the second is the book; the build checks that each chapter is where the Contents
says. Set RECTO = False for new-page-only starts, Parts included.

The cover is the manual's artwork with the book's title:
    python docs/figures/cover.py --out docs/theory/images --version X.Y.Z --date "<date>" \
        --title "THE DSP BEHIND NEONSYNTH" --subtitle "The mathematics and signal processing inside the instrument"

Maths: all of it is LaTeX, printed as MathML (see "Maths" below). Diagrams and pseudocode
are ```text blocks, printed in monospace.

Needs: pip install -r docs/requirements-manual.txt (Markdown, Playwright, pypdf, and pandoc
through pypandoc_binary) && playwright install chromium
"""
import argparse
import html
import json
import os
import pathlib
import re
import sys
import unicodedata

HERE = pathlib.Path(__file__).resolve().parent
DOCS = HERE.parent
BOOK = HERE / "DSP-Behind-NeonSynth.md"
TITLE = "The DSP Behind NeonSynth"

sys.dont_write_bytecode = True                  # no __pycache__ left in docs/
sys.path.insert(0, str(DOCS))
import fontface  # noqa: E402  (docs/fontface.py: the typeface both PDFs share)
import build_manual  # noqa: E402  (docs/build_manual.py: project_version, heading_anchors, github_slug)

REPO_TAG_LINK = re.compile(r"github\.com/kv244/NeonSynth/(?:blob|tree)/v(\d+\.\d+\.\d+)")
TARGET = re.compile(r"Target instrument:\s*NeonSynth v(\d+\.\d+\.\d+)")
# From v1.18.2 the edition is named by its release (Julian, 20 Dec 2026): "Edition v1.18.2 • <date> • Target ...".
EDITION = re.compile(r"^Edition v(\d+\.\d+\.\d+) • .*Target instrument:", re.MULTILINE)


def parse(version):
    return tuple(int(part) for part in version.split("."))


def same_minor(tag, version):
    """True if release `tag` has the same X.Y as `version` and is not newer than it."""
    t, v = parse(tag), parse(version)
    return t[:2] == v[:2] and t <= v


def target_version(md):
    m = TARGET.search(md)
    return m.group(1) if m else None


def check(md, version):
    problems = []
    target = target_version(md)
    if not target:
        problems.append("the 'Target instrument: NeonSynth vX.Y.Z' line is missing")
    elif (edition := EDITION.search(md)) is None or edition.group(1) != target:
        problems.append(f"the edition line must name its release: 'Edition v{target} • <date> • Target instrument: "
                        f"NeonSynth v{target}' (the edition is named by the release it describes, from v1.18.2)")
    elif not same_minor(target, version):
        problems.append(f"the book targets v{target} but CMakeLists.txt says v{version}: "
                        f"update the edition line (and the text) for this release "
                        f"(an edition holds for later patch releases of its own minor version only)")
    stale = sorted({tag for tag in REPO_TAG_LINK.findall(md) if not same_minor(tag, version)}, key=parse)
    if stale:
        problems.append(f"links to the repository at v{', v'.join(stale)}; "
                        f"this edition must link to a v{'.'.join(version.split('.')[:2])}.x tag up to v{version}")
    anchors = build_manual.heading_anchors(md)
    for link in re.findall(r"\]\(([^)\s]+)\)", md):
        if re.match(r"[a-z]+:", link):
            continue
        target_path, _, fragment = link.partition("#")
        path = (BOOK.parent / target_path).resolve() if target_path else BOOK
        if target_path and not path.exists():
            problems.append(f"broken relative link: {link}")
            continue
        if fragment and path.suffix == ".md":
            found = anchors if path == BOOK else build_manual.heading_anchors(path.read_text(encoding="utf-8"))
            if fragment not in found:
                problems.append(f"link to a missing section: {link}")
    cover = HERE / "images" / "cover.json"
    if cover.exists() and target:
        drawn = json.loads(cover.read_text(encoding="utf-8")).get("version")
        if drawn != target:
            problems.append(f"the cover says v{drawn} but the edition targets v{target}: redraw it with "
                            f"docs/figures/cover.py (the command is in this script's docstring)")
    return problems + math_problems(md) + listing_problems(md) + citation_problems(md)


# ---------------------------------------------------------------------------------------------
# Listings (Chapter 21 and §20.10) and references (Appendix G)

LISTINGS = HERE / "listings"
LISTING = re.compile(r"<!-- listing: (\S+) -->\n```(?:python|c)\n(.*?)\n```", re.S)
HEADER = 4                                  # the three licence lines and the blank line after them


def listing_body(path):
    """A listing file as the chapter prints it: without its licence header."""
    return "\n".join(path.read_text(encoding="utf-8").split("\n")[HEADER:]).rstrip("\n")


def listing_problems(md):
    problems, shown = [], set()
    for m in LISTING.finditer(md):
        name = m.group(1)
        shown.add(name)
        path = LISTINGS / name
        if not path.is_file():
            problems.append(f"the chapter prints listing {name}, which is not in docs/theory/listings")
        elif listing_body(path) != m.group(2).rstrip("\n"):
            problems.append(f"the listing {name} in the chapter differs from docs/theory/listings/{name}: "
                            f"copy the file's text (below its licence header) into the chapter")
    on_disk = {p.name for p in LISTINGS.iterdir() if p.suffix in (".py", ".c")} if LISTINGS.is_dir() else set()
    problems += [f"docs/theory/listings/{name} is not printed in the chapter" for name in sorted(on_disk - shown)]
    return problems


REFERENCES = "## Appendix G. References"
ENTRY = re.compile(r"^- \*\*([^*\n]+)\*\* ", re.M)
# [Karplus–Strong 1983], [Parker et al. 2016], [Steinberg VST 3]: a bracket with a year, or the one
# source without one; not a link ([..](..)) and not code.
CITATION = re.compile(r"\[((?:[^\[\]\n]*?\b(?:1[89]|20)\d\d[a-z]?)|Steinberg VST 3)\](?!\()")


def split_references(md):
    """(text before Appendix G, its entries as {label: line}, text of the appendix)."""
    start = md.find(REFERENCES)
    if start < 0:
        return md, {}, ""
    end = md.find("\n## ", start + 1)
    end = len(md) if end < 0 else end
    section = md[start:end]
    return md[:start] + md[end:], {m.group(1): m.group(0) for m in ENTRY.finditer(section)}, section


def citations(text):
    found = []
    outside_code(text, lambda part: found.extend(CITATION.findall(part)) or part)
    return found


def citation_problems(md):
    rest, entries, section = split_references(md)
    if not section:
        return ["Appendix G (References) is missing"]
    cited = set(citations(rest))
    problems = [f"the citation [{c}] names no entry of Appendix G" for c in sorted(cited - set(entries))]
    problems += [f"the reference '{e}' is never cited" for e in sorted(set(entries) - cited)]
    return problems


def link_citations(md):
    """[Label] -> a link to its entry in Appendix G, and an anchor in each entry (for the PDF)."""
    _, entries, _ = split_references(md)
    ids = {label: "ref-" + build_manual.github_slug(label) for label in entries}
    start = md.find(REFERENCES)

    def cite(text):
        return CITATION.sub(lambda m: f"[{m.group(1)}](#{ids[m.group(1)]})" if m.group(1) in ids else m.group(0), text)
    body = outside_code(md[:start], cite) if start >= 0 else md
    appendix = md[start:] if start >= 0 else ""
    appendix = ENTRY.sub(lambda m: f'- <a id="{ids[m.group(1)]}"></a>{m.group(0)[2:]}', appendix)
    return body + appendix


MARKDOWN_SPECIAL = {"*": "&#42;", "_": "&#95;", "[": "&#91;", "]": "&#93;", "`": "&#96;", "\\": "&#92;"}


# ---------------------------------------------------------------------------------------------
# Maths: LaTeX in the Markdown, printed as MathML
#
# $...$ is inline maths and a $$ ... $$ block (on lines of its own) is display maths, both LaTeX.
# pandoc --mathml turns them into MathML, which Chromium draws with the STIX Two Math font in
# fonts/. A display block may carry a label, `$$ (eq:name)`, which numbers it within its chapter,
# (M2.3) or (12.1); \eqref{eq:name} in the text prints that number as a link to the equation.
# Code (``` blocks and `spans`) is left alone.

CODE = re.compile(r"^[ \t]*```.*?^[ \t]*```[ \t]*$|`[^`\n]+`", re.S | re.M)
MATH = re.compile(r"^(?P<indent>[ \t]*)\$\$[ \t]*(?:\((?P<label>eq:[\w:-]+)\))?[ \t]*\n(?P<display>.*?)\n[ \t]*\$\$[ \t]*$"
                  r"|(?<![\\$])\$(?P<inline>[^\s$][^$\n]*?(?<![\s\\]))\$(?![\w$])", re.S | re.M)
EQREF = re.compile(r"\\eqref\{(eq:[\w:-]+)\}")
CHAPTER = re.compile(r"^## (M\d+|\d+|Appendix [A-Z])\.", re.M)


def outside_code(md, fn):
    """md with fn applied to every stretch that is not code."""
    out, last = [], 0
    for m in CODE.finditer(md):
        out += [fn(md[last:m.start()]), m.group(0)]
        last = m.end()
    return "".join(out + [fn(md[last:])])


def math_matches(md):
    found = []
    outside_code(md, lambda text: found.extend(MATH.finditer(text)) or text)
    return found


def equation_numbers(md):
    """({label: number}, [labels used twice]): labelled display blocks numbered within their chapter."""
    chapters = [(m.start(), m.group(1).replace("Appendix ", "")) for m in CHAPTER.finditer(md)]
    numbers, twice, counts = {}, [], {}
    for m in DISPLAY_LABEL.finditer(md):
        chapter = next((c for pos, c in reversed(chapters) if pos < m.start()), "0")
        counts[chapter] = counts.get(chapter, 0) + 1
        if m.group(1) in numbers:
            twice.append(m.group(1))
        numbers[m.group(1)] = f"{chapter}.{counts[chapter]}"
    return numbers, twice


DISPLAY_LABEL = re.compile(r"^[ \t]*\$\$[ \t]*\((eq:[\w:-]+)\)[ \t]*$", re.M)


def math_problems(md):
    numbers, twice = equation_numbers(md)
    problems = [f"equation label {label} is used twice" for label in twice]
    problems += [f"\\eqref{{{label}}} names no equation" for label in sorted(set(EQREF.findall(md)) - set(numbers))]
    return problems


def anchor(label):
    return label.replace(":", "-")


def mathml(expressions):
    """[(latex, display)] -> [MathML], in one pandoc run."""
    import subprocess
    if not expressions:
        return []
    src = "\n\n".join(f"$${tex}$$" if display else f"${tex}$" for tex, display in expressions)
    try:
        import pypandoc                  # pypandoc_binary (docs/requirements-manual.txt) carries pandoc
        pandoc = pypandoc.get_pandoc_path()
    except (ImportError, OSError):
        pandoc = "pandoc"                # else a pandoc on the PATH
    out = subprocess.run([pandoc, "-f", "markdown", "-t", "html", "--mathml"], input=src,
                         capture_output=True, text=True, encoding="utf-8", check=True).stdout
    found = re.findall(r"<math\b.*?</math>", out, re.S)
    if len(found) != len(expressions):
        raise SystemExit(f"error: pandoc returned {len(found)} formulas for {len(expressions)}")

    def lean(m):        # no TeX annotation; nothing Markdown would read as emphasis or links; one line
        m = re.sub(r"<annotation\b.*?</annotation>|</?semantics>", "", m, flags=re.S)
        # Brackets hug what they enclose, as in TeX; capital Greek stays upright, as in TeX.
        m = re.sub(r'<mo stretchy="true" form="(?:prefix|postfix)">([()\[\]|])</mo>',
                   r'<mo lspace="0em" rspace="0em">\1</mo>', m)
        m = re.sub(r"<mo([^>]*)>([()\[\]])</mo>", r'<mo\1 lspace="0em" rspace="0em">\2</mo>', m)
        m = re.sub(r'lspace="0em" rspace="0em" lspace="0em" rspace="0em"', 'lspace="0em" rspace="0em"', m)
        m = re.sub(r"<mi>([Γ-Ω])</mi>", r'<mi mathvariant="normal">\1</mi>', m)
        m = re.sub(r">([^<]+)<", lambda t: ">" + "".join(MARKDOWN_SPECIAL.get(c, c) for c in t.group(1)) + "<", m)
        return " ".join(m.split())
    return [lean(m) for m in found]


def maths_to_html(md):
    numbers, _ = equation_numbers(md)
    rendered = iter(mathml([((m.group("display") or m.group("inline")).strip(), m.group("display") is not None)
                            for m in math_matches(md)]))

    def one(m):
        body = next(rendered)
        if m.group("display") is None:
            return f"<span class=\"mi\">{body}</span>"     # a <math> opening a line would read as an HTML block
        label = m.group("label")
        if not label:
            return f'{m.group("indent")}<span class="eq m">{body}</span>'
        return (f'{m.group("indent")}<span class="eq m" id="{anchor(label)}">{body}'
                f'<span class="eqno">({numbers[label]})</span></span>')

    def stretch(text):
        text = MATH.sub(one, text)
        return EQREF.sub(lambda m: f'<a href="#{anchor(m.group(1))}">({numbers.get(m.group(1), "??")})</a>', text)
    return outside_code(md, stretch)


# ---------------------------------------------------------------------------------------------
# Page (v1.17.2): the manual's print layout, in the book's own type

# Where Parts and chapters open (decided 10 December 2026, for a double-sided, bound print).
# Parts and the Contents open on a right-hand page, the print convention for a book's major
# divisions; chapters only start a new page. The book's chapters are short (two to four pages),
# so opening each on a right-hand page put a blank in front of about half of them: 33 blank
# pages in 155. With chapters on a new page the v1.17.2 edition is 126 pages with 4 blank.
# The manual keeps right-hand chapters (docs/build_manual.py): its chapters are longer, and it
# loses only 5 pages in 103 to them. RECTO = False drops right-hand starts altogether (for a
# PDF read on screen or printed one-sided); which kinds open on the right is is_recto's choice.
RECTO = True
NEW_PAGE = {"glossary", "notation-table", "contents"}      # front sections that start a page
FOOT = (f"font: 9pt {fontface.TEXT}; color: #4a5568; vertical-align: top; "
        "padding-top: 2.5mm; border-top: 0.5pt solid #d5dce5;")
CSS = """
@page { size: A4; margin: 22mm 18mm 24mm 24mm; }
@page :left { margin: 22mm 24mm 24mm 18mm; }
@page :right { @bottom-right { content: counter(page); @FOOT@ }
               @bottom-left { content: "@TITLE@"; @FOOT@ } }
@page :left { @bottom-left { content: counter(page); @FOOT@ }
              @bottom-right { content: "@TITLE@  ·  v@VERSION@"; @FOOT@ } }
@page cover { margin: 0; @bottom-left { content: none; } @bottom-right { content: none; } }
@page blank { @bottom-left { content: none; } @bottom-right { content: none; } }
@CHAPTERS@
.cover { page: cover; width: 210mm; height: 297mm; break-after: page; }
.cover img { width: 210mm; height: 297mm; margin: 0; display: block; }
.blank { page: blank; break-before: page; height: 1px; }

:root { --ink: #1f2933; --head: #142236; --rule: #d5dce5; --panel: #f6f8fb; --blue: #0a7f8f; --link: #0a4f66; }
html { font-family: @TEXTFONT@; font-size: 11pt; line-height: 1.48;
       color: var(--ink); -webkit-print-color-adjust: exact; print-color-adjust: exact; }
body { margin: 0; }
p { margin: 0 0 3.2mm; orphans: 3; widows: 3; }
li { margin: 0 0 1.1mm; orphans: 2; widows: 2; }
ul, ol { margin: 0 0 3.2mm; padding-left: 6mm; }
a { color: var(--link); text-decoration: none; }
strong { color: var(--head); }
h1, h2, h3, h4 { color: var(--head); break-after: avoid; font-weight: 700; }
h2 { font-size: 16.7pt; margin: 6mm 0 2.4mm; padding-bottom: 1mm; border-bottom: 0.6pt solid var(--rule); }
h3 { font-size: 12.5pt; margin: 5mm 0 1.8mm; }
h4 { font-size: 11.2pt; margin: 3.5mm 0 1mm; }
h2 + h3 { margin-top: 2mm; }
/* The first pass's page markers (print_book). Ligatures off: Chromium draws "fi" and "fl" as
   one glyph, which reads back from the PDF as U+FB01 and U+FB02, and the id no longer matches. */
.mark { position: absolute; font: 1pt @MONOFONT@; color: transparent; font-variant-ligatures: none; }

/* Title page */
.titlepage { break-after: page; }
.titleblock { margin-bottom: 4mm; padding-bottom: 1mm; border-bottom: 1.6pt solid var(--head); }
.titleblock img { display: block; width: 100%; height: auto; margin: 0 0 8mm; }
.titleblock h1 { font-size: 26pt; margin: 0 0 1.5mm; }
.titleblock p { margin: 0 0 1.5mm; }
.titleblock p:has(em) { font-size: 14pt; color: #3b4a5c; }
.titleblock p:last-child { font-size: 10.3pt; color: #4a5568; }

/* Front sections, Parts and chapters */
section.newpage, section.chapter, section.part { break-before: page; }
section.part h1 { font-size: 22pt; background: #eef2f7; border-left: 3.5pt solid var(--head);
                  padding: 4mm 6mm; margin: 70mm 0 8mm; }
.opener { margin: 12mm 0 8mm; break-after: avoid; break-inside: avoid; }
.opener .kicker { font: bold 9.2pt @TEXTFONT@; letter-spacing: 2.2pt;
                  text-transform: uppercase; color: var(--blue); margin: 0 0 2mm; }
.opener h2 { font-size: 22.6pt; line-height: 1.15; margin: 0; padding: 0 0 3mm; border-bottom: 2.2pt solid var(--blue); }

/* Contents: dot leaders and page numbers */
.contents .row { display: flex; align-items: baseline; margin: 0; padding: 0.5mm 1.5mm; break-inside: avoid;
                 font-size: 10.4pt; }
.contents .row.chap { margin-top: 3mm; padding: 1mm 1.5mm; background: #f2f5f9; font-weight: 700; }
.contents .row a { color: var(--ink); }
.contents .dots { flex: 1; border-bottom: 0.6pt dotted #9aa5b1; margin: 0 1.5mm; transform: translateY(-0.8mm); }
.contents .pg { flex: none; min-width: 7mm; text-align: right; }

/* Code, diagrams, equations */
code { font-family: @MONOFONT@; font-size: 9.3pt;
       background: #f3f5f8; border: 0.5pt solid #dbe1e8; border-radius: 1.5pt; padding: 0.2mm 0.8mm; }
pre { background: var(--panel); border: 0.5pt solid var(--rule); border-left: 3pt solid var(--blue);
      padding: 3mm 4mm; margin: 0 0 3.6mm; break-inside: avoid; white-space: pre; overflow: hidden; }
pre:has(code.language-python), pre:has(code.language-c) { break-inside: auto; }   /* the listings run long: they may cross a page */
pre code { background: none; border: 0; padding: 0; font-size: 9.1pt; line-height: 1.45; color: #1a202c; }
.eq { display: block; white-space: pre-wrap; background: var(--panel); border: 0.5pt solid #e1e6ed;
      border-left: 3pt solid #26354a; padding: 2.4mm 4mm; margin: 0.5mm 0 0; break-inside: avoid; line-height: 1.6; }
p:has(> .eq) { margin-bottom: 3.6mm; break-inside: avoid; }
@FONTFACE@
math { font-family: 'STIX Two Math', math; font-size: 108%; }
.eq.m { display: flex; align-items: center; white-space: normal; line-height: 1.3; padding: 2mm 4mm; }
.eq.m math { flex: 1; margin: 0; }
mtd { padding: 0.1em 0; }
.eqno { flex: none; margin-left: 4mm; font-size: 10.2pt; color: #4a5568; }
.eq sub, .eq sup, p sub, p sup, li sub, li sup, td sub, td sup { font-size: 70%; line-height: 0; }

/* Tables */
table { border-collapse: collapse; width: 100%; margin: 1mm 0 4mm; font-size: 9.6pt; line-height: 1.35; }
thead { display: table-header-group; }
tr { break-inside: avoid; }
th, td { border: 0.5pt solid #d3dbe5; padding: 1.3mm 2mm; vertical-align: top; text-align: left; }
th { background: #dcebee; color: var(--head); font-weight: 700; }
td code { font-size: 8.8pt; }

/* "What was tried" and other asides */
blockquote { margin: 1mm 0 4mm; padding: 3mm 4.5mm 0.5mm; background: var(--panel); border: 0.5pt solid var(--rule);
             border-left: 3pt solid var(--blue); break-inside: avoid; }
blockquote p:first-child strong { font-size: 11.6pt; }
img { max-width: 100%; }
td img { min-width: 27mm; display: block; }   /* the Fourier table's thumbnails (M3.1) */
"""

HEAD = re.compile(r'<h([12]) id="([^"]+)">(.*?)</h\1>', re.S)
NUMBERED = re.compile(r"^(M\d+|\d+|Appendix [A-Z])\.")


def plain(text):
    return html.unescape(re.sub(r"<[^>]+>", "", text)).strip()


def render_body(md):
    import markdown
    return markdown.markdown(
        maths_to_html(link_citations(md)), extensions=["tables", "fenced_code", "toc", "sane_lists", "md_in_html"],
        extension_configs={"toc": {"slugify": build_manual.github_slug}})


def split_blocks(body):
    """[(kind, id, title html, html)]: kind 'pre' (cover text before the first heading), 'part'
    (a # Part or # Appendices), 'chapter' (a numbered ##) or 'front' (any other ##)."""
    marks = []
    for m in HEAD.finditer(body):
        level, sid, title = m.group(1), m.group(2), m.group(3)
        if level == "1" and not (sid.startswith("part-") or sid == "appendices"):
            continue                                     # the book's own title
        kind = "part" if level == "1" else ("chapter" if NUMBERED.match(plain(title)) else "front")
        marks.append((m.start(), kind, sid, title))
    blocks = [("pre", None, None, body[:marks[0][0]] if marks else body)]
    for i, (start, kind, sid, title) in enumerate(marks):
        end = marks[i + 1][0] if i + 1 < len(marks) else len(body)
        blocks.append((kind, sid, title, body[start:end]))
    return blocks


def is_recto(kind, sid):
    """True for the blocks that open on a right-hand page when RECTO is set: the Parts (and the
    Appendices, which split_blocks counts as a Part) and the Contents. Chapters are left out on
    purpose (see RECTO): they open on a new page, the CSS's break-before, whichever side it is."""
    return kind == "part" or sid == "contents"


def chapter_page_css(chapters):
    """One named page per chapter, so its right-hand pages carry its title in the footer."""
    rules = []
    for n, label in chapters:
        if len(label) > 72:
            label = label[:71].rstrip() + "…"
        label = label.replace("\\", "\\\\").replace('"', '\\"')
        rules.append(f'@page ch{n}:right {{ @bottom-left {{ content: "{label}"; {FOOT} }} }}')
    return "\n".join(rules)


def contents_html(section, pages, part_ids):
    """The Contents list with dot leaders and page numbers; the bold Part lines become rows too."""
    def row(anchor_id, text, cls=""):
        label = f'<a href="#{anchor_id}">{text}</a>' if anchor_id else f"<span>{text}</span>"
        number = pages.get(anchor_id, "000") if anchor_id else ""
        return (f'<p class="row {cls}">{label}<span class="dots"></span><span class="pg">{number}</span></p>')

    section = re.sub(r'<li>\s*<a href="#([^"]+)">(.*?)</a>\s*</li>',
                     lambda m: row(m.group(1), m.group(2)), section, flags=re.S)
    section = re.sub(r"</?ul>", "", section)
    return re.sub(r"<p><strong>(.*?)</strong></p>",
                  lambda m: row(part_ids.get(plain(m.group(1))), m.group(1), "chap"), section, flags=re.S)


def layout(body, edition, pages=None, blanks=(), markers=False):
    """The page layout: cover, title page, then every Part and chapter as its own <section>.
    pages maps heading ids to page numbers for the Contents; blanks lists the ids that get a
    blank page in front (so that they open on a right-hand page); markers puts an invisible
    @@id@@ token in every Part and chapter so a first pass can find their pages."""
    pages = pages or {}
    blocks = split_blocks(body)
    part_ids = {plain(title): sid for kind, sid, title, _ in blocks if kind == "part"}
    out, chapters, part_name = [], [], ""
    if (HERE / "images" / "cover.svg").exists():
        out.append(f'<div class="cover"><img src="images/cover.svg" alt="{TITLE}: cover"></div>')
        if RECTO:
            out.append('<div class="blank"></div>')              # inside of the cover
    for kind, sid, title, part in blocks:
        if kind == "pre":
            out.append(f'<section class="titlepage">{part}</section>')
            continue
        if markers:
            part = part.replace(f'id="{sid}">', f'id="{sid}"><span class="mark">@@{sid}@@</span>', 1)
        if sid in blanks:
            out.append('<div class="blank"></div>')
        if kind == "part":
            part_name = plain(title)
            out.append(f'<section class="part" id="sec-{sid}">{part}</section>')
        elif kind == "chapter":
            n = len(chapters) + 1
            chapters.append((n, plain(title)))
            part = HEAD.sub(lambda m: f'<header class="opener"><p class="kicker">{html.escape(part_name) or "&nbsp;"}</p>'
                                      f'{m.group(0)}</header>', part, count=1)
            out.append(f'<section class="chapter" id="sec-{sid}" style="page: ch{n}">{part}</section>')
        else:
            if sid == "contents":
                part = contents_html(part, pages, part_ids)
            cls = "frontsec newpage" if sid in NEW_PAGE or sid == "contents" else "frontsec"
            out.append(f'<section class="{cls}" id="sec-{sid}">{part}</section>')
    css = (CSS.replace("@FOOT@", FOOT).replace("@FONTFACE@", fontface.font_css("../fonts/"))
           .replace("@TEXTFONT@", fontface.TEXT).replace("@MONOFONT@", fontface.MONO).replace("@TITLE@", TITLE).replace("@VERSION@", edition)
           .replace("@CHAPTERS@", chapter_page_css(chapters)))
    return (f"<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\">"
            f"<title>{TITLE} (v{edition})</title><style>{css}</style></head><body>{''.join(out)}</body></html>")


FIT_EQUATIONS_JS = """() => {
  document.querySelectorAll('.eq, pre, table').forEach(e => {
    const avail = e.parentElement.clientWidth, need = Math.max(e.scrollWidth, e.getBoundingClientRect().width);
    if (need > avail - 6) e.style.zoom = String(Math.floor(980 * avail / need) / 1000);
  });
}"""


def print_pdf(html_text, pdf_path):
    from playwright.sync_api import sync_playwright
    page_html = BOOK.parent / ".book-print.html"       # next to the book so images/ resolves
    page_html.write_text(html_text, encoding="utf-8")
    try:
        with sync_playwright() as p:
            browser = p.chromium.launch()
            page = browser.new_page()
            page.goto(page_html.as_uri())
            page.wait_for_load_state("networkidle")
            page.evaluate("document.fonts.ready.then(() => true)")
            # Chromium shrinks the whole printed document to fit its widest element, so one wide
            # display equation would shrink every page (v1.18.2: the body printed at 73%). Fit
            # each equation, diagram and table to the text block on its own instead; the page is laid out at the
            # text block's width (A4 less margins, 168 mm) so the measurements are the printed ones.
            page.set_viewport_size({"width": 635, "height": 900})
            page.emulate_media(media="print")
            page.evaluate(FIT_EQUATIONS_JS)
            page.evaluate("Promise.all(Array.from(document.images).map(i => i.decode().catch(() => null)))")
            page.pdf(path=str(pdf_path), prefer_css_page_size=True, print_background=True,
                     outline=True, tagged=True)
            browser.close()
    finally:
        page_html.unlink(missing_ok=True)


def page_texts(pdf_path):
    from pypdf import PdfReader
    return [pg.extract_text() or "" for pg in PdfReader(str(pdf_path)).pages]


def squeeze(text):
    """Letters and digits only, ligatures undone: for finding a heading in a page's text."""
    return re.sub(r"\W+", "", unicodedata.normalize("NFKD", text)).lower()


def print_book(md, edition, pdf_path):
    """Two passes. The first prints with invisible markers to find the page of every Part and
    chapter; from those, the blank pages that put each Part on a right-hand page and the Contents
    page numbers are worked out (a chapter's length does not depend on the side it starts on:
    the mirrored margins keep the text width), and the second pass prints the book."""
    body = render_body(md)
    print_pdf(layout(body, edition, markers=True), pdf_path)
    found = {}
    for i, text in enumerate(page_texts(pdf_path), start=1):
        # NFKC undoes ligatures, a second guard beside the .mark CSS: an id with "fi" or
        # "fl" in it, such as scope-and-verification, can come back with U+FB01 or U+FB02 in
        # place of the two letters. Without either guard the eight such ids were not found and
        # the Manual workflow failed on every push from 573bb9a to 9d8a5ec (fixed in d0eac9e).
        for anchor_id in re.findall(r"@@([a-z0-9-]+)@@",
                                  re.sub(r"\s+", "", unicodedata.normalize("NFKC", text))):
            found.setdefault(anchor_id, i)
    order = [(kind, sid, plain(title)) for kind, sid, title, _ in split_blocks(body)[1:]]
    missing = [sid for _, sid, _ in order if sid not in found]
    if missing:
        raise SystemExit(f"layout pass did not find the page of: {', '.join(missing)}")
    blanks, shift, pages = set(), 0, {}
    for kind, sid, _ in order:
        if RECTO and is_recto(kind, sid) and (found[sid] + shift) % 2 == 0:
            blanks.add(sid)
            shift += 1
        pages[sid] = found[sid] + shift
    print_pdf(layout(body, edition, pages=pages, blanks=blanks), pdf_path)
    texts = page_texts(pdf_path)
    problems = []
    for kind, sid, title in order:
        page = pages[sid]
        if page > len(texts) or squeeze(title)[:20] not in squeeze(texts[page - 1]):
            problems.append(f"'{title}' is not on page {page}")
        elif RECTO and is_recto(kind, sid) and page % 2 == 0:
            problems.append(f"'{title}' starts on a left-hand page ({page})")
    if problems:
        raise SystemExit("layout check failed (the PDF was written): " + "; ".join(problems))
    return len(texts), len(blanks)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true", help="check only; write nothing")
    ap.add_argument("--out", type=pathlib.Path, default=HERE)
    a = ap.parse_args()

    version = build_manual.project_version()
    md = BOOK.read_text(encoding="utf-8")
    problems = check(md, version)
    for p in problems:
        print(f"::error file=docs/theory/{BOOK.name}::{p}" if os.environ.get("GITHUB_ACTIONS") else f"error: {p}")
    if problems:
        return 1
    edition = target_version(md)
    print(f"book (edition for v{edition}) matches v{version}")
    if a.check:
        return 0

    a.out.mkdir(parents=True, exist_ok=True)
    pdf = a.out / f"The-DSP-Behind-NeonSynth-v{edition}.pdf"
    count, blanks = print_book(md, edition, pdf)
    print(f"wrote {pdf} ({pdf.stat().st_size // 1024} KiB, {count} pages, {blanks} blank)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
