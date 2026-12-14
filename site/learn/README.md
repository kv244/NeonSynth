# Lessons (experimental)

The /learn/ section is an experiment: a hub and five short DSP lessons condensed
from *The DSP Behind NeonSynth*, aimed at specific search queries. English only;
the RO and ID pages do not link to it.

## Where it touches the rest of the site

| File | What | Marker |
|---|---|---|
| `site/learn/` | Hub, five lessons, `learn.css`, this file | whole folder |
| `site/assets/learn/` | Four preset clips used by the lessons | whole folder |
| `site/index.html` | "Lessons" nav link | `EXPERIMENTAL learn/ lessons` |
| `site/index.html` | Hear & See lesson strip (replaced the four DSP cards) | `EXPERIMENTAL learn/ lessons` |
| `site/index.html` | Space & Motion merged into the "New in v1.15" card | not marked (see below) |
| `site/styles.css` | Lesson strip and tag styles | `EXPERIMENTAL learn/ lessons` |
| `site/sitemap.xml` | Six /learn/ URLs | `EXPERIMENTAL learn/ lessons` |

`rg "EXPERIMENTAL learn/"` finds every marker.

## Rolling back

### Option A: git revert (simplest)

Revert the lesson commits, newest first, in one go:

```sh
git log --oneline -- site/learn site/index.html   # find the lesson commits
git revert --no-edit <newest> ... <oldest>
git push origin master
```

The lesson commits so far are, oldest first: `b37e093` (add lessons),
`fbbe62d` (experimental, English only), `68ff9a7` (WebP, nav link, manual
cross-links, #129) and the commit titled "site: Hear & See lesson strip
replaces the four DSP cards". Check for later edits to the same files before
reverting.

### Option B: by hand

1. Delete `site/learn/` and `site/assets/learn/`.
2. In `site/index.html`, `site/styles.css` and `site/sitemap.xml`, delete the
   blocks between `EXPERIMENTAL learn/ lessons: START` and `END`.
3. Restore the four original Hear & See cards (Aliasing Made Visible, Bessel FM
   Sidebands, Self-Playing Feedback, Space & Motion). The original block is
   saved in `docs/site-rollback/hear-and-see-before-lessons.html`. Paste it
   over the Hear & See section head, plus the "New in v1.15" card that now
   includes Space & Motion. In other words, replace everything from
   `<h2>Hear &amp; See</h2>` down to the "New in v1.17.2" heading.
4. Build locally and check the homepage before pushing.

Steps 3 and 4 are needed because removing the lesson strip alone would leave
Hear & See without the aliasing, FM and feedback demos.

The audio files `aliasing.mp3`, `bessel-fm.mp3`, `feedback.mp3` and
`space-fx.mp3` stay in `site/assets/` either way, because the homepage
used them first.
