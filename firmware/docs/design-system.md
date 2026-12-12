# Gnarlyr design system

This is the adopted design for Gnarlyr's screens. New and changed screens follow it. The two reference sheets and three screen sheets in `design/` capture the original design targets. The status notes record changes made after they were drawn.

## Status

- Adopted on 2026-11-21.
- Beta.2 shipped after these sheets were drawn. The search letter strip, live preview, and results (L09/L09b), EQ caption rewrite (L13), Recap empty-state art (L14), and a missing-fonts band under lists (L06) were design targets. The firmware shows the missing-fonts notice in About.
- Also deferred: the file and history-device drawings beside the Delete file? and Clear history? confirms (L07b, L10). The confirm screen is built into the views and listening modules, and views has too little room left on the `device` image for both drawings. Mixtapes in portrait (P04) shows today's cassette art on the grid instead of a new wire cassette, without the help line under it.
- The sheets are HTML mockups rendered at the panel's real size (480 × 222 landscape, 222 × 480 portrait) in English, German, and Japanese. Some screens share artwork and controls with the firmware. Where today's firmware behaves differently, [architecture.md](architecture.md) and [user-guide.md](user-guide.md) describe what it does now, and this document describes the target.
- Done for beta.1: the plug-in countdown pause (the first Vol press stops the count and the header says "Auto-charge paused"), the Buttons naming in Settings (Settings → Buttons, with "Menu hold everywhere" and "Screen action"), and the strings the mockups introduce.
- Pending firmware work the design depends on:
  - **Native-name glyphs in language packs.** Until a pack can draw a language's own name, Language shows a drawable name in the UI language, such as "Korean (ko)".
  - **Two-line rows, option A first.** A list decides once, on entry and from a width test, whether its rows are two-line, so all its rows stay the same height. True per-row heights (option B) are not the first step.
  - **Three-line rows.** Wrapped rows stop at two lines, so a portrait label that needs three (P04 in German) is cut with an ellipsis. A row whose value drops under its label keeps the label on one line.
  - **Menu in pickers and Hold Back on confirmations.** The [button table](#button-behaviour-by-context) records the proposed behavior for these controls.
- Beta.6 ([issue #51](https://github.com/0xdoublesharp/gnarlyr/issues/51)): the scrollbar gained a full-height track behind the thumb, so a list that continues shows it at every text size and in both orientations. The sheets show the earlier thumb-only bar. See [Scrollbar](#rows-and-focus).
- RC.2 ([issue #112](https://github.com/0xdoublesharp/gnarlyr/issues/112)): Home shows menu overflow with the scrollbar, leaving the artwork panel for the cover and its caption.
- Material 3 shell (12 Dec 2026): the firmware now draws through `ui/md3.h`. Depth comes from surface tones instead of rules and outlines, focus is an inset filled pill, the header is one flat band, footer key chips are filled capsules, the toast is one capsule, and rounded shapes are antialiased by `ui/md3.c`. The sheets and the screen table below still show the earlier bar-and-rule shell; the rules in [Type and metrics](#type-and-metrics), [Header](#header), [Rows and focus](#rows-and-focus) and [Footer hints](#footer-hints) describe what the firmware draws now.
- Motion and the last frames (12 Dec 2026): fades run on the standard M3 curve and a screen slides in over 300 ms, the Now Playing and Up Next artwork sits on a rounded plate, the lyrics and plug-in countdown bars are capsules on a tonal track, the notice band and the Up Next empty state are surface_low blocks, and the equalizer chart uses tonal grid lines with a capsule band marker. Recap and Listening totals draw their figures on surface_container cards instead of header-coloured rectangles. The clock setter's value is a rounded chip and Calendar marks today with a filled circle. Captured from the simulator at three text sizes and both orientations: the Home card and the Music list.
- Picker marks (12 Dec 2026): a list that names the current choice marks it with `ICON_CHECK` in the accent colour at the row's trailing edge, inside the row padding. `ListModel.mark` supplies the icon, so a picker only names its current row; the Theme picker and the Text size choice screen both read the same way. Cover Flow draws on one flat background tone with the centred cover rounded to `MD3_SHAPE_SMALL`. The query editor's letter wheel is three capsules — the neighbouring letters on `surface_container`, the current one on the selection fill — and a neighbour is left out at the ends of the alphabet instead of drawn empty.
- Home (12 Dec 2026): the panel is a now-playing card (288 × 168 landscape, 198 × 236 portrait) on a surface_low container with a rounded cover, the title in two lines at 22 px semibold, the artist in the accent colour, the album in text2, a Material slider with the elapsed and total times, and a surface_high square with the note icon plus "Nothing playing" when no track is loaded. The function panel is a column of 144 × 48 capsules, one per entry, centred in the column; Music, Mixtapes and Settings are the factory set and Settings → Home shows or hides the rest.
- Motion table (12 Dec 2026): every animation runs on an M3 curve from `ui/md3.c`, so what moves, how far and on which curve is now a fixed contract rather than a per-screen choice.
- Boot gate and the new brand mark (13 Dec 2026): the sunset disc is replaced by the gate — an arch in a teal-to-violet gradient on a bar, with a sun rising inside it — and the boot splash now builds that gate on the horizon instead of raising a disc from it. The splash draws, in order: the backdrop, the horizon line, the perspective grid fanning up from it, the gate's bar stretching out and its arch opening upward, the sun rising behind the bar, then the title. Closing repeats the ramps backwards and ends on black. The emblem is the same code in the status bar, the charge header, About, the USB screen and the plug-in prompt; `brand_mark_draw_motion` takes the two motion fractions the splash animates and `brand_mark_draw` passes both at full, so every other call site is unchanged. Captured from the host renderer at the panel's real size in both orientations and on the graphite and classic palettes.

  | What moves | Duration | Curve | Travel |
  |---|---|---|---|
  | Screen transition | 300 ms | emphasized | the old screen leaves and the new one arrives; the header title flips at the midpoint |
  | Focus pill, same row | 150 ms | emphasized | the fill fades up from the background and the pill grows 6 px to its inset |
  | Focus pill, one row | 150 ms | emphasized | the whole pill slides one row height |
  | List scroll, window moves one row | 250 ms | standard | the list translates one row height; rows outside the area are clipped |
  | Toast entrance | 200 ms | emphasized | 12 px rise, then hold |
  | Splash and goodbye fade | 300 ms in, 600 ms out | standard | the alpha ramp |
  | Boot gate | `WIRE_BOOT_OPEN_MS` / `WIRE_BOOT_CLOSE_MS` | standard, emphasized | the horizon draws in over 80 units, the grid fans up from it from 24 to 208, the gate's bar stretches out and its arch opens from the bar from 48 to 168, the sun rises from behind the bar from 96 to 208, then the title fades in from 96 to 208; closing runs the same ramps backwards to black, and the title sinks one line as it goes. All of it is one function of the frame's progress, so motion off shows the last frame still. |
  | Wireframe start and stop | `WIRE_BOOT_OPEN_MS` / `WIRE_BOOT_CLOSE_MS` | standard | the figure fades on its own timeline |

  A jump of more than one row (fast scroll, a `list_view_select`) lands without animating, so the list never slides across the screen. The marquee and the wire motion keep their own cadence (`MARQUEE_STEP_MS`, `WIRE_MOTION_FRAME_MS`) because they are continuous rather than transitions.
- Code cost (12 Dec 2026): compiled for the host with the project's warning set and `-Os`, `ui/md3.c` is 3,020 bytes of text with no data beyond a 256-byte curve table, `ui/list_view.c` 9,712, `ui/footer_hints.c` 2,808, `ui/menu_screen.c` 2,532, `ui/toast.c` 1,108, `ui/header.c` 752, `ui/slide.c` 400 and `ui/fade.c` 324. The module started at 3,596 bytes; the five role helpers no screen called (`md3_state`, `md3_selection`, `md3_fill_layer`, `md3_approach`, `md3_on_primary`) were removed, which is 576 bytes that only ever existed in the archive. Only the antialiased rounded fill, the corner clear, the capsule progress bar and the easing curves reach the image; the colour role accessors are inlined and the unused helpers drop under the core 0 link-time optimisation.
- Measured on the release window (13 Dec 2026, xPack GNU Arm Embedded GCC 15.2.1, `-O2 -Os`, host toolchain — not the build machine's compiler): resident code **156,480 of 157,292 bytes, 812 free**, below the 4,096 floor; the `device` preset does not link at all on that toolchain (region `CODE_RAM` overflowed by 3,616 bytes). Both numbers come from a compiler the project does not release with, so they bound the risk rather than state it: the release image still builds and passes its CRC, but this shell currently spends the headroom the code window is supposed to keep. Trimming the antialiased fill and the list-view scroll path is the open work.
- What the player still has to confirm: the simulator renders these rules but not the panel's own timing. On the device, check the six type-size and orientation combinations of Home and one long list, the four list motions (slide 300 ms, focus pill 150 ms, scroll 250 ms, toast 200 ms) at the panel's real refresh, the battery ring over artwork, the USB mode and plug-in screens with a host attached, and the charge screen, which has no simulator route. The lock held by the animations is that `scrolled_at_ms` (when the visible window moved) is separate from `scroll_started_ms` (how long the scroll key has been held); they answer different questions and must not be merged.
- Playing and list details (12 Dec 2026): Now Playing and Lyrics draw the progress row as a Material slider — a surface_high capsule track with an accent capsule inside it and a round knob on Now Playing — and only the portrait transport keeps a rule above it, as a surface_high line. Up Next's empty band is a surface_low container instead of a pair of 1 px rules, Cover Flow fills a missing cover with the surface_high tone, and the charge screen draws its header as one flat band. The empty portrait Home card centres its cover and caption in the container.
    - Shell coverage (12 Dec 2026): every screen below the Home card draws the same shell — flat tonal header, inset focus pill, tonal section capsules, capsule footer chips and slider tracks, with no outline anywhere except the two pictograms named in [Rows and focus](#rows-and-focus). Thirty-two screens were captured from the simulator in one sweep: the boot wireframe, Home idle and playing, Music, Cover Flow in both orientations, Now Playing, Lyrics, Up Next, the search editor and its results, Settings with six sub-pages, the Theme and Text size pickers, Quick Settings, Genres, About, the song actions menu, Smart Lists, Album artists, My tags, Recap, Mixtapes, Clock, Calendar, Date & time, USB mode and the plug-in prompt. The charge screen has no simulator route, so it is the one screen not yet seen in this shell.

![Interaction system sheet](design/S00-system.png)

This sheet predates the implemented auto-charge pause.

![Layout system sheet](design/S01-layout.png)

## Type and metrics

The typeface is Inter, at 16 px regular and at 18, 22 and 26 px regular or semibold. CJK comes from extra.font at the same sizes. Nothing is smaller than 16 px, and 16 px is never semibold. When text doesn't fit, change the layout, never the size.

| Element | Small | Medium | Large |
|---|---|---|---|
| Header title, semibold | 22 | 22 | 22 |
| Header height | 30 | 30 | 30 |
| Row label, title, artist | 18 | 22 | 26 |
| Focused label, semibold | 18 | 22 | 26 |
| Single-line row height | 24 | 32 | 38 |
| Inline values | 18 | 22 | 26 |
| Values under labels, captions, notices, times | 16 | 16 | 16 |
| Hints and key chips | 16 | 16 | 16 |
| Row icons | 18 | 18 | 22 |
| Status icons | 14 | 14 | 14 |
| Row chevron (w × h) | 8 × 13 | 8 × 13 | 10 × 16 |
| Battery, visible (w × h) | 29 × 16 | 29 × 16 | 29 × 16 |

All sizes are in px.

- **Padding:** 12 px.
- **Surface levels:** `MD3_LEVEL_SURFACE` (the background), `SURFACE_LOW` (header and card), `SURFACE_CONTAINER` (row and chip at rest), `SURFACE_HIGH` (track, hairline) and `SURFACE_HIGHEST` (key chip, toast), each a fixed step from the background toward the text tone. Screens separate regions with these tones and draw no border.
- **Shapes:** 8 px for small controls, 12 px for rows and tracks, 16 px for cards and toasts, a capsule for chips, buttons and focus pills. Corners are antialiased by the drawing layer, which also clears the pixels outside the shape when artwork sits inside one.
- **Motion:** 100–500 ms on the Material 3 durations, with the standard, decelerate, accelerate and emphasized curves in `ui/md3.h`. Anything that animates asks for frames; nothing blocks input.
- **Scrollbar:** a 4 px track and thumb inside the list viewport, inset 2 px from its edges.
- **Key chip:** a 20 px box.
- **Footer line:** 24 px. A stacked portrait footer is 48 px.
- **Compact status bar:** 22 px. Its title is 18 px semibold, because the 22 px face's descenders don't fit in its 21 px band. The charge screen keeps the 22 px header.
- **Battery:** today's 26 × 16 body plus a 3 × 8 nub, 29 × 16 visible. It ends at the 12 px padding and is the same size in every header, at every text size and in portrait.
- **Secondary text at Large:** stays 16 px.

## Header

- The header is one flat tonal band (`surface_low`) with no rule under it; the content starts at the next surface and the difference carries the edge.
- Every screen has a title, Home and Now Playing included. The Sunset Disc comes first, then the title, both on the left.
- The right side holds, in this order:
  - the countdown, on timed screens;
  - playing bars, on screens other than playback while music plays;
  - USB;
  - charging;
  - battery.
- Status icons are 14 px.
- Status text (volume, queue position, clock, percentage) sits on the title's baseline in the secondary header tone. Adjacent text items stand a full padding apart, and the first item after the title stands two paddings from it.
- The Compact battery's percentage sits on the same baseline as the other status text, with a clear row between it and both its outline and its fill; the charging bolt ends above the fill.
- The header never shows ▶. Now Playing shows the play state beside the elapsed time.
- The battery never leaves the header.
- The countdown text uses the header-text colour.
- The plug-in prompt never shows the charging bolt, in any language or orientation, because its countdown or "Auto-charge paused" already says the player is charging. Every other screen shows the bolt while charging.
- When the title doesn't fit beside the countdown and status icons in portrait, it moves into the body (see [Portrait](#portrait)).
- The USB storage screen also shows a battery percentage beside the battery. The firmware's other optional status items, such as clock, volume and queue position, are not shown on the sheets.

## Rows and focus

The shell follows Material 3. Levels come from `ui/md3.h`: surface, surface_low, surface_container, surface_high and surface_highest are derived from the theme's background and text tones, so a screen separates regions with tone alone and draws no border. Radius is expressed as a shape (`MD3_SHAPE_SMALL` 8, `MEDIUM` 12, `LARGE` 16, `FULL` for a capsule).

**Focus.** A focused row has three marks:

- a filled pill inset 6 px from the row's edges (`LIST_SELECTION_INSET`), in the selection container tone;
- a semibold label at the same size;
- the label, value and icon sit above the pill, so nothing is outlined.

Values, notes and chevrons stay regular. Fit is measured with the semibold face.

**Row types.**

| Type | Rule |
|---|---|
| Plain | Label only. |
| Value + chevron | The value is at row size in text2, followed by the chevron. |
| Toggle | Value only ("Off"), with no chevron. |
| Picker | The current choice has an accent ✓. |
| Needs something | The label is text3 at rest and text2 when focused, so it stays readable on the fill. It is focusable for help only. Its note ("needs fonts") is 16 px in the alt colour. |
| Value under label | When the label and value don't fit side by side, the value drops under the label at 16 px in text2 and the row grows. Values never wrap or scroll. |
| Destructive | Danger colour, and a pill mixed from the surface tone toward danger when focused. The label ends in "…" when another confirm follows ("Delete file…"). |
| Changed mapping | Marked with an accent word, "Custom" (Buttons). |
| Section label | 16 px regular in the accent colour ("Now Playing", "Every screen"), drawn on a surface_container capsule. |

**Chevron.** There is one glyph everywhere: the filled shape `M0 0h3.2L8 6.5 3.2 13H0l4.8-6.5Z`, with no stroked variant. It is 8 × 13 px at Small, Medium and in portrait, and 10 × 16 px at Large. It is text2 and never smaller than the Medium size. Overflow cues and the edges of the search letter strip use the same glyph, turned.

**Row icons.**

- Strokes are 2 px. Icons are text2, and text when the row is focused.
- Icons are two-tone where today's icon is.
- Silhouettes stay distinct at their size: the Mixtapes cassette and the Recap graph must not look alike.
- No icon is thinner than today's.

**Scrollbar.** Every list drawn by the shared list code (`list_view`) whose rows don't all fit shows one; a list that fits shows none. The equalizer preset browser and the parametric editor draw their rows with `list_view_draw` in the list area of `equalizer_plot_layout`, fitting the visible rows to that area on every draw, so they show the same bar and keep the highlighted row in view.

- The track runs the full height of the list viewport and ends above any notice band, so the bar is visible wherever the thumb is. The thumb's length is the share of rows on screen, and its place on the track is the place of the first row shown: track below the thumb means rows below, track above it means rows above.
- It never costs a row; the rows give up only the bar's own 6 px.
- The track is a surface_high fill of the thumb's height, and the thumb is the thumb colour, so it follows every theme without a new colour.
- Contrast, computed with the WCAG formula from the colours `md3_theme` derives for the five official themes: track 1.23–1.32:1 against the background, thumb 2.68–5.07:1 against the track and 3.32–6.67:1 against the background. Classic, the light scheme, is the lowest.
- Prompts keep their place cue as well ("2 of 5" with a chevron; see [More](#dialogs-and-feedback)).
- Considered and not adopted: a peek of the next row, which would cost a row because the landscape list height divides evenly into Small and Medium rows; an edge fade, which adds per-pixel blending to every frame of a slide; and arrows at the track's ends, which cost more resident code than the device build could spare.

**Fallbacks.**

- A known language whose own name can't be drawn shows a drawable name in the UI language ("Korean (ko)", "Koreanisch (ko)", "韓国語 (ko)").
- Library text the fonts can't draw (artist, album or track names) shows glyph boxes (□□) in text2, plus the shared notice until the fonts are added.

## Footer hints

A hint is a key chip followed by a capitalised verb, with no separator between them ("Hold Back Disconnect"). Every chip has a verb. As drawn, the verb never repeats the chip's word (de "Zurück Vorheriger Bildschirm", ja "戻る 前の画面へ").

- The chip is a filled surface_highest capsule; the verb is header-text blended a quarter into the band.
- A dot between two hints is drawn as a 2 px square on the verb ink, not a glyph, because the small face has no middle dot.
- The order is move · act · back · hold.
- Leave Vol out when it only moves focus.
- Text entry is the one exception: it shows Vol with its range instead of a verb ("Vol A–Z, then All characters").
- Lines wrap only between whole hints, at 24 px per line.
- In portrait, each chip is stacked over its verb, centred.
- The footer band is the header colour, with no rule above it.

Use the label from this table for each chip and nothing else. The verb after the chip is translated.

| Key | English | German | Japanese |
|---|---|---|---|
| Vol+ / Vol− | Vol | Vol | 音量 |
| Play | Play | Play | 再生 |
| Menu | Menu | Menü | メニュー |
| Back | Back | Zurück | 戻る |
| Play, held | Hold Play | Play halten | 再生長押し |
| Menu, held | Hold Menu | Menü halten | メニュー長押し |
| Back, held | Hold Back | Zurück halten | 戻る長押し |
| Footer example | Back Cancel | Zurück Abbrechen | 戻る キャンセル |

The Buttons list uses the same key names in its row labels.

Footers appear only on:

- prompts;
- confirms;
- text entry;
- USB;
- Quick Settings;
- Up Next;
- Now Playing's hold cue ("Hold Menu Show lyrics", shown only while Menu hold is assigned to Lyrics, which is the default).

Footers never appear on plain lists or pickers.

## Dialogs and feedback

**Confirm.**

- The title is the question ("Delete file?", "Clear history?").
- The consequences come first, in 16 px text2. Section labels ("Deletes", "Clears", "Keeps") are 16 px regular in the accent colour.
- The choices are standard full-width rows under the consequences. The safe choice comes first and is focused.
- Destructive rows are in the danger colour and end in "…" when another confirm follows.
- A fresh Play on the destructive row commits.
- Back cancels, and the footer says "Back Cancel".
- After a cancel, focus returns to the nearest safe row (Delete file… → Hide track).
- The consequences always sit above the actions.

| Pattern | Rule and example |
|---|---|
| Toast | A short confirmation: "Added to favorites". |
| Notice | An alt-colour dot and a sentence that names the next step: "2 names need fonts. Connect to a computer to add them." Count the affected names, not glyphs. Up to two lines. |
| Error | What happened and what the player did: "Couldn't read track. Skipped to the next one." |
| Wait | Says what is happening, with progress: "Reading music… 1,204 songs". A count that is out of date says "Searching…", and its previews grey out. |
| Empty | A wireframe, a sentence and the next step as a full-width action row ("No mixtapes yet." → New mixtape). The exception is a queue that still holds the current track: it keeps that track as its first row, above the empty state. |
| More | A prompt that can't show every choice shows its place and a chevron toward the hidden rows ("1 of 4"). In portrait it goes under the list; in landscape, under the art. The focused choice's explanation and the hold hint stay visible. |

## Illustrations

**Drawing rules.**

- Outlines are accent at 1.25 px.
- Inner detail is text2 at 1 px, and far edges are dimmer.
- Grids keep an accent horizon, with depth lines in the grid role.

Artwork that carries a picture — the album cover on Now Playing, the empty queue and the cassette — sits on a rounded plate in the surface_high tone rather than inside a frame, so the picture reads as a lit object and not as a bordered box.

**Today's drawings, ported from the firmware geometry and kept:**

- From the plug-in prompt (`plug_art.c`): the laptop, the polygon "?" head, USB power, charging, and the USB-audio speaker with its sound arcs.
- The start/stop wireframe.
- The USB terrain (`usb_screen_terrain.c`): floor in text3, read half in the accent colour, write half in the success colour.
- The gate and the grid.

**The gate.** The brand mark is a gateway standing on a horizon: a semicircular arch in a teal-to-violet gradient, thinning toward its feet, on a bar a little wider than the arch, with an amber-to-rose sun inside the arch and, at 40 px and above, a small sun-coloured glint at the crown. The bar's top row is the sun's own top tone, so the light reads as coming from inside the gate. It is geometry, not an asset: `ui/brand_mark.c` paints it from subpixel spans at any size from 12 px up, crisp below 24 px and antialiased above. On a light backdrop the mark asks for a plate (`brand_mark_needs_tile`), a rounded square in the tile gradient with the gate inside it; the boot splash never asks, so the emblem sits on the theme's own backdrop. The sun and arch are drawn to a 128-unit box, the plate to 124, so the same mark reads alone, beside a title (`brand_mark_lead_area`) or as `ICON_LOGO`.

**New drawings, only where today has none:**

- the history device (Clear history);
- the queue (Up Next, also its empty state);
- the cassette on the grid (Mixtapes in portrait);
- the file (Delete file?).

**Placement.**

| Use | Size and place |
|---|---|
| Landscape column | 112–124 px wide, on the left, art centred, with a divider on its right |
| Hero (status screens) | The USB terrain; as drawn, 182 × 124 px on the layout sheet and 174 × 121 px in the USB storage art cell |
| Portrait band | Its own band under the title, 120–132 px wide; 100 px when four wrapped choices need the room |
| Empty state | Column size; the "?" head unless the screen has its own drawing |

- Every empty state and prompt has a drawing.
- A prompt shows the picture for the focused choice.
- Step the art down one size before any text is cut.

## Text fit

Apply these steps in order, to each element:

1. **Fit.** The focused width is measured in semibold.
2. **Wrap.** Wrap whole words at spaces and after hyphens, and the row grows. Japanese and other CJK text breaks between characters with kinsoku rules, preferring a break after 、.
3. **Scroll.** A focused row that is still too long scrolls from its first letter, with fades at the cut edges.
4. **Ellipsis.** An idle row is cut with an ellipsis at a word or character boundary.

Decision labels (prompt choices, dialog rows) and safety text never reach step 3 or 4. They wrap, at Large too: there is no fade inside a word such as "betreiben". Values never wrap or scroll; they drop under their label at 16 px.

## Portrait

- **Title.** On prompts, confirms and choosers (the plug-in prompt, USB mode, When plugged in, card format) and Now Playing, a title that doesn't fit beside the countdown and status icons moves into the body, wrapped onto up to two lines. Prompts centre it, and ordinary screens set it left. The header keeps the disc, the countdown and the battery. On other screens a title too wide for the portrait header (about 131 px beside the disc and battery, less with the Bluetooth or lock icon) starts with an ellipsis and scrolls after the 1.2 s pause; a cut title that never scrolls is a bug.
- **Art.** It gets its own band under the title, 120–132 px wide, or 100 px when four wrapped choices need the room.
- **Rows.** They wrap to two lines instead of switching to short names, and a wrapped action may take up to three lines. Values that don't fit drop under the label at 16 px.
- **Hidden choices.** The place and a chevron ("1 of 4") go under the list. The focused choice's explanation sits between that cue and the hold footer.
- **Footers.** Each chip is stacked over its verb, centred.

## Large text

- **Sizes.** Rows are 38 px, labels and values 26 px, row icons 22 px and chevrons 10 × 16 px. Secondary text stays 16 px, and the header is unchanged.
- **Decision labels.** They wrap as whole words and never fade.
- **Hidden prompt choices.** When not every choice fits, the column under the art shows the place ("3 of 4") with a chevron toward each hidden side. The explanation and the hold hint stay visible.
- **Continuation cue.** A list that continues below shows a cue ("1–5 of 7", then the next row's name) on a solid surface, with the chevron turned down.
- **Focus pill.** It is inset from the content area's edges, so the pill never touches the panel divider.
- **Now Playing.**
  - The album is 22 px regular in text2.
  - The format line is 16 px ("FLAC · 24-bit · 44.1 kHz · 845 kbps").
  - The hold cue appears only while Menu hold is assigned to Lyrics.

## Words and formats

| Use | Never |
|---|---|
| Recap (de Hörstatistik, ja 再生統計) | — |
| Buttons | Controls |
| Mixtape | tape |
| storage, for internal storage | drive |
| Preamp | Input gain |
| Sentence case: "Add to favorites" | — |
| 0 dB | -0.0 |
| 44.1 kHz, 15 min | — |
| ja コンピューター | パソコン |

- "Music drives" in the plug-in explanation stays: it names the drives the computer sees.
- A count keeps one number and one noun from search to its results ("12 results").
- The artist line is in the accent colour on every Now Playing style.
- Now Playing shows an album line and reserves two lines for the artist.
- Back goes back. In a dialog it is Cancel. On the plug-in prompt it is Charge & play, the one named exception.

## Button behaviour by context

| Context | Vol+ / Vol− | Play tap / hold | Menu tap / hold | Back tap / hold |
|---|---|---|---|---|
| Lists | Move focus (hold: faster, letter jumps) | Open or select / the row's secondary action where one exists | Now Playing while a track is loaded / shortcut¹ | Go back / Home |
| Pickers | Move focus | Choose ✓ / — | Now Playing while a track is loaded³ / shortcut¹ | Go back unchanged / Home |
| Now Playing² | Volume step / keep changing volume | Play or pause / nothing | Quick Settings / Lyrics | Go back / Home |
| Plug-in prompt | Move focus; the first press pauses auto-charge³ | Choose / choose and always do this | — / — | Charge & play, the named exception: Back chooses Charge & play instead of going back / —³ |
| Confirm dialog | Move focus | Choose; a fresh press commits / — | — / — | Cancel / Home, dismissing the dialog³ |
| Text entry | Walk A–Z, then All characters | Add (Open on All characters) / show results | Erase / — | Go back, discarding the edit / Home |
| USB storage | — | — / — | View stats / — | Stats → overview; the overview shows "Hold Back Disconnect" / disconnect |

Now Playing chords: hold Play + Vol skips a track; hold Menu + Vol seeks 10 s, and holding Vol previews.

¹ "Menu hold everywhere", set in Settings → Buttons: Screen action, Quick Settings, Up Next, Add to mixtape, Shuffle or Sleep timer. Screen action keeps each screen's own hold.

² Defaults. Settings → Buttons reassigns the Now Playing taps and holds, and a changed value says "Custom".

³ The first volume press pauses auto-charge in [the plug-in chooser](../src/app/screens/plug_chooser.c#L343). The other marked cells record the design targets: Menu in pickers follows the list rule, and Hold Back on a confirm goes Home and dismisses the dialog without acting.

**Text entry.** The A–Z strip and All characters form one Vol-driven focus group: Vol+ walks A to Z, then All characters, and Vol− walks back. A chevron at the strip's edge points to the letters out of view. Letters with no results are greyed; the bright ones are the suggested next letters. The count is live. The Play hint follows focus: "Add" on a letter, "Open" on All characters.

## Themes

Screens use colour roles only. The five official themes, Graphite, Neon Noir, Sunset, Sea Glass and Classic, are Material 3 tonal schemes (`app/default_theme.c`): each is a primary, neutral, neutral-variant, tertiary and sky seed plus a polarity, and the roles below are tones of those seeds.

| Theme | primary | neutral | neutral-variant | tertiary | sky | polarity |
|---|---|---|---|---|---|---|
| Graphite | blue 217°, chroma 172 | blue-grey 219°, 26 | 219°, 42 | pink 345°, 130 | blue 217°, 150 | dark |
| Neon Noir | cyan 174°, 210 | violet 281°, 44 | 281°, 60 | magenta 292°, 170 | magenta 292°, 190 | dark, horizon |
| Sunset | orange 28°, 216 | rose 350°, 40 | 350°, 56 | magenta 320°, 180 | magenta 320°, 200 | dark, horizon |
| Sea Glass | teal 167°, 190 | teal-grey 183°, 34 | 183°, 50 | blue 200°, 120 | teal 167°, 160 | dark |
| Classic | burnt orange 24°, 200 | warm cream 42°, 34 | 42°, 52 | blue 200°, 130 | orange 24°, 140 | light |

The mockup roles and the `ThemeColors` fields they correspond to:

| Mockup role | `ThemeColors` field | Use |
|---|---|---|
| bg | `background` | Screen background |
| head | `header_background` | Header and footer surface |
| sel | `selection_background` | Focus fill |
| accent | `accent` | Slider fill, section labels, ✓, artist line, draining bar |
| text | `text` | Labels |
| text2 | `text_secondary` | Values, chevrons, row icons, captions, inner detail |
| text3 | `text_tertiary` | Needs-something labels at rest, terrain floor |
| divider | `divider` | Tonal edge between areas; surfaces replace most uses |
| danger | `danger` | Destructive rows and the danger-tinted pill |
| alt | `accent_alt` | Notes and notice dots |
| thumb | `scrollbar_thumb` | Scrollbar thumb, a 70 % mix of text2 into bg; its track is surface_high |
| success (not a mockup stylesheet role; the terrain drawing uses it directly) | `success` | Terrain write half |
| header text | `header_text` | Header title, countdown, key chips |
| grid | none | Grid depth lines |
| header text, secondary | `header_text` blended over `header_background` at `THEME_HEADER_SECONDARY_ALPHA` | Header status text, chip outlines, footer verbs |

- In the mockups, the selection fill for every theme is `selection_background` mixed 10 % toward `selection_top`.
- Every theme's header text is the on-surface role, so the title, countdown and key chips follow the scheme's polarity.
- Classic is the one light scheme: its surface tone is 98, so `md3_theme` gives it a light header band, and its header text, countdown and key chips use the on-surface role.
- A saved Appearance from before this palette rework keeps its identity: Graphite is still `APPEARANCE_GRAPHITE`, and every theme name and button path is unchanged.

**Contrast.** The ratios below were measured by reading `default_theme_set_appearance` for each theme: the firmware's own role colours after the `Color` narrowing the panel receives, with the WCAG relative-luminance formula and the sRGB transfer curve. They are what ships, not mockup picks.

| Theme | text / bg | text2 / bg | text3 / bg | primary / bg | sel text / sel fill | header text / band |
|---|---|---|---|---|---|---|
| Graphite | 15.27 | 11.57 | 7.63 | 11.41 | 9.02 | 14.39 |
| Neon Noir | 15.60 | 11.31 | 7.39 | 17.63 | 9.99 | 14.74 |
| Sunset | 15.28 | 11.51 | 7.57 | 13.94 | 8.97 | 14.40 |
| Sea Glass | 15.47 | 12.92 | 8.76 | 15.87 | 8.44 | 14.29 |
| Classic | 16.52 | 6.76 | 5.30 | 4.45 | 8.61 | 15.41 |

- Every theme keeps labels, values, captions and the primary at or above 4.45:1. Classic's primary is the lowest figure, still above the 3:1 large-text floor used for section labels and the draining bar.
- The selection fill is a container tone, so the focused row's own text stays above 8.44:1 and focus reads through the bar and a semibold label as well as the tint.
- The header band is surface_low, so its title, countdown and key chips stay above 14:1 in every theme, Classic included.
- Graphite's eight Accent choices measure 9.78:1 (purple) to 17.14:1 (teal) against its background.

## Screens

Each screen is on the contact sheet for its language, labelled with the ID below. Every screen shows one state at Medium text (L, P) or Large text (T).

![English screens](design/screens-en.png)

| ID | Screen | State shown and rules it demonstrates |
|---|---|---|
| L01 | Settings | Grouped categories with icons. Language is fourth, About last, and the scrollbar shows more rows below. No footer. |
| L02 | Language | Korean (ko) focused as a needs-fonts row, with a drawable fallback name and the next-step notice |
| L03 | Plug-in prompt | Countdown running and Connect to computer focused. The art follows the focused choice, the explanation is below the rows, and the footer reads Hold Play Always do this. |
| L05 | Artists, several scripts | Latin with Vietnamese, Greek, Cyrillic, Korean and Japanese names. This depends on the built-in fonts and extra.font. |
| L06 | Missing fonts | Glyph-box rows, a two-line notice counting names, and the scrollbar ending above the notice |
| L07 | Track actions | First row focused. Values inline, a divider before Delete file… in the danger colour, and playing bars in the header. No footer. |
| L07b | Delete file? | File wireframe, wrapped file name, consequence, then Cancel (focused) and Delete file, with Back Cancel |
| L08 | Buttons | "Now Playing" section label, Vol+ tap focused, and a changed mapping marked Custom. "Every screen" with Menu hold everywhere is further down. |
| L09 | Search | Letter strip as one focus group, live count, two previews with kind labels, and a two-line footer |
| L09b | Search results | Mixed Artist, Album and Song results, the same count as L09, and a long title and artist wrapping in one row |
| L10 | Clear history? | Clears and Keeps above full-width Cancel (focused), Export and clear, and Clear now, with Back Cancel |
| L11 | Now Playing, VU meters | Striped Sunset Disc behind the meters, accent artist line, album line, play state by the elapsed time, and the hold cue |
| L11b | Now Playing, Spectrum | Same metadata and transport as L11 |
| L12 | USB storage | Terrain hero, rate with read and write arrows, per-drive indicators, the eject sentence, and Menu View stats · Hold Back Disconnect |
| L13 | Sound shaping | Caption heading in the accent colour that says what the graph combines, "0 dB" and Preamp. No footer. |
| L14 | Recap, empty | "?" head, the message for the selected period, and Choose another period as a full-width row |
| L15 | Up Next, empty | The current track kept as the first row, the queue drawing, and Add tracks from Music as a full-width row, with Play Open · Hold Play Edit Up Next |
| T01 | Now Playing, Large | 22 px album in text2, 16 px format line, and the hold cue |
| T02 | Plug-in prompt, Large | Auto-charge paused, Run from USB power focused, USB power art, and the "3 of 4" cue under the art. No bolt. |
| T03 | Home, Large | Clock focused, and the "1–5 of 7" cue on a solid surface pointing to USB mode |
| T04 | Settings, Large | Grouped categories, 26 px text2 values, and the focus pill inset from the content area |
| P01 | Home, portrait | Loaded-track order with Now Playing first, and two-tone icons |
| P02 | Plug-in prompt, portrait | Title in the body, centred; the laptop band; wrapped rows; the "1 of 4" cue in de and ja; and a stacked, centred footer |
| P03 | Now Playing, portrait | Title, artist, album and format line under the cover, with a stacked, centred hold cue |
| P04 | Mixtapes, portrait | Saved mixtapes above the cassette, and a focused action wrapped to two lines (three in German). No footer. |

![German screens](design/screens-de.png)

![Japanese screens](design/screens-ja.png)
