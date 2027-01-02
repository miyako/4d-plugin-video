// Writes the documentation pages of the site, in English and Japanese, from the repository's own sources:
//
//   commands.json, contracts/results.json, Video/src/core/Types.cpp (error texts)  -> docs/commands/*, docs/reference/*
//   docs/MANUAL.md, docs/MANUAL.ja.md, one page per section                         -> docs/guide/*
//   docs/FORMAT-MATRIX.md                                                           -> docs/reference/formats-evidence
//   docs/brochure/*.pdf                                                             -> public/downloads
//
// src/reference/notes.mjs and src/guides add the explanations. The build stops when they and the sources disagree:
// a command without notes, a note without a command, a manual section that was added or renamed, an unknown command in a text.
// Everything written here is ignored by Git (site/.gitignore).
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { notes, params, options, errors, fields } from '../src/reference/notes.mjs';
import { guide } from '../src/guides/index.mjs';

const site = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const repo = path.resolve(site, '..');
const read = (p) => fs.readFileSync(path.join(repo, p), 'utf8');
const json = (p) => JSON.parse(read(p));
const GITHUB = 'https://github.com/miyako/4d-plugin-video';
const LANGS = ['en', 'ja'];
const problems = [];
const need = (ok, text) => { if (!ok) problems.push(text); };

const api = json('commands.json');
const results = json('contracts/results.json');
const status = json('site/status.json');
const errorTexts = [...read('Video/src/core/Types.cpp').match(/const char\* const text\[\] = \{([\s\S]*?)\};/)[1].matchAll(/"([^"]*)"/g)].map((m) => m[1]);

const content = path.join(site, 'src/content/docs');
for (const d of LANGS.map((l) => path.join(content, l === 'en' ? '' : l, 'docs'))) for (const s of ['guide', 'commands', 'reference']) fs.rmSync(path.join(d, s), { recursive: true, force: true });

const themes = [...new Set(api.commands.map((c) => c.theme))];
const themeSlug = (t) => t.toLowerCase().replace(/ /g, '-');
const themeJa = { Source: 'ソース', Transport: '再生の操作', 'Audio and display': '音声と表示', Tracks: 'トラック', 'Metadata and images': 'メタデータと画像', Notifications: '通知' };
const anchor = (s) => s.toLowerCase().replace(/[^\p{L}\p{N}\s_-]/gu, '').trim().replace(/\s/g, '-');
const commandNames = api.commands.map((c) => c.name);
const constantNames = Object.values(api.constants).flat().map((k) => k.name);
const byName = new Map(api.commands.map((c) => [c.name, c]));

// Checks: notes and sources must name the same things.
for (const n of commandNames) need(notes[n], `notes.mjs has nothing about ${n}`);
for (const n of Object.keys(notes)) need(byName.has(n), `notes.mjs describes ${n}, which commands.json lacks`);
for (const o of Object.keys(api.sourceOptions)) need(options[o], `notes.mjs lacks the option ${o}`);
for (const [k, fs_] of Object.entries(results)) for (const f of Object.keys(fs_)) need(fields[k]?.[f], `notes.mjs lacks the field ${k}.${f}`);
need(errorTexts.length === api.constants['VID errors'].length && errors.length === errorTexts.length, 'error constants, texts and notes differ in number');

function checkNames(text, where) {
  for (const m of text.matchAll(/`(VID [^`(]+?)`/g)) {
    const n = m[1];
    need(byName.has(n) || constantNames.includes(n) || constantNames.some((c) => c.startsWith(n + ' ')), `${where}: unknown name ${n}`);
  }
}
// `VID COMMAND` in running text becomes a link to its entry. depth: folders between the page and docs/.
function link(text, depth) {
  let fence = false;
  return text.split('\n').map((line) => {
    if (/^\s*```/.test(line)) fence = !fence;
    if (fence || /^#/.test(line)) return line;
    return line.replace(/(?<!\[)`(VID [^`]+?)`(?!\])/g, (m, n) => byName.has(n) ? `[${m}](${'../'.repeat(depth)}commands/${themeSlug(byName.get(n).theme)}/#${anchor(n)})` : m);
  }).join('\n');
}
const out = (lang, file, title, description, body, extra = '') => {
  const p = path.join(content, lang === 'en' ? '' : lang, 'docs', file);
  fs.mkdirSync(path.dirname(p), { recursive: true });
  fs.writeFileSync(p, `---\ntitle: ${JSON.stringify(title)}\ndescription: ${JSON.stringify(description.replace(/^- /, ''))}\neditUrl: false\n${extra}---\n\n${body.trim()}\n`);
};
const cell = (s) => s.replace(/\|/g, '\\|');

const typeName = (t, lang) => api.types[t][lang];
function signature(c) {
  let s = '';
  c.params.forEach((p, i) => { const part = `${i ? '; ' : ''}${p.name} : ${api.types[p.type].en}`; s += p.optional ? `{${part}}` : part; });
  const r = api.types[c.returns === 'E' || c.returns === 'B' ? 'I' : c.returns].en;
  return `${c.name}${s ? `(${s})` : ''} -> ${r}`;
}

let pages = 0;
for (const lang of LANGS) {
  const L = (en, ja) => (lang === 'en' ? en : ja);
  const themeName = (t) => L(t, themeJa[t] ?? t);

  // ---- Commands
  const scope = { form: L('Form areas only. An offscreen token returns 11.', 'フォームエリア専用。オフスクリーントークンでは 11 を返す。'), offscreen: L('Offscreen tokens only. A form area returns 11.', 'オフスクリーントークン専用。フォームエリアでは 11 を返す。'),
    any: L('Form areas and offscreen tokens.', 'フォームエリアとオフスクリーントークン。'), none: L('Needs no area.', 'エリア不要。') };
  const wait = { yes: L('Waits for its result, up to the timeout.', 'タイムアウトまで結果を待つ。'), offscreen: L('Waits on offscreen tokens, unless you pass `wait` False.', 'オフスクリーンでは `wait` に False を渡さない限り待つ。'), no: '' };
  for (const t of themes) {
    const body = [];
    for (const c of api.commands.filter((x) => x.theme === t)) {
      const n = notes[c.name]; if (!n) continue;
      checkNames(n[lang].join('\n'), `notes ${c.name}`);
      body.push(`## ${c.name}`, '', c.summary[lang], '', '```4d', signature(c), '```', '');
      if (c.params.length) {
        body.push(L('| Parameter | Type | |', '| 引数 | 型 | |'), '|---|---|---|');
        for (const p of c.params) {
          const d = params[`${c.name}/${p.name}`] ?? params[p.name];
          need(d, `notes.mjs lacks the parameter ${p.name} of ${c.name}`);
          const text = c.name === 'VID Probe file' && p.name === 'options' ? L('Only `timeout`, in seconds.', '`timeout` (秒) のみ。') : d?.[lang] ?? '';
          body.push(`| \`${p.name}\`${p.optional ? L(' (optional)', ' (省略可)') : ''} | ${typeName(p.type, lang)} | ${cell(text)} |`);
        }
      }
      const fail = c.returns === 'E' ? '' : c.onFailure === 'empty picture' ? L('An empty picture on failure.', '失敗時は空のピクチャー。') : L(`\`${JSON.stringify(c.onFailure)}\` on failure.`, `失敗時は \`${JSON.stringify(c.onFailure)}\`。`);
      const resultType = c.returns === 'E' ? L('Integer: 0 or an [error code](../../reference/errors/).', '整数: 0 または[エラーコード](../../reference/errors/)。') : c.returns === 'B' ? L(`Integer: 0 or 1. ${fail}`, `整数: 0 または 1。${fail}`) : `${typeName(c.returns, lang)}. ${fail}`.replace('. ', lang === 'en' ? '. ' : '。');
      body.push(`| ${L('**Result**', '**結果**')} | | ${resultType} |`);
      if (!c.params.length) body.splice(body.length - 1, 0, L('| | | |', '| | | |'), '|---|---|---|');
      body.push('', `*${[scope[c.scope], wait[c.blocking]].filter(Boolean).join(' ')}*`, '', ...n[lang].flatMap((x) => [x, '']), '```4d', n.code, '```', '');
      if (c.name === 'VID SET SOURCE') {
        body.push(`### ${L('Options', 'オプション')} {#options}`.replace(' {#options}', ''), '', L('| Option | Type | |', '| オプション | 型 | |'), '|---|---|---|');
        for (const [o, ty] of Object.entries(api.sourceOptions)) body.push(`| \`${o}\` | ${typeName(ty, lang)} | ${options[o]?.[lang]} |`);
        body.push('', L('Offscreen, the playback options accept only their defaults; anything else returns 11.', 'オフスクリーンでは、再生に関するオプションは既定値だけを受け付け、それ以外には 11 を返します。'), '');
      }
    }
    const text = link(body.join('\n'), 2).replaceAll('](#options)', L('](#options)', '](#オプション)'));
    out(lang, `commands/${themeSlug(t)}.md`, themeName(t), L(`Commands of the Video plug-in: ${t}.`, `Video プラグインのコマンド: ${themeJa[t]}。`), text, 'tableOfContents:\n  maxHeadingLevel: 2\n');
    pages++;
  }
  {
    const body = [L(`The plug-in has ${api.commands.length} commands. Times are seconds, results of type E are error codes, and an omitted number is the same as 0.`, `プラグインには ${api.commands.length} 個のコマンドがあります。時間は秒単位、省略した数値は 0 と同じです。`).replace(', results of type E are error codes', ''), ''];
    if (api.status !== 'frozen') body.push(':::note', L('The command numbers are provisional until the first release. Names and parameters are those of version ', 'コマンド番号は最初のリリースまで暫定です。名前と引数はバージョン ') + read('VERSION').trim() + L('.', ' のものです。'), ':::', '');
    for (const t of themes) {
      body.push(`## [${themeName(t)}](./${themeSlug(t)}/)`.replace(/\[(.*?)\]\(.*?\)/, '$1'), '', L('| Command | |', '| コマンド | |'), '|---|---|');
      for (const c of api.commands.filter((x) => x.theme === t)) body.push(`| [\`${c.name}\`](./${themeSlug(t)}/#${anchor(c.name)}) | ${cell(c.summary[lang])} |`);
      body.push('');
    }
    out(lang, 'commands/index.md', L('All commands', 'すべてのコマンド'), L('The 50 commands of the Video plug-in.', 'Video プラグインの 50 個のコマンド。').replace('50', api.commands.length), body.join('\n'));
    pages++;
  }

  // ---- Reference
  {
    const groupText = { 'VID state': L('Returned by `VID Get state` and in every event.', '`VID Get state` とすべてのイベントが返します。'), 'VID display': L('For `VID SET DISPLAY MODE` and the design property `displayMode`.', '`VID SET DISPLAY MODE` とデザインプロパティ `displayMode` に使います。'),
      'VID track': L('For the track commands.', 'トラックのコマンドに使います。'), 'VID time': L('The frame on screen, or the position of an offscreen session.', '表示中のフレーム、またはオフスクリーンセッションの位置。'), 'VID errors': L('See [errors](../errors/) for what to do.', '対処は[エラー](../errors/)を参照してください。') };
    const states = L(['No media', 'Opening', 'Open, or stopped at the start', 'The clock runs', 'The position is held', 'Waiting for data', 'The end was reached', 'Failed: load a source again or clear'], ['メディアなし', '開いている途中', '準備完了、または始めに戻って停止', '再生中', '位置を保って停止', 'データ待ち', '終わりに達した', '失敗。ソースを読み込み直すか消去する']);
    const body = [];
    for (const [g, ks] of Object.entries(api.constants)) {
      const extra = g === 'VID state';
      body.push(`## ${g}`, '', groupText[g] ?? '', '', extra ? L('| Constant | Value | Meaning |', '| 定数 | 値 | 意味 |') : L('| Constant | Value |', '| 定数 | 値 |'), extra ? '|---|---:|---|' : '|---|---:|');
      need(!extra || states.length === ks.length, 'state constants and their texts differ in number');
      ks.forEach((k, i) => body.push(`| \`${k.name}\` | ${k.value} |${extra ? ` ${states[i]} |` : ''}`)); body.push('');
    }
    out(lang, 'reference/constants.md', L('Constants', '定数'), L('State, display, track, time and error constants.', '状態、表示、トラック、時間、エラーの定数。'), link(body.join('\n'), 2));
    const e = [L('Commands that change something return one of these codes. `VID Get last error` adds the details, and an `error` event carries the same fields.', '設定や操作を行うコマンドは、次のいずれかを返します。詳細は `VID Get last error` で取得でき、`error` イベントにも同じ属性があります。'), '', L('| Code | Constant | The plug-in says | What to do |', '| コード | 定数 | プラグインのテキスト | 対処 |'), '|---:|---|---|---|'];
    api.constants['VID errors'].forEach((k, i) => e.push(`| ${k.value} | \`${k.name}\` | ${errorTexts[k.value]} | ${errors[i][lang]} |`));
    e.push('', L('## After a failure', '## 失敗した後'), '', L('Most failures leave the media as it was. Only an `error` event with `fatal` True, or state 7, means that the media is lost: load a source again or call `VID CLEAR`.', '多くの場合、失敗してもメディアはそのまま使えます。`fatal` が True の `error` イベント、または状態 7 の場合だけ、メディアは使えなくなっています。ソースを読み込み直すか、`VID CLEAR` を呼び出してください。'),
      '', L('A getter returns an empty value or -1 when it fails. When an empty value is also a normal answer, look at `VID Get last error` to tell them apart.', '取得コマンドは失敗すると空の値または -1 を返します。空の値が正常な結果でもある場合は、`VID Get last error` で区別してください。'));
    out(lang, 'reference/errors.md', L('Error codes', 'エラーコード'), L('Every error code, and what to do about it.', 'すべてのエラーコードと対処。'), link(e.join('\n'), 2));
    const used = { MediaInfo: ['VID Get media info', 'VID Probe file'], Track: ['VID Get tracks'], Chapter: ['VID Get chapters'], Tags: ['VID Get tags', 'VID Get file tags'], Error: ['VID Get last error'], Capabilities: ['VID Get capabilities'] };
    const ty = { text: L('Text', 'テキスト'), number: L('Number', '数値'), boolean: L('Boolean', 'ブール'), array: L('Collection', 'コレクション'), object: L('Object', 'オブジェクト'), 'boolean or null': L('Boolean or Null', 'ブールまたは Null') };
    const o = [L('The commands return copies: changing them changes nothing in the plug-in. All fields are always present.', 'コマンドはコピーを返します。変更してもプラグインには影響しません。すべての属性が常に含まれます。'), ''];
    for (const [k, fs_] of Object.entries(results)) {
      o.push(`## ${k}`, ''); if (used[k]) o.push(L('From ', '取得元: ') + used[k].map((n) => `\`${n}\``).join(L(' and ', '、')) + L('.', ''), '');
      o.push(L('| Field | Type | |', '| 属性 | 型 | |'), '|---|---|---|'); for (const [f, t] of Object.entries(fs_)) { need(ty[t], `unknown field type ${t}`); o.push(`| \`${f}\` | ${ty[t]} | ${fields[k]?.[f]?.[lang === 'en' ? 0 : 1] ?? ''} |`); } o.push('');
    }
    out(lang, 'reference/objects.md', L('Result objects', '結果のオブジェクト'), L('MediaInfo, Track, Chapter, Tags, Error and Capabilities.', 'MediaInfo、Track、Chapter、Tags、Error、Capabilities。'), link(o.join('\n'), 2));
    pages += 3;
  }

  // ---- Formats: the table of docs/FORMAT-MATRIX.md, in fewer columns
  {
    const src = read('docs/FORMAT-MATRIX.md');
    const table = (md) => [...md.matchAll(/^\| `([^`]+)` \|(.*)\|$/gm)].map((m) => [m[1], ...m[2].split('|').map((x) => x.trim())]);
    const [macPart, winPart] = src.split(/^## Windows 11/m);
    const rows = { mac: table(macPart), win: table(winPart ?? '') };
    need(rows.mac.length >= 15 && rows.win.length >= 15 && /macOS 15\.7\.3, Apple M3/.test(macPart), 'docs/FORMAT-MATRIX.md has another shape');
    const names = { 'numbered.mp4': L('MP4', 'MP4'), 'hevc_hlg.mov': L('QuickTime, HDR (HLG)', 'QuickTime、HDR (HLG)'), 'prores.mov': 'QuickTime', 'av1.mp4': 'MP4', 'mjpeg.avi': 'AVI', 'tagged.m4a': 'M4A', 'tagged.mp3': 'MP3', 'art.flac': 'FLAC', 'pcm.wav': 'WAV', 'h264.mkv': 'MKV', 'vp9_opus.webm': 'WebM' };
    const codec = { 'h264.mkv': 'h264', 'vp9_opus.webm': 'vp9, opus' };
    const yes = (v) => (v === 'yes' ? L('Yes', '可') : L('No', '不可'));
    const grid = (system) => {
      const t = [L('| File | Codecs | Opens | Plays | Exact frames |', '| ファイル | コーデック | 開く | 再生 | 正確なフレーム |'), '|---|---|---|---|---|'];
      for (const [f, n] of Object.entries(names)) {
        const r = rows[system].find((x) => x[0] === f), m = rows.mac.find((x) => x[0] === f);
        need(r && m, `FORMAT-MATRIX.md lacks ${f} (${system})`); if (!r || !m) continue;
        t.push(`| ${n} | ${(codec[f] ?? m[2]).replace(/ \+ /g, ', ')} | ${yes(r[3])} | ${yes(r[4])} | ${/^frame \d/.test(r[5]) ? L('Yes', '可') : /^frame error/.test(r[5]) ? L('No', '不可') : r[3] === 'yes' ? L('Audio', '音声') : '–'} |`);
      }
      return t;
    };
    const b = [L('The plug-in uses the media engine of the system, so the formats differ between macOS and Windows. Both tables are test results of one computer; another one can differ.', 'プラグインはシステムのメディア機能を使うため、対応形式は macOS と Windows で異なります。どちらの表も 1 台のコンピューターでのテスト結果で、ほかの環境では異なる場合があります。'), '',
      '## macOS', '', L('An M3 with macOS 15.7.3.', 'M3、macOS 15.7.3。'), '', ...grid('mac'), '',
      L('MKV and WebM are refused whatever they contain: error 4. The file extension must match the format, and a damaged file gives error 10. AV1 needs a Mac that can decode it.', 'MKV と WebM は内容に関係なく開けません (エラー 4)。拡張子は形式と一致している必要があり、破損したファイルはエラー 10 になります。AV1 には、デコードに対応した Mac が必要です。'), '',
      L('Rotated, mirrored and non-square-pixel video is shown, and captured, the right way up. HDR stills are converted to standard range.', '回転、反転、非正方形ピクセルの動画は、正しい向きと比率で表示、キャプチャーされます。HDR の静止画は標準の範囲に変換されます。'), '',
      '## Windows', '', L('A virtual machine with Windows 11 ARM64 that runs the x64 plug-in in emulation.', 'x64 版をエミュレーションで実行する、Windows 11 ARM64 の仮想マシン。'), '', ...grid('win'), '',
      L('- HEVC, AV1 and VP9 need extensions from the Microsoft Store. They were all present in this test.\n- WebM opens only if a decoder accepts its profile. The test file, VP9 profile 1, was refused with error 5.\n- HDR video plays, but a still of it gives error 11.\n- There are no chapters and no subtitles. Rotated video is turned; a mirrored clip is shown as stored.\n- The format is recognized from the content, whatever the extension says. A damaged file gives error 4.\n- Without a sound device, everything plays silently, and an audio file cannot play in reverse. If you connect a device later, load the source again to hear it.',
        '- HEVC、AV1、VP9 には Microsoft Store の拡張機能が必要です。このテストではすべて入っていました。\n- WebM は、デコーダーがプロファイルに対応している場合だけ開けます。テストに使った VP9 プロファイル 1 のファイルはエラー 5 になりました。\n- HDR 動画は再生できますが、静止画はエラー 11 になります。\n- チャプターと字幕はありません。回転した動画は正しい向きになりますが、反転指定のある動画は元の向きで表示されます。\n- 形式は拡張子に関係なく内容で判別します。破損したファイルはエラー 4 になります。\n- サウンドデバイスがない場合は、すべて無音で再生され、音声ファイルの逆再生はできません。後からデバイスを接続した場合は、ソースを読み込み直すと音が出ます。'), '',
      L('## Network', '## ネットワーク'), '', L('| Source | macOS | Windows |', '| ソース | macOS | Windows |'), '|---|---|---|',
      `| ${L('MP4 from a server with byte ranges', 'バイト範囲に対応したサーバーの MP4')} | ${L('Plays, seeks and gives frames', '再生、移動、フレームの取得ができる')} | ${L('Plays, seeks and gives frames', '再生、移動、フレームの取得ができる')} |`,
      `| ${L('Server without byte ranges', 'バイト範囲に対応しないサーバー')} | ${L('Error 13', 'エラー 13')} | ${L('Opens', '開ける')} |`,
      `| ${L('HLS, on demand', 'HLS (オンデマンド)')} | ${L('Plays and seeks', '再生と移動ができる')} | ${L('Error 4', 'エラー 4')} |`,
      `| ${L('HLS, live', 'HLS (ライブ)')} | ${L('Plays, and gives the current frame. No seek, step or loop', '再生と現在のフレームの取得ができる。移動、コマ送り、ループは不可')} | ${L('Error 4', 'エラー 4')} |`, '',
      L('Tested with HTTP on the same computer. HTTPS was not tested.', '同じコンピューター上の HTTP でテストしました。HTTPS は未確認です。'), '',
      L(`[All measurements](${GITHUB}/blob/main/docs/FORMAT-MATRIX.md) are in the repository.`, `[すべての測定結果](${GITHUB}/blob/main/docs/FORMAT-MATRIX.md) (英語) はリポジトリにあります。`)];
    out(lang, 'reference/formats.md', L('Formats', 'フォーマット'), L('What the plug-in opens and plays.', 'プラグインで開ける形式と再生できる形式。'), b.join('\n')); pages++;
  }

  // ---- Guide, from the manual
  const manual = read(lang === 'en' ? 'docs/MANUAL.md' : 'docs/MANUAL.ja.md').split(/^## /m).slice(1).map((s) => [s.slice(0, s.indexOf('\n')).trim(), s.slice(s.indexOf('\n') + 1).trim()]);
  need(manual.length === guide.length, `the ${lang} manual has ${manual.length} sections, src/guides/index.mjs ${guide.length}`);
  guide.forEach((g, i) => {
    const [title, text] = manual[i] ?? [];
    need(title === g[lang], `the ${lang} manual has the section "${title}" where src/guides/index.mjs expects "${g[lang]}"`);
    if (!text) return;
    const more = path.join(site, `src/guides/${lang}/${g.slug}.md`);
    let body = text.replace(L(/ To build it, see \[below\]\(#build\)\./, / ?ビルド方法は\[下記\]\(#ビルド\)を参照してください。/), '').replace(/\n(Evidence:|検証記録)[\s\S]*$/, '');
    if (fs.existsSync(more)) body += '\n\n' + fs.readFileSync(more, 'utf8').trim();
    if (g.slug === 'rules') body = body.replace(/\n\n(- [^\n]*533\.4)/, '\n$1');
    if (g.slug === 'events') for (const ev of Object.keys(api.events)) need(body.includes(`\`${ev}\``), `the ${lang} manual does not name the event ${ev}`);
    if (g.slug === 'properties') for (const p of Object.keys(api.properties)) need(p === 'version' || body.includes(`\`${p}\``), `the ${lang} manual does not name the property ${p}`);
    body = body.replace(/\]\(FORMAT-MATRIX\.md\)/g, '](../../reference/formats/)').replace(/\]\(([A-Za-z0-9-]+\.md)\)/g, `](${GITHUB}/blob/main/docs/$1)`).replace(' (英語) を参照', 'を参照')
      .replace(/\]\(shot:([a-z-]+)\)/g, `](${lang === 'en' ? '' : '../'}../../../../assets/shots/${lang}-$1.webp)`);
    checkNames(body, `guide ${lang}/${g.slug}`);
    const desc = body.replace(/^```[\s\S]*?^```$/gm, '').replace(/[`*]|\[|\]\([^)]*\)/g, '').split('\n').find((l) => l && !/^[!|#:]/.test(l) && !/[::]$/.test(l)) ?? g[lang];
    out(lang, `guide/${g.slug}.md`, title, desc.slice(0, 150), link(body, 2)); pages++;
  });
}

// ---- Downloads and facts for the components
const downloads = path.join(site, 'public/downloads');
fs.rmSync(downloads, { recursive: true, force: true }); fs.mkdirSync(downloads, { recursive: true });
const brochure = {};
for (const lang of LANGS) {
  const f = lang === 'en' ? 'Video-brochure.pdf' : `Video-brochure.${lang}.pdf`, p = path.join(repo, 'docs/brochure', f);
  if (fs.existsSync(p)) { fs.copyFileSync(p, path.join(downloads, f)); brochure[lang] = { file: f, size: fs.statSync(p).size }; } else console.warn(`sync-content: no ${f} yet`);
}
const generated = path.join(site, 'src/generated');
fs.mkdirSync(generated, { recursive: true });
fs.writeFileSync(path.join(generated, 'site.json'), JSON.stringify({ version: read('VERSION').trim(), github: GITHUB, commands: api.commands.length, themes: themes.map((t) => ({ slug: themeSlug(t), en: t, ja: themeJa[t] ?? t })), guide, brochure, status }, null, 1) + '\n');
// The 4D highlighter learns the names of the commands and constants from commands.json.
const grammar = JSON.parse(fs.readFileSync(path.join(site, 'src/grammars/4d.json'), 'utf8'));
const alt = (l) => `\\b(?:${[...l].sort((a, b) => b.length - a.length).join('|')})\\b`;
grammar.patterns = grammar.patterns.filter((p) => !/support\.function\.view/.test(p.name));
grammar.patterns.splice(3, 0, { name: 'support.function.video.4d', match: alt(commandNames) }, { name: 'constant.language.video.4d', match: alt(constantNames) });
fs.writeFileSync(path.join(generated, '4d.json'), JSON.stringify(grammar, null, 1) + '\n');

if (problems.length) { console.error(`sync-content: ${problems.length} problem(s)\n  ` + [...new Set(problems)].join('\n  ')); process.exit(1); }
console.log(`sync-content: ${pages} pages, ${api.commands.length} commands in ${LANGS.length} languages, brochures: ${Object.keys(brochure).join(', ') || 'none'}`);
