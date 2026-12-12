## Summary
<!-- Briefly describe what this pull request changes and why. -->

## Thread & Real-Time Impact
<!-- Which thread(s) does new or modified code run on (audio, message, background)? Confirm no allocation, locks, exceptions, or I/O on the audio thread. -->

## Checklist
- [ ] Built with `-DNEONSYNTH_WARNINGS_AS_ERRORS=ON` (no warnings)
- [ ] Unit tests pass (`ctest`, including `RealtimeSafetyTests`, `ParameterLayoutTests`, `EditorTests`)
- [ ] `python tests/integrity.py` passes
- [ ] If audio/DSP changed: `tests/compare_versions.py` confirms bit-identical rendering for old sessions, and `RenderBenchmark` results are noted below
- [ ] If parameters changed: appended at the end with a neutral default and `tests/parameter-layout.txt` updated
- [ ] If user-facing behavior changed: `docs/NeonSynth-User-Manual.md` updated and `python docs/build_manual.py --check` passes
- [ ] Disclosed any AI assistance used and reviewed every line submitted (see `CONTRIBUTING.md`)
