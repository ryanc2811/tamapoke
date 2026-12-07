SHEEP STARTER — TPK2 ANIMATION ASSET PACK

3 original evolution stages, 12 actions per stage, 207 frame entries.
PNG strips use transparent backgrounds and consistent per-action frame dimensions. GIFs are previews; JSON records frame timings and action IDs.

Each stage_N.bin uses the documented TamaPoke TPK2 layout: shared RGB565 palette, 0xFF transparency, action IDs 0–11, per-frame timings and row-major indexed pixels. Binary structure validated by parsing, not tested on physical hardware.

Integration: assign unused species IDs supported by your firmware build (do not overwrite existing species unless intended), name the files pNNN.bin under /mons/ and update the species/dex, evolution links, starter list and thumbnails. Upstream firmware uses uint8_t species IDs; forks may differ. The stock home behaviour scheduler does not automatically select Hop or Sit; firmware changes may be needed to trigger these.

Art approach: these are pixel-edited and procedurally animated derivatives of the previous idle assets, not separately hand-drawn action poses; sleep and sit use compressed poses, walking uses lower-body articulation and mirrored directions. The final evolution retains the original prior sprite silhouette.

References:
https://github.com/socquique/TamaPoke/blob/main/tools/pack_pmd.py
https://github.com/socquique/TamaPoke/blob/main/sdmon.h
