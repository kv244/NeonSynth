# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
"""Checks the user manual against the source and prints it to PDF.

    python docs/build_manual.py --check                  # checks only
    python docs/build_manual.py                          # checks, then writes the PDF to docs/
    python docs/build_manual.py --out build/manual       # ... or to another folder (CI does this)

The check fails (exit 1) when the manual does not match the code it ships with:
  * "Applies to" and the source tag must name the version in CMakeLists.txt;
  * every relative link and image must point at a file that exists, and a link to
    a #section (in the manual or another Markdown file) at a heading that exists;
  * the cover (docs/images/cover.json) must have been redrawn for that version.
The manual in the repository is never changed. The PDF is built from a copy that
gets a line stating the version, the commit and the build date (the Version line
and date at the top of the manual are still written by hand).

The PDF is laid out for print (v1.17.2): A4, mirrored margins, every ## section on a new
right-hand page (numbered "Chapter N" from Getting started on), page numbers in the outside
corner, the chapter in the footer, and a Contents with page numbers. It is printed twice: the
first print finds each heading's page (pypdf reads it back), the second is the manual; the build
fails if a chapter is not where the Contents says. Set RECTO = False for new-page-only starts.

Needs: pip install -r docs/requirements-manual.txt && playwright install chromium
"""
import argparse
import datetime
import html
import json
import os
import pathlib
import re
import subprocess
import sys
import unicodedata

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import fontface  # noqa: E402  (docs/fontface.py: the typeface both PDFs share)
ROOT = HERE.parent
MANUAL = HERE / "NeonSynth-User-Manual.md"


def project_version():
    text = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    return re.search(r"project\(NeonSynth VERSION\s+(\d+\.\d+\.\d+)", text).group(1)


def check(md, version):
    problems = []
    m = re.search(r"\*\*Applies to:\*\*\s*NeonSynth v(\d+\.\d+\.\d+), source tag `v(\d+\.\d+\.\d+)`", md)
    if not m:
        problems.append("the 'Applies to' line is missing or not in the usual form")
    else:
        for found in m.groups():
            if found != version:
                problems.append(f"the manual says v{found} but CMakeLists.txt says v{version}: "
                                f"update 'Applies to' (and the Version line) for this release")
                break
    for link in re.findall(r"\]\(([^)\s]+)\)", md):
        if re.match(r"[a-z]+:", link):
            continue
        target, _, fragment = link.partition("#")
        path = MANUAL.parent / target if target else MANUAL
        if target and not path.exists():
            problems.append(f"broken relative link: {link}")
            continue
        # A section link must name a heading that exists: the file alone is not enough
        # (five manual links once pointed at README sections that had been removed).
        if fragment and path.suffix == ".md":
            text = md if path == MANUAL else path.read_text(encoding="utf-8")
            if fragment not in heading_anchors(text):
                problems.append(f"link to a missing section: {link}")
    cover = HERE / "images" / "cover.json"
    if cover.exists():
        drawn = json.loads(cover.read_text(encoding="utf-8")).get("version")
        if drawn != version:
            problems.append(f"the cover says v{drawn} but CMakeLists.txt says v{version}: run "
                            f"docs/figures/cover.py --date \"<release date>\"")
    return problems


def heading_anchors(md):
    """The #anchors GitHub gives a Markdown file's headings: the slug of each heading,
    with -1, -2 ... added to repeats (code blocks are skipped)."""
    anchors, seen = set(), {}
    text = re.sub(r"^```.*?^```", "", md, flags=re.S | re.M)
    for heading in re.findall(r"^#{1,6}\s+(.+?)\s*#*\s*$", text, flags=re.M):
        plain = re.sub(r"[`*_]|\[([^\]]*)\]\([^)]*\)", lambda m: m.group(1) or "", heading)
        slug = github_slug(plain)
        count = seen.get(slug, 0)
        anchors.add(slug if count == 0 else f"{slug}-{count}")
        seen[slug] = count + 1
    return anchors


def github_slug(value, separator="-"):
    """Heading ids the way GitHub makes them, so the manual's #anchors work in the PDF too."""
    value = unicodedata.normalize("NFKD", value).lower().strip()
    value = re.sub(r"[^\w\- ]", "", value)
    return value.replace(" ", separator)


# Print layout (v1.17.2): A4, mirrored margins for binding (inner 24 mm, outer 18 mm), page number
# in the outside corner, running footer with the chapter on right-hand pages. Every chapter (each
# ## heading) opens on a new page, on a right-hand page when RECTO is set; Contents gets page numbers.
RECTO = True
FRONT_MATTER = {"whats-new-in-this-version", "contents"}   # ## sections that get no chapter number
FOOT = f"font-family: {fontface.TEXT}; font-size: 9pt; color: #4a5568;"
CSS = """
@page { size: A4; margin: 22mm 18mm 22mm 24mm; }
@page :left { margin: 22mm 24mm 22mm 18mm; }
@page :right { @bottom-right { content: counter(page); %(foot)s }
               @bottom-left { content: "NeonSynth User Manual"; %(foot)s } }
@page :left { @bottom-left { content: counter(page); %(foot)s }
              @bottom-right { content: "NeonSynth User Manual  ·  v%(short)s"; %(foot)s } }
@page cover { margin: 0; @bottom-left { content: none; } @bottom-right { content: none; } }
@page blank { @bottom-left { content: none; } @bottom-right { content: none; } }
%(fontface)s
%(chapter_pages)s
.cover { page: cover; width: 210mm; height: 297mm; break-after: page; }
.cover img { width: 210mm; height: 297mm; max-width: none; max-height: none; margin: 0; display: block; }
.blank { page: blank; break-before: page; height: 1px; }
section.chapter { break-before: page; }
html { font-family: %(textfont)s; font-size: 11pt; line-height: 1.48; color: #1f2933; }
strong { color: #142236; }
h1, h2, h3, h4 { color: #142236; font-weight: 700; }
body { margin: 0; }
h1 { font-size: 28pt; margin: 18mm 0 8mm; letter-spacing: -0.3pt; }
.opener { margin: 14mm 0 9mm; break-after: avoid; break-inside: avoid; }
.opener .kicker { font-size: 9.2pt; font-weight: bold; letter-spacing: 2.2pt; text-transform: uppercase;
                  color: #0a7f8f; margin: 0 0 2mm; }
.opener h2 { font-size: 22.6pt; line-height: 1.15; margin: 0; padding: 0 0 3mm; border-bottom: 2.2pt solid #0a7f8f; }
h3 { font-size: 12.5pt; margin: 5mm 0 1.8mm; break-after: avoid; }
h4 { font-size: 11.2pt; margin: 3.5mm 0 1mm; break-after: avoid; }
h3 + p, h4 + p, h3 + ul, h4 + ul, h3 + ol { break-before: avoid; }
p, li { orphans: 3; widows: 3; }
a { color: #0a4f66; text-decoration: none; }
img { max-width: 100%%; max-height: 185mm; width: auto; height: auto; display: block; margin: 3mm auto 1.5mm; }
img[alt$="signature"] { width: 58mm; margin: 2mm 0 0; }
p:has(> img) { break-after: avoid; break-inside: avoid; margin: 0; }
p:has(> img) + p { font-size: 9.7pt; break-before: avoid; color: #333; }
table { border-collapse: collapse; width: 100%%; margin: 3mm 0; font-size: 9.6pt; line-height: 1.35; }
table.short { break-inside: avoid; }
thead { display: table-header-group; }
tr { break-inside: avoid; }
th, td { overflow-wrap: break-word; border: 0.4pt solid #8a8a8a; padding: 1.2mm 2mm; vertical-align: top; text-align: left; }
/* break-word, not anywhere: a column is never narrower than its longest word (the preset list's
   Category column used to break "Keys" and "Bass" in two) */
th { background: #dcebee; }
/* the parameter reference: set widths, so the three name columns get room and Range gives it up */
table.params { table-layout: fixed; font-size: 8.8pt; }
table.params th, table.params td { padding: 1mm 1.2mm; }
table.params code { font-size: 8.3pt; }
code { font-family: %(monofont)s; font-size: 9.3pt; }
pre { font-family: %(monofont)s; font-size: 9.1pt; background: #f2f2f2; padding: 2mm; break-inside: avoid; white-space: pre-wrap; }
.eq { display: block; white-space: pre-wrap; background: #f2f2f2; border-left: 2.5pt solid #333; padding: 2mm 3mm; margin: 2mm 0 3.5mm; line-height: 1.7; break-inside: avoid; }
sub, sup { font-size: 70%%; line-height: 0; }
.sum { display: inline-flex; flex-direction: column; align-items: center; vertical-align: middle; line-height: 1.05; margin: 0 0.3mm; }
.sum .lim { font-size: 70%%; }
hr { border: 0; border-top: 0.4pt solid #888; margin: 5mm 0; }
.toc .row { display: flex; align-items: baseline; margin: 0; break-inside: avoid; }
.toc .chap { font-weight: bold; margin-top: 2.6mm; break-after: avoid; }
.toc .sub { margin-top: 0.6mm; font-size: 10.3pt; }
.toc .sub .num { width: 15mm; }
.toc .num { width: 9mm; flex: none; color: #0a7f8f; }
.toc .row a { color: #111; }
.toc .dots { flex: 1; border-bottom: 0.6pt dotted #999; margin: 0 1.5mm; transform: translateY(-0.8mm); }
.toc .pg { flex: none; min-width: 7mm; text-align: right; }
.mark { position: absolute; font: 1pt %(monofont)s; color: transparent; font-variant-ligatures: none; }
.buildinfo { font-size: 9.2pt; color: #444; margin-top: 8mm; }
.fineprint { font-size: 8.1pt; line-height: 1.35; color: #444; margin-top: 10mm; padding-top: 3mm; border-top: 0.4pt solid #999; text-align: justify; }
.fineprint + .buildinfo { margin-top: 3mm; }
"""


def chapter_page_css(chapters):
    """One named page per numbered chapter, so its right-hand pages carry its title in the footer."""
    rules = []
    for num, title in chapters:
        label = f"{num}  ·  {html.unescape(re.sub(r'<[^>]+>', '', title))}".replace('"', '\\\\"')
        rules.append(f'@page ch{num}:right {{ @bottom-left {{ content: "{label}"; {FOOT} }} }}')
    return "\n".join(rules)


GITHUB_COVER = re.compile(r"<!-- github-cover.*?<!-- /github-cover -->\s*", re.S)


EQUATION = re.compile(r"^([ \t]*)```equation[ \t]*\n(.*?)\n[ \t]*```[ \t]*$", re.S | re.M)
SCRIPT = re.compile(r"([\^_])(?:\{([^{}]*)\}|([A-Za-z0-9]+))")
SUM_LIMITS = re.compile(r"Σ<sub>([^<]*)</sub><sup>([^<]*)</sup>")
MARKDOWN_SPECIAL = {"*": "&#42;", "_": "&#95;", "[": "&#91;", "]": "&#93;", "`": "&#96;", "\\": "&#92;"}


def equation_html(text):
    """Plain-text equation -> HTML: x_{..} / x^{..} become <sub> / <sup>, and Σ_{a}^{b} gets its
    limits stacked under and over the sign. Same markup as docs/theory/build_book.py."""
    def script(m):
        tag = "sup" if m.group(1) == "^" else "sub"
        inner = m.group(2) if m.group(2) is not None else m.group(3)
        return f"<{tag}>{SCRIPT.sub(script, inner)}</{tag}>"

    out = SCRIPT.sub(script, html.escape(text, quote=False))
    out = SUM_LIMITS.sub(lambda m: f'<span class="sum"><span class="lim">{m.group(2)}</span>Σ'
                                   f'<span class="lim">{m.group(1)}</span></span>', out)
    out = "".join(MARKDOWN_SPECIAL.get(c, c) for c in out)       # keep Markdown off the result
    return "<br>".join(line.rstrip() for line in out.split("\n"))


def equations_to_html(md):
    """Each ```equation block becomes one inline-HTML line (also works inside list items)."""
    def block(m):
        indent = m.group(1)
        lines = [ln[len(indent):] if ln.startswith(indent) else ln.lstrip() for ln in m.group(2).split("\n")]
        return f'{indent}<span class="eq">{equation_html(chr(10).join(lines))}</span>'
    return EQUATION.sub(block, md)


def render_body(md, version, sha):
    """Markdown -> HTML body (cover, title block, then the ## sections), before page layout."""
    import markdown
    md = GITHUB_COVER.sub("", md)          # the cover shown on GitHub; the PDF has its own full page
    built = datetime.date.today().isoformat()
    md = md.rstrip() + (f"\n\n<p class=\"buildinfo\">PDF built {built} from NeonSynth v{version}"
                        f"{f', commit {sha}' if sha else ''}.</p>\n")
    return markdown.markdown(
        equations_to_html(md), extensions=["tables", "fenced_code", "toc", "sane_lists"],
        extension_configs={"toc": {"slugify": github_slug}})


H2 = re.compile(r'<h2 id="([^"]+)">(.*?)</h2>', re.S)
HEADING = re.compile(r'<h([23]) id="([^"]+)">')


def split_sections(body):
    """[(id, title, html)] for each ## section; the part before the first ## has id None."""
    starts = [m.start() for m in H2.finditer(body)]
    parts = [(None, None, body[:starts[0]] if starts else body)]
    for a, b in zip(starts, starts[1:] + [len(body)]):
        m = H2.match(body, a)
        parts.append((m.group(1), m.group(2), body[a:b]))
    return parts


def mark_short_tables(section_html):
    """Tables of up to 14 rows stay on one page; longer ones split between rows, header repeated."""
    def one(m):
        rows = m.group(0).count("<tr")
        return m.group(0).replace("<table>", '<table class="short">', 1) if rows <= 14 else m.group(0)
    return re.sub(r"<table>.*?</table>", one, section_html, flags=re.S)


# Widths in %% of the text: #, In the window, Host name, ID, pedalboard, Range, Default, Unit, Sources.
PARAM_WIDTHS = (3.5, 14, 12.5, 15.5, 15.5, 12.5, 8.5, 7.5, 10.5)


def size_parameter_table(section_html):
    """Gives the parameter reference its column widths, and lets a long name break at _ or a capital."""
    def one(m):
        if "<th>pedalboard</th>" not in m.group(0):
            return m.group(0)
        cols = "".join(f'<col style="width: {w}%">' for w in PARAM_WIDTHS)
        body = re.sub(r"<code>(.*?)</code>",
                      lambda c: "<code>" + re.sub(r"(?<=_)|(?<=[a-z])(?=[A-Z])", "<wbr>", c.group(1)) + "</code>",
                      m.group(0))
        return body.replace("<table>", f'<table class="params"><colgroup>{cols}</colgroup>', 1)
    return re.sub(r"<table>.*?</table>", one, section_html, flags=re.S)


def contents_html(section_html, numbers, pages):
    """The Contents list as a table of contents: chapter numbers, dot leaders and page numbers."""
    m = re.search(r"<ul>.*</ul>", section_html, re.S)
    if not m:
        return section_html
    rows = []
    for anchor, text in re.findall(r'<a href="#([^"]+)">(.*?)</a>', m.group(0)):
        # (Python-Markdown reads the two-space-indented list as flat: the level comes from the anchor.)
        level = "chap" if anchor in numbers or anchor in FRONT_MATTER else "sub"
        num = numbers.get(anchor)
        rows.append(f'<p class="row {level}"><span class="num">{num or ""}</span><a href="#{anchor}">{text}</a>'
                    f'<span class="dots"></span><span class="pg">{pages.get(anchor, "000")}</span></p>')
    return section_html[:m.start()] + f'<div class="toc">{"".join(rows)}</div>' + section_html[m.end():]


def layout(body, version, pages=None, blanks=(), markers=False):
    """The page layout: cover, title pages, then each ## section in its own <section>, numbered
    chapters with an opener. pages maps heading ids to page numbers for the Contents; blanks lists
    the section ids that get a blank page in front (so that they open on a right-hand page);
    markers puts an invisible @@id@@ token in every ## and ### so a first pass can find their pages."""
    sections = split_sections(body)
    numbers, chapters, n = {}, [], 0
    for sid, title, _ in sections[1:]:
        if sid not in FRONT_MATTER:
            n += 1
            numbers[sid] = n
            chapters.append((n, title))
    out = []
    if (HERE / "images" / "cover.svg").exists():
        out.append('<div class="cover"><img src="images/cover.svg" alt="NeonSynth User Manual cover"></div>')
        if RECTO:
            out.append('<div class="blank"></div>')              # inside of the cover
    for sid, title, part in sections:
        if markers:
            part = HEADING.sub(lambda m: f'{m.group(0)}<span class="mark">@@{m.group(2)}@@</span>', part)
        part = size_parameter_table(mark_short_tables(part))
        if sid is None:
            out.append(f'<section class="front">{part}</section>')
            continue
        if sid == "contents":
            part = contents_html(part, numbers, pages or {})
        num = numbers.get(sid)
        kicker = f"Chapter {num}" if num else ""
        part = H2.sub(lambda m: f'<header class="opener"><p class="kicker">{kicker or "&nbsp;"}</p>'
                                f'{m.group(0)}</header>', part, count=1)
        if sid in blanks:
            out.append('<div class="blank"></div>')
        style = f' style="page: ch{num}"' if num else ""
        out.append(f'<section class="chapter" id="sec-{sid}"{style}>{part}</section>')
    css = CSS % {"foot": FOOT, "short": ".".join(version.split(".")[:2]),
                 "chapter_pages": chapter_page_css(chapters), "fontface": fontface.font_css("fonts/"),
                 "textfont": fontface.TEXT, "monofont": fontface.MONO}
    return (f"<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\">"
            f"<title>NeonSynth User Manual</title><style>{css}</style></head><body>{''.join(out)}</body></html>")


def to_html(md, version, sha):
    """Single-pass HTML (no Contents page numbers); print_manual does the full two-pass layout."""
    return layout(render_body(md, version, sha), version)


def print_pdf(html_text, pdf_path):
    from playwright.sync_api import sync_playwright
    page_html = MANUAL.parent / ".manual-print.html"      # next to the manual so images resolve
    page_html.write_text(html_text, encoding="utf-8")
    try:
        with sync_playwright() as p:
            browser = p.chromium.launch()
            page = browser.new_page()
            page.goto(page_html.as_uri())
            page.wait_for_load_state("networkidle")
            page.evaluate("document.fonts.ready.then(() => true)")
            page.evaluate("Promise.all(Array.from(document.images).map(i => i.decode().catch(() => null)))")
            page.pdf(path=str(pdf_path), prefer_css_page_size=True, print_background=True,
                     outline=True, tagged=True)
            browser.close()
    finally:
        page_html.unlink(missing_ok=True)


def page_texts(pdf_path):
    from pypdf import PdfReader
    return [pg.extract_text() or "" for pg in PdfReader(str(pdf_path)).pages]


def print_manual(md, version, sha, pdf_path):
    """Two passes. The first prints with invisible markers to find the page of every ## and ###
    heading; from those, the blank pages that put each chapter on a right-hand page and the
    Contents page numbers are worked out (a chapter's own length does not depend on the side it
    starts on: the mirrored margins keep the text width), and the second pass prints the manual."""
    body = render_body(md, version, sha)
    print_pdf(layout(body, version, markers=True), pdf_path)
    found = {}
    for i, text in enumerate(page_texts(pdf_path), start=1):
        # extraction may space out glyphs of the 1 pt marker; ids hold no spaces, so drop them all
        for anchor in re.findall(r"@@([a-z0-9-]+)@@", re.sub(r"\s+", "", text)):
            found.setdefault(anchor, i)
    sections = [sid for sid, _, _ in split_sections(body)[1:]]
    missing = [s for s in sections if s not in found]
    if missing:
        raise SystemExit(f"layout pass did not find the page of: {', '.join(missing)}")
    blanks, shift, section_shift = set(), 0, {}
    for sid in sections:
        if RECTO and (found[sid] + shift) % 2 == 0:
            blanks.add(sid)
            shift += 1
        section_shift[sid] = shift
    pages, current = {}, 0
    order = sorted(found.items(), key=lambda kv: kv[1])
    for anchor, page in order:
        if anchor in section_shift:
            current = section_shift[anchor]
        pages[anchor] = page + current
    print_pdf(layout(body, version, pages=pages, blanks=blanks), pdf_path)
    # Check the result: each chapter opener is on the page the Contents gives (and on a right-hand page).
    texts = page_texts(pdf_path)
    problems = []
    for n, sid in enumerate([s for s in sections if s not in FRONT_MATTER], start=1):
        page = pages[sid]
        text = re.sub(r"\s+", "", texts[page - 1]).lower() if page <= len(texts) else ""
        if not re.search(rf"chapter{n}(?!\d)", text):       # the kicker is letter-spaced
            problems.append(f"chapter {n} ({sid}) is not on page {page}")
        if RECTO and page % 2 == 0:
            problems.append(f"chapter {n} ({sid}) starts on a left-hand page ({page})")
    if problems:
        raise SystemExit("layout check failed: " + "; ".join(problems))
    return len(texts), len(blanks)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true", help="check only; write nothing")
    ap.add_argument("--out", type=pathlib.Path, default=HERE)   # docs/; the PDF is in .gitignore
    a = ap.parse_args()

    version = project_version()
    md = MANUAL.read_text(encoding="utf-8")
    problems = check(md, version)
    for p in problems:
        print(f"::error file=docs/NeonSynth-User-Manual.md::{p}" if os.environ.get("GITHUB_ACTIONS") else f"error: {p}")
    if problems:
        return 1
    print(f"manual matches v{version}")
    if a.check:
        return 0

    try:
        sha = subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=ROOT, capture_output=True,
                             text=True, check=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        sha = ""
    a.out.mkdir(parents=True, exist_ok=True)
    pdf = a.out / f"NeonSynth-User-Manual-{version}.pdf"
    count, blanks = print_manual(md, version, sha, pdf)
    print(f"wrote {pdf} ({pdf.stat().st_size // 1024} KiB, {count} pages, {blanks} blank)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
