# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
"""One typeface for the user manual and the DSP book (v1.18.1).

Both PDFs print their text in STIX Two Text (the same family as the STIX Two Math that draws the
book's equations), embedded from docs/fonts/ so the result does not depend on what the build
machine has installed. Code stays in a monospace font. STIX Two (Text and Math) is licensed under
the SIL Open Font License 1.1 (docs/fonts/OFL-*.txt).
"""
import pathlib

FONT_DIR = pathlib.Path(__file__).resolve().parent / "fonts"

# Same unicode-ranges as the @fontsource/stix-two-text subsets the woff2 files come from; what
# they lack (arrows, maths symbols, box drawing) falls through to STIX Two Math, then the system.
RANGES = {
    "latin": "U+0000-00FF,U+0131,U+0152-0153,U+02BB-02BC,U+02C6,U+02DA,U+02DC,U+0304,U+0308,U+0329,"
             "U+2000-206F,U+20AC,U+2122,U+2191,U+2193,U+2212,U+2215,U+FEFF,U+FFFD",
    "latin-ext": "U+0100-02BA,U+02BD-02C5,U+02C7-02CC,U+02CE-02D7,U+02DD-02FF,U+0304,U+0308,U+0329,"
                 "U+1D00-1DBF,U+1E00-1E9F,U+1EF2-1EFF,U+2020,U+20A0-20AB,U+20AD-20C0,U+2113,"
                 "U+2C60-2C7F,U+A720-A7FF",
    "greek": "U+0370-0377,U+037A-037F,U+0384-038A,U+038C,U+038E-03A1,U+03A3-03FF",
}

TEXT = "'STIX Two Text', 'STIX Two Math', 'Liberation Serif', 'DejaVu Serif', serif"
MONO = "'Liberation Mono', Consolas, 'DejaVu Sans Mono', monospace"


def font_css(prefix):
    """@font-face rules; `prefix` is the URL of docs/fonts/ as seen from the printed HTML file."""
    rules = [f"@font-face {{ font-family: 'STIX Two Math'; "
             f"src: url('{prefix}STIXTwoMath-Regular.woff2') format('woff2'); }}"]
    for subset, rng in RANGES.items():
        for weight in (400, 700):
            for style in ("normal", "italic"):
                name = f"stix-two-text-{subset}-{weight}-{style}.woff2"
                if not (FONT_DIR / name).is_file():
                    raise SystemExit(f"missing font file docs/fonts/{name}")
                rules.append(f"@font-face {{ font-family: 'STIX Two Text'; font-style: {style}; "
                             f"font-weight: {weight}; unicode-range: {rng}; "
                             f"src: url('{prefix}{name}') format('woff2'); }}")
    return "\n".join(rules)
