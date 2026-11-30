# Noto menu glyph subsets

These compact fonts provide the Japanese, Korean, Chinese, Cyrillic, Latin and Arabic glyphs used by the
translated in-game overlay and launcher. They are embedded by
`runtime/src/overlay/overlay_ui.cpp`, so those characters do not depend on fonts
installed on the player's computer.

The subsets were generated from the Google Fonts variable font sources in the
Noto Project repositories, at weight 600 (Arabic width axis 100), using FontTools.
Only glyphs needed by the overlay's and launcher's localized strings are retained. The original
variable fonts are not included. The corresponding SIL Open Font License 1.1
texts are included here as `OFL-JP.txt`, `OFL-KR.txt`, `OFL-SC.txt`, `OFL-Sans.txt`, and `OFL-Arabic.txt`.

Sources:

- Noto Sans JP: <https://github.com/google/fonts/tree/main/ofl/notosansjp>
- Noto Sans KR: <https://github.com/google/fonts/tree/main/ofl/notosanskr>
- Noto Sans SC: <https://github.com/google/fonts/tree/main/ofl/notosanssc>
- Noto Sans: <https://github.com/google/fonts/tree/main/ofl/notosans>
- Noto Sans Arabic: <https://github.com/google/fonts/tree/main/ofl/notosansarabic>


The Simplified Chinese completion keeps all previously included SC codepoints and
adds the glyphs needed by the completed UI. The SC subset uses FontTools 4.69.1 at
weight 600; the variable font source has SHA-256
`a3041811a78c361b1de50f953c805e0244951c21c5bd412f7232ef0d899af0da`.
To refresh it, union the existing subset's Unicode cmap with the new Simplified
Chinese text, subset the source, then instantiate `wght=600`. Also add new characters
to the glyph-range builder in [overlay_ui.cpp](../../../runtime/src/overlay/overlay_ui.cpp).
Keep the accompanying [OFL-SC.txt](./OFL-SC.txt).
