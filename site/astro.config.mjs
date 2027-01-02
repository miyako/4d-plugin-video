// Site of the Video plug-in: Astro + Starlight, static output for GitHub Pages, English at / and Japanese at /ja/.
// scripts/sync-content.mjs runs first and writes src/generated and the documentation pages.
import fs from 'node:fs';
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';

const load = (p) => JSON.parse(fs.readFileSync(new URL(p, import.meta.url), 'utf8'));
const data = load('./src/generated/site.json');
// GitHub Pages serves a project site under /<repository>/. The workflow passes what configure-pages reports.
const site = process.env.SITE_ORIGIN || 'https://miyako.github.io';
const base = process.env.SITE_BASE || '/4d-plugin-video';
const page = (en, ja, slug) => ({ label: en, translations: { ja }, slug });

export default defineConfig({
  site,
  base,
  trailingSlash: 'always',
  integrations: [
    starlight({
      title: { en: 'Video for 4D', ja: 'Video for 4D' },
      description: 'A 4D plug-in that plays video and audio in a form area, and reads frames, tags and tracks without one.',
      defaultLocale: 'root',
      locales: { root: { label: 'English', lang: 'en' }, ja: { label: '日本語', lang: 'ja' } },
      logo: { src: './src/assets/logo.svg', alt: '' },
      favicon: '/favicon.svg',
      social: [{ icon: 'github', label: 'GitHub', href: data.github }],
      editLink: { baseUrl: `${data.github}/edit/main/site/` },
      customCss: ['./src/styles/theme.css'],
      components: { Footer: './src/components/Footer.astro', Hero: './src/components/Hero.astro', SocialIcons: './src/components/SocialIcons.astro' },
      expressiveCode: {
        shiki: { langs: [load('./src/generated/4d.json')] },
        themes: ['github-dark-default', 'github-light-default'],
        styleOverrides: { borderRadius: '0.5rem', codeFontSize: '0.85rem' },
      },
      head: [
        { tag: 'meta', attrs: { property: 'og:image', content: `${site}${base}/og.jpg` } },
        { tag: 'meta', attrs: { name: 'twitter:card', content: 'summary_large_image' } },
      ],
      sidebar: [
        { label: 'Video', items: [
          { label: 'Overview', translations: { ja: '概要' }, link: '/' },
          page('Playback', '再生', 'features/playback'),
          page('Frames and tags', 'フレームとタグ', 'features/frames'),
          page('Events and code', 'イベントとコード', 'features/code'),
          page('Status', '現状', 'status'),
        ] },
        { label: 'Guide', translations: { ja: 'ガイド' }, items: [page('Documentation', 'ドキュメント', 'docs'), ...data.guide.map((g) => page(g.en, g.ja, `docs/guide/${g.slug}`))] },
        { label: 'Commands', translations: { ja: 'コマンド' }, items: [page('All commands', 'すべてのコマンド', 'docs/commands'), ...data.themes.map((t) => page(t.en, t.ja, `docs/commands/${t.slug}`))] },
        { label: 'Reference', translations: { ja: 'リファレンス' }, items: [page('Constants', '定数', 'docs/reference/constants'), page('Error codes', 'エラーコード', 'docs/reference/errors'),
          page('Result objects', '結果のオブジェクト', 'docs/reference/objects'), page('Formats', 'フォーマット', 'docs/reference/formats')] },
      ],
    }),
  ],
});
