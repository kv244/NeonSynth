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
    a #section (in the book or another Markdown file) at a heading that exists.
The book in the repository is never changed; the PDF is built from it as it is, and is
named and footed with the edition's own version (the "Target instrument" line).

It is printed the way docs/build_manual.py prints the manual (Markdown -> HTML ->
Chromium through Playwright), and borrows that script's version, heading-anchor and
slug functions; the page style is the book's own.

Since v1.17.1 the book holds the Mathematical Compendium as its Part I, and all its maths is
LaTeX, printed as MathML (see "Maths" below; the check also requires every \eqref to name a
labelled equation, and no label to be used twice). Diagrams and pseudocode are ```text blocks,
printed in monospace.

Needs: pip install -r docs/requirements-manual.txt (Markdown, Playwright, and pandoc through
pypandoc_binary) && playwright install chromium
"""
import argparse
import os
import pathlib
import re
import sys

HERE = pathlib.Path(__file__).resolve().parent
DOCS = HERE.parent
BOOK = HERE / "DSP-Behind-NeonSynth.md"
TITLE = "The DSP Behind NeonSynth"

sys.dont_write_bytecode = True                  # no __pycache__ left in docs/
sys.path.insert(0, str(DOCS))
import build_manual  # noqa: E402  (docs/build_manual.py: project_version, heading_anchors, github_slug)

REPO_TAG_LINK = re.compile(r"github\.com/kv244/NeonSynth/(?:blob|tree)/v(\d+\.\d+\.\d+)")
TARGET = re.compile(r"Target instrument:\s*NeonSynth v(\d+\.\d+\.\d+)")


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
        target, _, fragment = link.partition("#")
        path = (BOOK.parent / target).resolve() if target else BOOK
        if target and not path.exists():
            problems.append(f"broken relative link: {link}")
            continue
        if fragment and path.suffix == ".md":
            found = anchors if path == BOOK else build_manual.heading_anchors(path.read_text(encoding="utf-8"))
            if fragment not in found:
                problems.append(f"link to a missing section: {link}")
    return problems + math_problems(md)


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
                  r"|(?<![\\$\w])\$(?P<inline>[^\s$][^$\n]*?(?<![\s\\]))\$(?![\w$])", re.S | re.M)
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
# Page

CSS = """
@page { size: A4; margin: 17mm 18mm 20mm 18mm;
  @bottom-left  { content: "%(title)s (v%(version)s)"; vertical-align: top; padding-top: 2.5mm;
                  border-top: 0.5pt solid #d5dce5; font: 8pt Georgia, Lora, 'DejaVu Serif', serif; color: #4a5568; }
  @bottom-right { content: "Page " counter(page) " of " counter(pages); vertical-align: top; padding-top: 2.5mm;
                  border-top: 0.5pt solid #d5dce5; font: 8pt Georgia, Lora, 'DejaVu Serif', serif; color: #4a5568; } }
:root { --ink: #1f2933; --head: #142236; --rule: #d5dce5; --panel: #f6f8fb; --blue: #1b8bd0; --link: #0b79b8; }
html { font-family: Georgia, Lora, 'TeX Gyre Pagella', 'DejaVu Serif', serif; font-size: 10.2pt; line-height: 1.48;
       color: var(--ink); -webkit-print-color-adjust: exact; print-color-adjust: exact; }
body { margin: 0; }
p { margin: 0 0 3.2mm; orphans: 3; widows: 3; }
li { margin: 0 0 1.1mm; orphans: 2; widows: 2; }
ul, ol { margin: 0 0 3.2mm; padding-left: 6mm; }
a { color: var(--link); text-decoration: none; }
strong { color: var(--head); }
h1, h2, h3, h4 { color: var(--head); break-after: avoid; font-weight: 700; }
h2 { font-size: 15.5pt; margin: 6mm 0 2.4mm; padding-bottom: 1mm; border-bottom: 0.6pt solid var(--rule); }
h3 { font-size: 11.6pt; margin: 4.5mm 0 1.6mm; }
h2 + h3 { margin-top: 2mm; }

/* Title block (page 1) */
.titleblock { border-bottom: 1.6pt solid var(--head); margin-bottom: 4mm; padding-bottom: 1mm; }
.titleblock img { display: block; width: 100%%; height: auto; margin: 0 0 6mm; }
.titleblock h1 { font-size: 24pt; margin: 0 0 1mm; }
.titleblock p { margin: 0 0 1.5mm; }
.titleblock p:has(em) { font-size: 13pt; color: #3b4a5c; }
.titleblock p:last-child { font-size: 9.5pt; color: #4a5568; }

/* Parts: a shaded band with a dark rule on the left */
h1[id^="part-"], h1#appendices { font-size: 19pt; background: #eef2f7; border-left: 3.5pt solid var(--head);
                  padding: 2.6mm 5mm; margin: 4mm 0 5mm; }
#glossary, h1[id^="part-"], #appendices { break-before: page; }

/* Contents */
.contents { margin-bottom: 4mm; }
.contents p { margin: 0; padding: 0.9mm 1.5mm; background: #f2f5f9; border-bottom: 0.5pt dotted #b9c3cf; }
.contents ul { list-style: none; padding: 0; margin: 0 0 1mm; }
.contents li { margin: 0; padding: 0.45mm 1.5mm; border-bottom: 0.5pt dotted #c9d1db; font-size: 9.6pt; }
.contents a { color: var(--ink); }

/* Code, diagrams, equations */
code { font-family: 'Liberation Mono', Consolas, 'DejaVu Sans Mono', monospace; font-size: 8.6pt;
       background: #f3f5f8; border: 0.5pt solid #dbe1e8; border-radius: 1.5pt; padding: 0.2mm 0.8mm; }
pre { background: var(--panel); border: 0.5pt solid var(--rule); border-left: 3pt solid var(--blue);
      padding: 3mm 4mm; margin: 0 0 3.6mm; break-inside: avoid; white-space: pre; overflow: hidden; }
pre code { background: none; border: 0; padding: 0; font-size: 8.4pt; line-height: 1.45; color: #1a202c; }
.eq { display: block; white-space: pre-wrap; background: var(--panel); border: 0.5pt solid #e1e6ed;
      border-left: 3pt solid #26354a; padding: 2.4mm 4mm; margin: 0.5mm 0 0; break-inside: avoid; line-height: 1.6; }
p:has(> .eq) { margin-bottom: 3.6mm; break-inside: avoid; }
@font-face { font-family: 'STIX Two Math'; src: url('fonts/STIXTwoMath-Regular.woff2') format('woff2'); }
math { font-family: 'STIX Two Math', math; font-size: 108%%; }
.eq.m { display: flex; align-items: center; white-space: normal; line-height: 1.3; padding: 2mm 4mm; }
.eq.m math { flex: 1; margin: 0; }
mtd { padding: 0.1em 0; }
.eqno { flex: none; margin-left: 4mm; font-size: 9.4pt; color: #4a5568; }
.eq sub, .eq sup, p sub, p sup, li sub, li sup, td sub, td sup { font-size: 70%%; line-height: 0; }

/* Tables */
table { border-collapse: collapse; width: 100%%; margin: 1mm 0 4mm; font-size: 8.9pt; line-height: 1.35; }
thead { display: table-header-group; }
tr { break-inside: avoid; }
th, td { border: 0.5pt solid #d3dbe5; padding: 1.3mm 2mm; vertical-align: top; text-align: left; }
th { background: #eef3f8; color: var(--head); font-weight: 700; }
td code { font-size: 8.2pt; }

/* "What was tried" and other asides */
blockquote { margin: 1mm 0 4mm; padding: 3mm 4.5mm 0.5mm; background: var(--panel); border: 0.5pt solid var(--rule);
             border-left: 3pt solid var(--blue); }
blockquote p:first-child strong { font-size: 10.8pt; }
"""


def to_html(md, version):
    import markdown
    body = markdown.markdown(
        maths_to_html(md), extensions=["tables", "fenced_code", "toc", "sane_lists", "md_in_html"],
        extension_configs={"toc": {"slugify": build_manual.github_slug}})
    css = CSS % {"title": TITLE, "version": version}
    return (f"<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\">"
            f"<title>{TITLE} (v{version})</title><style>{css}</style></head><body>{body}</body></html>")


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
            page.evaluate("Promise.all(Array.from(document.images).map(i => i.decode().catch(() => null)))")
            page.pdf(path=str(pdf_path), prefer_css_page_size=True, print_background=True)
            browser.close()
    finally:
        page_html.unlink(missing_ok=True)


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
    print_pdf(to_html(md, edition), pdf)
    print(f"wrote {pdf} ({pdf.stat().st_size // 1024} KiB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
