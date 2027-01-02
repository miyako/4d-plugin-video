// Links inside the site carry the base path, and /ja/ for Japanese pages.
const base = import.meta.env.BASE_URL.replace(/\/?$/, '/');
export type Lang = 'en' | 'ja';
export const href = (path: string, lang: Lang = 'en') => base + (lang === 'ja' ? 'ja/' : '') + path.replace(/^\//, '');
