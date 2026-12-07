# Site Assets

- `images/` is populated automatically during the GitHub Pages build from `docs/images/*.png`.
- Video: the teaser is `docs/demo/neonsynth.mp4`. The Pages workflow (`.github/workflows/pages.yml`) copies it to `assets/video/neonsynth-teaser.mp4` when it builds the site, so there is nothing to place in `site/assets/video/`. To change the video, replace `docs/demo/neonsynth.mp4` on `master`.
- Audio: Place your 4 normalized demo clips in `site/assets/audio/` with these exact filenames:
  - `aliasing.mp3`
  - `bessel-fm.mp3`
  - `feedback.mp3`
  - `space-fx.mp3`
