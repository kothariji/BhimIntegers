---
name: BhimIntegers
description: Big integers for C++ in one header, documented inside a squared maths exercise book.
colors:
  ballpoint-blue: "#1f3fa6"
  ballpoint-blue-deep: "#172f7d"
  margin-red: "#d8343a"
  ink: "#1b2230"
  pencil-grey: "#4a5568"
  squared-paper: "#fbfdff"
  grid-line: "#c7def0"
  grid-edge: "#9cc3e0"
  page-white: "#ffffff"
  code-paper: "#f6f9fc"
  hairline: "#dbe6ef"
  blue-wash: "#eef3fa"
typography:
  display:
    fontFamily: "Schibsted Grotesk, ui-sans-serif, system-ui, sans-serif"
    fontSize: "clamp(42px, 5.2vw, 68px)"
    fontWeight: 800
    lineHeight: 1
    letterSpacing: "-0.035em"
  headline:
    fontFamily: "Schibsted Grotesk, ui-sans-serif, system-ui, sans-serif"
    fontSize: "32px"
    fontWeight: 700
    lineHeight: 1.12
    letterSpacing: "-0.025em"
  title:
    fontFamily: "Schibsted Grotesk, ui-sans-serif, system-ui, sans-serif"
    fontSize: "20px"
    fontWeight: 700
    lineHeight: 1.25
    letterSpacing: "-0.01em"
  lede:
    fontFamily: "Schibsted Grotesk, ui-sans-serif, system-ui, sans-serif"
    fontSize: "21px"
    fontWeight: 500
    lineHeight: 1.4
    letterSpacing: "-0.01em"
  body:
    fontFamily: "Source Serif 4, Georgia, serif"
    fontSize: "17px"
    fontWeight: 400
    lineHeight: 1.6
  ui:
    fontFamily: "Schibsted Grotesk, ui-sans-serif, system-ui, sans-serif"
    fontSize: "15px"
    fontWeight: 500
  label:
    fontFamily: "Schibsted Grotesk, ui-sans-serif, system-ui, sans-serif"
    fontSize: "13px"
    fontWeight: 700
  code:
    fontFamily: "JetBrains Mono, ui-monospace, SFMono-Regular, Menlo, monospace"
    fontSize: "14.5px"
    fontWeight: 400
    lineHeight: 1.65
  hand-sum:
    fontFamily: "Kalam, Comic Neue, cursive"
    fontSize: "30px"
    fontWeight: 400
    lineHeight: 1.55
  hand-entry:
    fontFamily: "Kalam, Comic Neue, cursive"
    fontSize: "22px"
    fontWeight: 400
    lineHeight: 1.15
rounded:
  focus: "2px"
  chip: "3px"
  control: "4px"
spacing:
  xs: "8px"
  sm: "12px"
  grid: "16px"
  md: "24px"
  lg: "32px"
  xl: "48px"
  2xl: "56px"
  3xl: "64px"
  rail: "248px"
components:
  button-primary:
    backgroundColor: "{colors.ink}"
    textColor: "{colors.page-white}"
    typography: "{typography.ui}"
    rounded: "{rounded.control}"
    padding: "0 18px"
    height: "46px"
  button-primary-hover:
    backgroundColor: "{colors.ballpoint-blue}"
    textColor: "{colors.page-white}"
  button-secondary:
    backgroundColor: "{colors.page-white}"
    textColor: "{colors.ink}"
    typography: "{typography.ui}"
    rounded: "{rounded.control}"
    padding: "0 18px"
    height: "46px"
  button-secondary-hover:
    backgroundColor: "{colors.page-white}"
    textColor: "{colors.ballpoint-blue}"
  nav-link:
    textColor: "{colors.ink}"
    typography: "{typography.ui}"
    rounded: "{rounded.control}"
    padding: "8px 10px"
  nav-link-hover:
    backgroundColor: "{colors.blue-wash}"
    textColor: "{colors.ballpoint-blue}"
  inline-code:
    backgroundColor: "{colors.blue-wash}"
    textColor: "{colors.ink}"
    rounded: "{rounded.chip}"
    padding: "0.08em 0.34em"
  code-block:
    backgroundColor: "{colors.code-paper}"
    textColor: "{colors.ink}"
    typography: "{typography.code}"
    rounded: "{rounded.control}"
    padding: "18px 20px"
  hand-input:
    textColor: "{colors.ballpoint-blue}"
    typography: "{typography.hand-entry}"
    rounded: "0px"
    padding: "4px 6px 2px"
  op-toggle-selected:
    backgroundColor: "{colors.ballpoint-blue}"
    textColor: "{colors.page-white}"
    size: "34px"
---

# Design System: BhimIntegers

## Overview

**Creative North Star: "The Squared-Paper Exercise Book"**

BhimInteger does the long arithmetic you once worked by hand in a squared maths notebook, nine digits per limb with carries, so its documentation lives inside that notebook. The squared paper, the double red margin rule and the ballpoint blue are the frame: the masthead, the contents rail and a strip behind every section heading. Inside the frame, the reading column is plain ink on white, set for fast scanning by someone mid-contest.

The system is light, flat and quiet. It has one lifted object (the notebook-cover name label), one live object (the worked limb sum in the masthead) and one motion (ink writing on). Handwriting exists, but only where a person would actually write with a pen: label entries, worked sums, red-pen corrections. Everything a reader operates (navigation, buttons, tables, code) is set in type.

The world refuses the generic sidebar docs template and the dark neon dev-docs look. It reads as a well-kept exercise book that happens to be a reference manual.

**Key Characteristics:**
- Squared paper (16px grid) in the frame only; the reading column is white.
- Double red margin rule beside the contents rail.
- Ballpoint blue for links, worked sums, answers and the current-section state.
- Three type families with fixed jobs (grotesk for structure, serif for reading, mono for code), plus Kalam handwriting reserved for pen marks.
- Flat surfaces with hairline rules; the name label is the only lifted element.

## Colors

A blue-and-red ink set on pale squared paper, with achromatic ink doing almost all of the reading work.

### Primary
- **Ballpoint Blue** (#1f3fa6): links, worked-sum digits, the handwritten label entries, v2 answers in the corrections table, the selected operation, focus rings, text selection, list markers, and keyword colour in code. It is the pen the notebook is written in.
- **Deep Ballpoint** (#172f7d): link hover only.

### Secondary
- **Margin Red** (#d8343a): the double margin rule, carries in the worked sum, red-pen strike-throughs of wrong answers, the "wrong answer" benchmark mark, invalid input and the current-section tick in the contents. Red only ever marks or corrects; it never fills a surface.

### Neutral
- **Ink** (#1b2230): all reading text, headings, the label border, primary button fill, rule under table heads and above the footer.
- **Pencil Grey** (#4a5568): secondary text, table head labels, captions, footer, quiet notes.
- **Squared Paper** (#fbfdff): ground of the squared-paper frame; also the browser theme colour.
- **Grid Line** (#c7def0): the 16px squares.
- **Grid Edge** (#9cc3e0): the border where a paper region ends (masthead bottom, h2 strip bottom, logo edge), and the scrollbar.
- **Page White** (#ffffff): the reading column and the name label.
- **Code Paper** (#f6f9fc): fenced code blocks.
- **Hairline** (#dbe6ef): table row rules, top bar border, code block border, light dividers.
- **Blue Wash** (#eef3fa): inline code and nav hover. Never used for callouts.

Code syntax uses three extra inks inside the Shiki theme only: comment grey (#667487, italic), string brown (#8a4b0f) and function teal (#0f4c5c). They do not appear outside code blocks.

### Named Rules
**The Frame-Only Grid Rule.** Squared paper appears in the frame: masthead, contents rail, and the strip behind each h2. Body text, tables and code never sit on the grid.

**The Pen Colours Rule.** Blue writes, red corrects. Red marks what was wrong or carried; it never colours a background, a button or a heading.

## Typography

**Display Font:** Schibsted Grotesk (with ui-sans-serif, system-ui)
**Body Font:** Source Serif 4 (with Georgia)
**Label/Mono Font:** JetBrains Mono (with ui-monospace, Menlo)
**Hand Font:** Kalam 400/700 (with Comic Neue, cursive)

**Character:** A tight, heavy grotesk gives the structure the confidence of a printed exercise-book cover; a sturdy text serif carries the explanations; the mono carries the code; Kalam is the one human hand on the page.

### Hierarchy
- **Display** (800, clamp(42px, 5.2vw, 68px), 1.0): the h1 on the name label. Once per page.
- **Headline** (700, 32px, 1.12; 27px under 860px): section h2, always on its squared-paper strip.
- **Title** (700, 20px, 1.25): h3 subsections.
- **Lede** (500, 21px, 1.4; 19px on mobile): the one-line pitch under the label, max 34ch.
- **Body** (Source Serif 4 400, 17px, 1.6): paragraphs and list items, max 68ch. Quiet notes drop to 16px in Pencil Grey.
- **UI** (500, 15px): top links, contents links, buttons (600).
- **Label** (700, 13px): table heads, the contents summary and the right-column title, in Pencil Grey, sentence case.
- **Code** (JetBrains Mono 400, 14.5px, 1.65): code blocks; inline code at 0.86em.
- **Hand** (Kalam 400): 30px worked sum, 22px label entries, 26px pen-note sum, 18 to 21px for corrections; carries in Kalam 700 at 20px.

### Named Rules
**The Pen-Mark Rule.** Kalam is used only where a person would write by hand: the name label's entries, the worked sum and its note, the pen-note sum, and correction words such as "throws" and "wrong answer". Numeric answers in tables stay in JetBrains Mono, coloured blue. Kalam never sets a heading, a button label, navigation or body prose.

**The Sentence-Case Rule.** Labels and table heads are sentence case at 13px bold. No uppercase tracked kickers above headings.

## Layout

Three columns on wide screens: a 248px contents rail on squared paper, a flexible reading column (56px side padding, text capped at 68ch), and a 280px right column holding "On this page" and the download block, both sticky under the 60px top bar. The page caps at 1440px.

The masthead is a two-column grid (label and lede on the left at up to 640px, the worked sum on the right at up to 560px), padded to clear the rail so the label starts right of the margin rule.

Each h2 bleeds to the edges of the reading column on a squared-paper strip; its background is offset by `--grid-off` (8px, from 248 mod 16) so its squares line up with the rail's grid. Spacing follows the 16px square loosely: 8, 12, 16, 24, 32, 48, 56, 64px, with 48px above each section.

Under 1240px the right column hides and the masthead stacks, with the worked sum left-aligned. Under 860px the rail collapses to 0, the margin rule moves to 18px from the left edge, contents become a two-column disclosure list, buttons go full width, reference tables stack each row (call, result, then "Throws:"), and the grid offset resets to 0.

## Elevation & Depth

Flat. Depth comes from paper versus white and from ruled lines (hairlines, Grid Edge borders, the 1.5px ink rules), not from shadows. The one exception is the name label, which sits on the cover like a stuck-on sticker.

### Shadow Vocabulary
- **Label lift** (`box-shadow: 0 1px 2px rgba(27,34,48,.06), 0 8px 24px -12px rgba(27,34,48,.18)`): the masthead name label only.

### Named Rules
**The One Sticker Rule.** The name label is the only lifted element. Cards, callouts, code blocks and buttons stay flat.

## Shapes

Square-cornered and ruled. Controls and code blocks take a slight 4px radius, inline code and the copy chip 3px, focus outlines 2px; the name label and the handwritten inputs have square corners. Borders do the shaping: 1.5px ink for the label and buttons, a 1.5px blue underline for handwritten inputs, a 2.5px blue rule under a sum, a 2px blue left rule for pen notes. The double red margin rule is two 1.5px red lines 5px apart. The logo is a squircle (28 of 160) cut from the same squared paper.

## Components

### Buttons
- **Shape:** gently squared (4px), 1.5px ink border, min height 46px, 18px side padding, Schibsted Grotesk 600 at 15px.
- **Primary:** ink fill, white text. Hover turns fill and border Ballpoint Blue.
- **Secondary:** white with an ink border. Hover shifts border and text to Ballpoint Blue. The copy-include button carries the include line in mono and a "Copy" state cell split off by a hairline; it reads "Copied" in blue.
- **Press:** translateY(1px). Transitions are 120 to 180ms ease-out on colour only.

### Navigation
- **Top bar:** sticky, 60px, near-opaque white with a hairline bottom border; wordmark in Schibsted 800 at 18px, links 500 at 15px with a Blue Wash hover pill. Under 860px only GitHub remains.
- **Contents rail:** on squared paper beside the margin rule. Links in ink at 15px; the current section turns blue and bold with a 22px red tick that runs into the margin rule.
- **On this page:** right column, 14px links over a hairline, then the download link and a wrapped curl block.

### Name Label (signature)
The h1 sits in a white box with a 1.5px ink border, the label lift shadow, then a Name / Subject / Class list: grey 13px terms, blue Kalam entries on ink underlines, like a filled-in exercise-book cover.

### Worked Sum (signature)
An editable limb calculation. Two handwritten inputs (blue Kalam on a blue underline, right-aligned), an operation toggle of three 34px cells inside a 1.5px blue border (selected cell filled blue), then a grid of nine-digit limbs in 30px Kalam with red carries above, a 2.5px blue rule, and the result. Results ink on with a 220ms left-to-right clip reveal; reduced motion gets none. Invalid input turns the underline and text red.

### Code Blocks
Code Paper ground, hairline border, 4px radius, 18px by 20px padding, notebook Shiki theme. A copy chip appears top right on hover or focus, and always on touch devices.

### Pen Note
For one rule a reader must not miss: a 2px blue left rule and 20px indent, a Kalam sum with the wrong value struck through in red, then plain prose. It replaces the tinted callout box.

### Tables
Answer-sheet tables: 13px bold grey heads over a 1.5px ink rule, hairline rows, tabular figures. In the corrections table, v1 values are struck in red mono and v2 answers are blue mono; the word "throws" is blue Kalam. Benchmark cells are right-aligned and never wrap; speed-up figures are blue Schibsted bold.

## Do's and Don'ts

### Do:
- **Do** keep squared paper (#fbfdff ground, #c7def0 lines, 16px squares) to the masthead, the contents rail and the h2 strips, aligned to the rail's grid.
- **Do** put the double red margin rule (#d8343a, two 1.5px lines 5px apart) beside the contents rail.
- **Do** use Ballpoint Blue (#1f3fa6) for links, answers, selected state and focus, and Margin Red only for carries, strike-throughs and errors.
- **Do** show a correction by striking the wrong value in red next to the right one in blue.
- **Do** keep reading text at 17px Source Serif 4 on white, capped at 68ch.
- **Do** honour reduced motion: the ink-in reveal and smooth scrolling switch off.

### Don't:
- **Don't** put the grid behind paragraphs, tables or code in the reading column.
- **Don't** use Kalam for headings, buttons, navigation, body prose or numeric table answers.
- **Don't** add tinted callout boxes; use the pen note.
- **Don't** add shadows beyond the name label's lift.
- **Don't** put uppercase tracked kickers or eyebrow labels above headings or blocks.
- **Don't** use dark neon dev-docs styling or a dark code theme.
- **Don't** fill surfaces or buttons with Margin Red.
