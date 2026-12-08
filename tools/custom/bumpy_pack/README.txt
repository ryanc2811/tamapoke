BUMPY — TAMAPOKE V3 FULL CONVERSION
==================================
All three approved master sheets converted into 36 TPK2 actions / 207 frame entries (69 per stage). No V2 animations or binaries are included. Stage order: Bumpy lamb, small-horned ram, large-horned flame ram. The V3 review ZIP had the two ram sheets in reverse order; corrected here.

INSTALL
1. Back up your existing /mons/ files on the microSD card.
2. Use the three stage_N/stage_N.bin files in this archive. Rename each to the existing registered custom species filename, e.g. pNNN.bin where NNN is the actual species ID in your build. Do not use arbitrary IDs or overwrite unrelated species.
3. Replace the corresponding files in /mons/ and restart TamaPoke. If these are new species rather than replacements, firmware registration and evolution definitions are required first. No species IDs were provided, so none have been assumed. This pack contains normal sprites only; existing custom shiny files will not be replaced. On firmware without SD storage use its supported upload method.

CONTENTS
Each stage has a TPK2 binary, per-action native-resolution PNG strips, 3x GIF previews, an overview GIF, timings JSON, the approved artwork, and a pmd_source folder with AnimData.xml and the converter-compatible action sheets. Walk-Anim.png has valid left/right rows (6 and 2) only; unused directions are blank. This is a source subset for TamaPoke's converter, not a complete SpriteCollab submission.

ART AND ANIMATION
Source art was reduced to native-sized hard-alpha pixel sprites, with a common 46-entry RGB565 palette. Face, muzzle and ears are baked into each approved pose, never independently warped. Walk cycles use small hoof lifts and whole-body motion; eating is a bobbing food-holding pose, not a fully hand-drawn chewing sequence. Flame palette flicker, sleep symbols, recoil, fire strike, jump, nod and breath use pose transitions and small pixel motions. Each action has multiple distinct frames, but this is still animation derived from one approved pose per action, not a separately hand-drawn PMD animation for each frame. GIF durations are rounded to the GIF format's 10-ms resolution. Overview GIFs loop all actions for review. Idle canvas height is deliberately 48 pixels so upstream TamaPoke uses a consistent 3x scale across the line on its main screen; other action canvases are trimmed around the shared centre and ground anchor.

VALIDATION
All three binaries parsed and checked against the upstream TPK2 header, palette, action IDs, frame counts, dimensions and durations. The generated PMD source XML and selected PNG rows were independently compared to every binary's decoded RGB565 pixels and timings; all match. Each per-action GIF was checked to contain multiple frames. No physical device testing or firmware modifications performed. Stock main-screen scheduler excludes Hop and Sit from random gestures; the binary includes them, but their playback depends on firmware. Attack playback also depends on your game context/build.

UPSTREAM REFERENCES
https://github.com/socquique/TamaPoke/blob/main/tools/pack_pmd.py
https://github.com/socquique/TamaPoke/blob/main/sdmon.cpp
https://github.com/socquique/TamaPoke/blob/main/TamaPoke.ino
