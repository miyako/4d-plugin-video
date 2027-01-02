# Brochure

`Video-brochure.pdf` (English) and `Video-brochure.ja.pdf` (Japanese), A4, eight pages.

```bash
npm --prefix site run sync          # writes the list of themes that the build reads
python3 docs/brochure/build.py --preview
```

Chrome or Chromium is needed, and `pdftoppm` for the preview pictures in `.build/`. Then run the site build, which copies the PDFs.

- The text is in `strings/`. The status comes from `site/status.json`, the commands from `commands.json`.
- The windows are the captures in `site/src/assets/shots`.
- `images/art` is AI-generated; `manifest.json` has the model, the prompts and the cost.
- The pages have no bleed or crop marks. A print shop may ask for 3 mm of bleed.
