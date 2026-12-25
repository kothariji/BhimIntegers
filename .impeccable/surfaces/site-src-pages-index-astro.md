---
version: 1
slug: "site-src-pages-index-astro"
primary_target: "site/src/pages/index.astro"
related_targets: []
---

# Surface: docs site (one page)

Scope: the one-page documentation site for BhimIntegers v2, published to GitHub Pages from `site/`. Mode: Read.
Audience and job: competitive programmers who need the include line, the function they're after, its exact semantics, and enough evidence to trust it, fast.
Primary action: copy the include line / download `BhimInteger.h`.
Proof on hand: test counts, measured benchmarks, the v1-to-v2 bug table (all from README/CHANGELOG). No testimonials or adoption numbers.
Also in scope: the logo mark and the README banner, drawn from the same world.

## Direction contract

THESIS: BhimInteger does the long arithmetic you once worked by hand in a squared maths notebook, nine digits per limb with carries. So the docs are framed by that notebook. This refuses the generic sidebar docs template and the dark neon dev-docs look.

OWN-WORLD: squared paper (#fbfdff ground, #c7def0 4 mm grid) only in the frame (masthead, nav rail, section openers), with a double red margin rule (#d8343a) and ballpoint blue (#1f3fa6) for worked sums, links and the current-section marker. A notebook-cover name label (Name / Subject / Class) carries the title. Kalam handwriting appears only in worked sums and red-pen corrections. Headings and UI are Schibsted Grotesk, body text is Source Serif 4, code is JetBrains Mono. The reading column is achromatic ink on white.

STORY: the reader sees that this is one header and copies the include line and a quick start within seconds. They find their function in the label-grid reference (name, signature, result, throws), and trust it through v1's wrong answers struck in red pen next to the correct values, and through measured benchmarks. Then they download the header.

FIRST VIEWPORT: top bar (wordmark, sections, version, GitHub). A squared-paper masthead holds the name-label box (h1 BhimIntegers) on the left, a live worked limb addition on the right, and the one-line lede with the download and copy-include actions beneath. Below the masthead: the contents on the left on the grid, beside the red margin rule; the quick start in the white column; "on this page" on the right. Signature interaction: the worked sum is editable. Type two numbers and the page re-works them in base-10⁹ limbs with carries inked in. Motion grammar: the ink writes on in about 200 ms, nothing else animates, and reduced motion gets none.

FORM: notebook exercise book, position 3 of the grounded list; seed:d795f1664af0ff9e.

FINISH: unreviewed and undocumented is unfinished; this build ends with the finish review, the verdict, DESIGN.md, and every shipping raster carrying its provenance
