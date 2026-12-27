#!/usr/bin/env node
// Locale completeness of the page (no browser needed).
//   node tests/static/check_locales.js WEBSITE_DIR [SRC_DIR]
// 1. en.js and ja.js have the same keys, recursively; arrays have the same length; functions take
//    the same number of parameters; no value is empty.
// 2. Every key the page looks up exists in both: data-i18n* attributes of index.html (in .ui), and
//    the `X.key` (explain) / `L.key` / `getLocale().a.b` lookups in ui.js.
//    A name bound in several scopes is accepted when any binding has the key.
// 3. Japanese strings identical to the English ones are listed as warnings (maybe untranslated).
// Exit 1 on any error.
const fs = require('fs'), path = require('path'), vm = require('vm');
const dir = process.argv[2] || 'website';
const load = (f, name) => {
  const ctx = {};
  vm.runInNewContext(fs.readFileSync(path.join(dir, 'js/locales', f), 'utf8') + `\nthis.__v=${name};`, ctx);
  return ctx.__v;
};
const uiSrc = fs.readFileSync(path.join(dir, 'js/ui.js'), 'utf8');
const en = load('en.js', 'LOCALE_EN'), ja = load('ja.js', 'LOCALE_JA');
const errors = [], warnings = [];
function cmp(a, b, p) {
  const ta = Array.isArray(a) ? 'array' : a === null ? 'null' : typeof a;
  const tb = Array.isArray(b) ? 'array' : b === null ? 'null' : typeof b;
  if (tb === 'undefined') { errors.push(`missing in ja: ${p}`); return; }
  if (ta !== tb) { errors.push(`type differs at ${p}: en ${ta}, ja ${tb}`); return; }
  if (ta === 'array') {
    if (a.length !== b.length) errors.push(`array length differs at ${p}: en ${a.length}, ja ${b.length}`);
    for (let i = 0; i < Math.min(a.length, b.length); i++) cmp(a[i], b[i], `${p}[${i}]`);
  } else if (ta === 'object') {
    for (const k of Object.keys(a)) cmp(a[k], b[k], `${p}.${k}`);
    for (const k of Object.keys(b)) if (!(k in a)) {
      // a section that ui.js reads with a fallback (getLocale().messages || {}) may exist in ja only:
      // English then comes from the C side
      const fallback = p === 'locale' && new RegExp(`getLocale\\(\\)\\.${k}\\s*\\|\\|`).test(uiSrc);
      (fallback ? warnings : errors).push(`missing in en: ${p}.${k}${fallback ? ' (ui.js falls back when it is missing)' : ''}`);
    }
  } else if (ta === 'function') {
    if (a.length !== b.length) errors.push(`parameter count differs at ${p}: en ${a.length}, ja ${b.length}`);
  } else if (ta === 'string') {
    if (!a.trim()) errors.push(`empty in en: ${p}`);
    if (!b.trim()) errors.push(`empty in ja: ${p}`);
    if (a === b && !/^[#.]/.test(a) && /[a-z]{4,}/i.test(a) && !/^[A-Z0-9 _.\-+()\/:]*$/.test(a)) warnings.push(`same text in en and ja at ${p}: ${JSON.stringify(a).slice(0, 60)}`);
  }
}
cmp(en, ja, 'locale');

const html = fs.readFileSync(path.join(dir, 'index.html'), 'utf8');
for (const m of html.matchAll(/data-i18n(?:-html|-tip|-aria)?="([^"]+)"/g))
  for (const [name, L] of [['en', en], ['ja', ja]])
    if (!L.ui || L.ui[m[1]] === undefined) errors.push(`index.html uses ui.${m[1]}, missing in ${name}`);
const ui = fs.readFileSync(path.join(dir, 'js/ui.js'), 'utf8');
// const X = getLocale().explain;  const L = getLocale().ui;  (aliases are found from the source)
// one name can be bound in several scopes (const L = getLocale(); ... const L = getLocale().ui;),
// so a lookup through it is accepted when any of its bindings has the key
const aliases = {};
for (const m of ui.matchAll(/const\s+([A-Za-z_]\w*)\s*=\s*getLocale\(\)(?:\.(\w+))?\s*;/g)) (aliases[m[1]] ||= []).push(m[2] || '');
const lookup = (L, sect, key) => (sect ? L[sect] : L) && (sect ? L[sect] : L)[key] !== undefined;
for (const [alias, sects] of Object.entries(aliases))
  for (const m of ui.matchAll(new RegExp(`\\b${alias}\\.([A-Za-z_]\\w*)`, 'g')))
    for (const [name, L] of [['en', en], ['ja', ja]])
      if (!sects.some(sect => lookup(L, sect, m[1]))) errors.push(`ui.js uses ${m[1]} through ${alias} (${sects.map(x => x || 'root').join('/')}), missing in ${name}`);
for (const m of ui.matchAll(/getLocale\(\)\.(\w+)\.(\w+)/g))
  for (const [name, L] of [['en', en], ['ja', ja]])
    if (!L[m[1]] || L[m[1]][m[2]] === undefined) errors.push(`ui.js uses ${m[1]}.${m[2]}, missing in ${name}`);

// 4. Every literal message the C code shows with DisplayMessage has a Japanese translation
//    (ja.messages; "Execute step %d" goes through messages.executeStep). Needs SRC_DIR as argv[3].
const srcDir = process.argv[3];
if (srcDir && ja.messages) {
  for (const f of fs.readdirSync(srcDir).filter(f => f.endsWith('.c'))) {
    const c = fs.readFileSync(path.join(srcDir, f), 'utf8');
    for (const m of c.matchAll(/DisplayMessage\("((?:[^"\\]|\\.)*)"/g)) {
      const msg = m[1];
      if (/%/.test(msg)) { if (/^Execute step %d$/.test(msg) && !ja.messages.executeStep) errors.push('ja.messages.executeStep missing'); else if (!/^Execute step/.test(msg)) warnings.push(`formatted C message not translatable by exact match: ${f}: "${msg}"`); continue; }
      if (ja.messages[msg] === undefined) errors.push(`C message without Japanese translation: ${f}: "${msg}"`);
    }
  }
}
const uniq = a => [...new Set(a)];
for (const w of uniq(warnings)) console.log('WARN ' + w);
for (const e of uniq(errors)) console.log('ERROR ' + e);
console.log(`aliases ${JSON.stringify(aliases)}`);
console.log(`RESULT locales ${errors.length ? 'FAIL' : 'PASS'} (${uniq(errors).length} errors, ${uniq(warnings).length} warnings)`);
process.exit(errors.length ? 1 : 0);
