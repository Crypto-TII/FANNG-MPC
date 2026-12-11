# #7 evidence (architecture page)

Raw output first. Figures checked one by one, because verify_geometry reads the three SVGs of one file as a single canvas: run on the whole page, it pairs labels in figure 1 with boxes in figures 2 and 3.

```
$ self_check.py index.html
OK /Users/abdelrahamanaly/ae/tii/repos/FANNG-MPC/architecture/index.html
$ verify_geometry.py fig1 (system, pipeline, relu)
Summary: 1 file(s) checked, 0 finding(s).
$ verify_geometry.py fig2 (system, pipeline, relu)
Summary: 1 file(s) checked, 0 finding(s).
$ verify_geometry.py fig3 (system, pipeline, relu)
Summary: 1 file(s) checked, 0 finding(s).
```

Browser pane, http://localhost:8766/architecture/index.html (served from the repo root, 127.0.0.1 only):

```
dead anchors: []   console errors: none
links: papers/2023-1918-4.pdf 200, SOFTWARE-ENGINEERING.md 200, graphify/graph.html 200, graphify/GRAPH_REPORT.md 200, FACTS.md 200, plans/PLANS.md 200
390x844 viewport: scrollWidth 390 = innerWidth 390 (no sideways scroll; figures scroll inside their own box)
h1 font: Geist 300, loaded (document.fonts.check = true); light mode
```

Notes:

- Palette sampled from petalguard.tii.ae on 2026-12-11 and applied to this page only.
  - Ink is navy #233847; text navy at 75%; accent violet #6400ff; surface lavender #f9f5ff; links #0b5ed7, darkened for contrast.
  - Fonts: Geist and Geist Mono, exact, from Google Fonts.
- Figure 3 of the plan (preprocessed material) became a table: a table says the same thing, and the skill prefers it.
- export_png.py could not run, because Playwright is not installed, so the figures were looked at in the browser pane instead.
