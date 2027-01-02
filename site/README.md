# Site

The feature site and documentation of the Video plug-in: Astro and Starlight, English at `/` and Japanese at `/ja/`.

```bash
cd site
npm ci
npm run dev      # http://localhost:4321/4d-plugin-video/
npm run build    # writes dist/, and fails on a broken internal link, anchor or missing image
```

## Where the content comes from

| Content | Source |
|---|---|
| What is tested and released | `status.json`, and nowhere else. The brochure reads it too |
| Command pages | `commands.json` and `results.json` at the root, explanations and examples in `src/reference/notes.mjs` |
| Guide | Sections of `docs/MANUAL.md` and `docs/MANUAL.ja.md`, with extra text in `src/guides/` |
| Home and feature pages | `src/content/docs/` |
| Screenshots | `src/assets/shots/`, made by `screenshots/` |
| Brochure PDFs | Copied from `docs/brochure/` |

`scripts/sync-content.mjs` writes the generated pages before every build. It stops if a command, error or manual section has no text here, or if this site describes one that no longer exists.

## When a release is out

Set `release` in `status.json` to the version and its URL: the download button appears. Update the items and the date, then build the brochure again.

## Publish

`.github/workflows/pages.yml` runs only by hand. First set the Pages source of the repository to "GitHub Actions". The workflow passes the address and base path; for another host set `SITE_ORIGIN` and `SITE_BASE`.

The background art is AI-generated; model and prompts are in `docs/brochure/images/art/manifest.json`. Do not present it as a picture of the product.
