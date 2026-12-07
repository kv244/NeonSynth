# Video Assets

This folder holds no video. The teaser is `docs/demo/neonsynth.mp4`, and the Pages workflow
(`.github/workflows/pages.yml`) copies it into the built site as `assets/video/neonsynth-teaser.mp4`.

The landing pages (`site/index.html`, `site/ro/index.html` and `site/id/index.html`) reference it at
`./assets/video/neonsynth-teaser.mp4` (`../assets/video/neonsynth-teaser.mp4` in the two translations).

To change the video, replace `docs/demo/neonsynth.mp4` on `master`; the push redeploys the site.
