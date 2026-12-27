#!/usr/bin/env node
// End-to-end checks of the built page (website/ of a ref) in headless Chromium.
//   node tests/e2e/page.test.js WEBSITE_DIR
// Serves WEBSITE_DIR on a local port, then checks:
//   load        the WASM runtime starts, no page errors or console errors
//   controls    toolbar buttons drive the simulator: insert/delete/clear round, next/prev round,
//               algorithm buttons, step, deselect; the statistics panel shows the WASM getters' values
//   student-off with Student mode OFF (the default), running and stepping both algorithms and
//               hovering the tree shows no explanation output (banner text, tooltip, legend entries)
//   student-on  with Student mode ON, the terminating algorithm shows its cut explanation
//   locale      switching to Japanese and back changes the labels and never renders "undefined"
// Prints one line per check, "RESULT e2e PASS|FAIL", exit 1 on failure.
const http = require('http'), fs = require('fs'), path = require('path');
const { chromium } = require('playwright');
const dir = path.resolve(process.argv[2] || 'website');
const types = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm', '.css': 'text/css', '.png': 'image/png', '.data': 'application/octet-stream' };
const server = http.createServer((req, res) => {
  const p = path.join(dir, decodeURIComponent(req.url.split('?')[0]).replace(/^\/$/, '/index.html'));
  if (!p.startsWith(dir) || !fs.existsSync(p) || fs.statSync(p).isDirectory()) { res.writeHead(404); res.end(); return; }
  res.writeHead(200, { 'Content-Type': types[path.extname(p)] || 'application/octet-stream' });
  fs.createReadStream(p).pipe(res);
});

let failed = 0;
const check = (name, ok, detail = '') => { console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${detail ? ' — ' + detail : ''}`); if (!ok) failed++; };

(async () => {
  await new Promise(r => server.listen(0, '127.0.0.1', r));
  const url = `http://127.0.0.1:${server.address().port}/`;
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 1400, height: 900 } });
  const errors = [];
  page.on('pageerror', e => errors.push('pageerror: ' + e.message));
  page.on('console', m => { if (m.type() === 'error' && !/Failed to load resource/.test(m.text())) errors.push('console: ' + m.text()); });
  // only the local server: external hosts (the icon CDN) are blocked so the run does not depend on them
  const external = [];
  await page.route(u => !u.href.startsWith('http://127.0.0.1'), r => { external.push(r.request().url()); r.abort(); });
  await page.goto(url);
  await page.waitForFunction(() => typeof Module !== 'undefined' && Module.calledRun && typeof Module._GetNumAgents === 'function', null, { timeout: 30000 });
  await page.waitForTimeout(500);
  // the start-up network is a random example (main.c: InitNetwork(SDL_rand(6)+1, ...)); use the
  // fixed tutorial network (one leader, connected two-way rounds) so that every run checks the same
  await page.evaluate(() => Module._TutorialLoadNetwork());
  await page.waitForTimeout(300);
  const W = () => page.evaluate(() => ({
    n: Module._GetNumAgents(), R: Module._GetNumRounds(), r: Module._GetCurrentRound(),
    links: Module._GetCurrentRoundLinks(), classes: Module._GetNumAnonymityClasses(), unique: Module._GetNumUniqueAgents(),
    leaders: Module._GetNumLeaders(), root: Module._GetRootGuess(), sel: Module._GetSelectedEntity ? Module._GetSelectedEntity() : null,
  }));
  const click = async id => { await page.click('#' + id); await page.waitForTimeout(120); };
  const s0 = await W();
  check('load', s0.n > 0 && s0.R > 0, JSON.stringify(s0));

  // ── controls ──
  await click('btn-add-round');
  let s = await W();
  check('controls: insert round adds one round', s.R === s0.R + 1, `R ${s0.R} -> ${s.R}`);
  await click('btn-del-round');
  s = await W();
  check('controls: delete round removes it', s.R === s0.R, `R -> ${s.R}`);
  const before = await W();
  await click('btn-next-round');
  s = await W();
  const atEnd = before.r === before.R - 1;
  check('controls: next round', atEnd ? s.r === before.r : s.r === before.r + 1, `r ${before.r} -> ${s.r}`);
  await click('btn-prev-round');
  s = await W();
  check('controls: previous round', s.r === (atEnd ? before.r - 1 : before.r), `r -> ${s.r}`);
  // statistics panel mirrors the getters (ui.js polls them every 400 ms)
  await page.waitForTimeout(500);
  const stats = await page.evaluate(() => {
    const t = id => (document.getElementById(id) || {}).textContent || '';
    return { agents: t('stat-agents'), leaders: t('stat-leaders'), rounds: t('stat-rounds'), classes: t('stat-classes'), unique: t('stat-unique'), links: t('stat-links') };
  });
  s = await W();
  check('controls: statistics panel matches WASM', stats.agents.includes(String(s.n)) && stats.rounds.includes(String(s.R)) && stats.leaders.includes(String(s.leaders)) && stats.classes.includes(String(s.classes)),
        JSON.stringify(stats) + ' vs ' + JSON.stringify(s));
  // clear round on a copy: insert a copied round, clear it, check, delete it
  await click('btn-add-round');
  const withCopy = await W();
  await click('btn-clear-round');
  s = await W();
  check('controls: clear round empties the current round', s.links === 0 && s.R === withCopy.R, `links ${withCopy.links} -> ${s.links}`);
  await click('btn-del-round');
  s = await W();
  check('controls: back to the original network', s.R === s0.R, `R ${s.R}`);

  // algorithm buttons and the root output: append copies of the last round until R >= 3n (the
  // default network is connected with one leader), then run on the last round with an agent selected
  for (let k = 0; k < s0.R + 2; k++) await page.evaluate(() => window.dispatchEvent(new KeyboardEvent('keydown', { key: 'ArrowDown', code: 'ArrowDown', bubbles: true })));
  await page.waitForTimeout(150);
  const target = 3 * s0.n;
  await page.evaluate(t => { for (let k = 0; Module._GetNumRounds() < t && k < 200; k++) window.dispatchEvent(new KeyboardEvent('keydown', { key: '+', code: 'Equal', bubbles: true })); }, target);
  await page.waitForTimeout(200);
  const grown = await W();
  check('controls: rounds appended with + up to 3n', grown.R >= target && grown.r === grown.R - 1, `R=${grown.R}, r=${grown.r}`);
  const selected = await page.evaluate(() => { if (Module._TestSelectEntity) { Module._TestSelectEntity(0); return true; } return false; });
  await click('algo-term');
  const term = await W();
  await click('algo-stab');
  const stab = await W();
  await click('algo-none');
  const none = await W();
  check('controls: algorithm buttons drive the root output (R >= 3n: both output n)', selected && none.root === -1 && stab.root === s0.n && term.root === s0.n,
        `none ${none.root}, stabilizing ${stab.root}, terminating ${term.root} (n=${s0.n}, R=${grown.R})`);

  // ── Student mode OFF (default) ──
  const offState = await page.evaluate(() => document.body.classList.contains('student-mode'));
  check('student-off: default is off', !offState);
  const box = await page.locator('#canvas').boundingBox();
  let leaked = [];
  for (const algo of ['algo-stab', 'algo-term']) {
    await click(algo);
    for (let k = 0; k < 4; k++) await click('btn-step');
    for (let k = 0; k < 25; k++) { // hover over the tree half of the canvas
      await page.mouse.move(box.x + box.width * (0.55 + 0.4 * (k % 5) / 5), box.y + box.height * (0.1 + 0.8 * Math.floor(k / 5) / 5));
      await page.waitForTimeout(15);
    }
    const out = await page.evaluate(() => ({
      banner: document.getElementById('algo-banner-explain').textContent.trim(),
      tip: document.getElementById('explain-tip').classList.contains('visible'),
      legend: ['leg-explain-halo', 'leg-explain-source', 'leg-explain-cut', 'leg-explain-weight']
        .filter(id => { const e = document.getElementById(id); return e && e.offsetParent !== null; }),
      events: Module._GetExplainEventCount ? Module._GetExplainEventCount() : 0,
    }));
    if (out.banner) leaked.push(`${algo}: banner "${out.banner.slice(0, 60)}"`);
    if (out.tip) leaked.push(`${algo}: tooltip visible`);
    if (out.legend.length) leaked.push(`${algo}: legend ${out.legend.join(',')}`);
    if (out.events) leaked.push(`${algo}: ${out.events} explain events recorded in WASM`);
  }
  check('student-off: no explanation output, nothing recorded', leaked.length === 0, leaked.join('; '));

  // ── Student mode ON ──
  await click('btn-options');
  await click('opt-student-mode');
  await click('btn-options'); // close the panel (Escape would also deselect the agent)
  await click('algo-none');
  await click('algo-term');
  await page.waitForTimeout(300);
  const on = await page.evaluate(() => ({ cls: document.body.classList.contains('student-mode'), banner: document.getElementById('algo-banner-explain').textContent.trim() }));
  check('student-on: terminating shows its cut explanation', on.cls && on.banner.length > 0, JSON.stringify(on).slice(0, 160));
  await click('btn-options');
  await click('opt-student-mode');
  await click('btn-options');
  const off2 = await page.evaluate(() => ({ cls: document.body.classList.contains('student-mode'), banner: document.getElementById('algo-banner-explain').textContent.trim(),
                                           events: Module._GetExplainEventCount ? Module._GetExplainEventCount() : 0 }));
  check('student-off again: output cleared', !off2.cls && off2.banner === '' && off2.events === 0, JSON.stringify(off2));
  await click('algo-none');

  // ── locale ──
  const textOf = () => page.evaluate(() => document.getElementById('toolbar').innerText);
  const en = await textOf();
  await click('btn-lang');
  const ja = await textOf();
  const body = await page.evaluate(() => document.body.innerText);
  check('locale: switching to Japanese changes the toolbar', ja !== en && /[\u3040-\u30ff\u4e00-\u9faf]/.test(ja + body), ja.slice(0, 60).replace(/\n/g, ' '));
  check('locale: no "undefined" in the page text', !/undefined|\[object /.test(body));
  await click('btn-lang');
  const back = await textOf();
  check('locale: switching back restores English', back === en);

  check('no page or console errors', errors.length === 0, errors.slice(0, 3).join(' | '));
  if (external.length) console.log(`note: blocked external requests: ${[...new Set(external)].join(', ')}`);
  await browser.close();
  server.close();
  console.log(`RESULT e2e ${failed ? 'FAIL' : 'PASS'} (${failed} failed)`);
  process.exit(failed ? 1 : 0);
})().catch(e => { console.log('FAIL exception ' + e.stack); console.log('RESULT e2e FAIL'); server.close(); process.exit(1); });
