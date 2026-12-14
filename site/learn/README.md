# Lessons (experimental)

The /learn/ section is an experiment: a hub and five short DSP lessons condensed
from *The DSP Behind NeonSynth*, aimed at specific search queries. English only.

## Removing it

Everything is self-contained. To take it down:

1. Delete `site/learn/` and `site/assets/learn/`.
2. In `site/index.html`, `site/styles.css` and `site/sitemap.xml`, delete the
   blocks between `EXPERIMENTAL learn/ lessons: START` and `END`.

`rg "EXPERIMENTAL learn/"` finds every marker. Nothing else links to the lessons.
