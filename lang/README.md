# Languages

Diamond Crush shows the language Q2 Pod is set to (System settings → Language), in 33 languages besides English. It has no
setting of its own, and it carries its own translations. A text or a language it lacks is in English.
The words drawn as pictures in your own game file (Excellent, Game Over) stay in English.

- `<code>.tsv`: the translations, in Q2 Pod's own format: `# <name>`, then `key<TAB>English<TAB>translation`.
  A line's `%` conversions must be the English's; `%2$s` puts them in another order.
- `pack.json`: the font and the sizes to draw.
- `<code>.q2l`, `ascii.q2l`: compiled with the letters they need. Only these go on the card.

To correct a translation, edit its `.tsv` and run `python3 tools/langpack.py build <code>` (needs Pillow with Raqm,
the fonts named in the script, and for Arabic arabic-reshaper and python-bidi). CI fails when a `.q2l` is out of date.

Letters are drawn from DejaVu Sans Bold, Noto Sans CJK (SIL Open Font License 1.1), Loma (TLWG, GPL with font exception) and
DejaVu Sans (Bitstream Vera licence).
