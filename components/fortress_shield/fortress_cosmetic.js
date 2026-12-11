// Fortress Shield v2 — ELEMENT KILLER (layer paling agresif)
// Setelah request diblok di network layer, elemen hasil render (iframe/img/div
// beriklan) tetap bisa makan layout & CPU. Injector ini menghancurkannya
// berdasarkan CosmeticalSurgery rules (format uBO/Adblock element hiding).
// Dipakai bareng fortress_lists/element_hide.txt
(() => {
  'use strict';
  if (window.__fortressCosmetic) return;
  window.__fortressCosmetic = true;

  // === Rules dipush dari native via FortressSetCosmeticRules(string[]) ===
  // Tiap rule format: ##selector  |  domain##selector  |  domain#@#selector
  let rules = [];      // [{scope: 'global'|domain, sel, exception}]
  const compiled = []; // {re, sel} pakai regex match per rule dengan domain

  function compile(raw) {
    rules = [];
    for (const line of raw) {
      if (!line || line.startsWith('!')) continue;
      let domain = null, exception = false, sel = line;
      if (line.startsWith('##')) {
        sel = line.slice(2);
      } else {
        const m = line.match(/^([^#]+)(#@?#)(.+)$/);
        if (!m) continue;
        domain = m[1]; sel = m[3]; exception = m[2] === '#@#';
      }
      rules.push({ domain, sel, exception });
    }
    document.__fortressRules = rules;
  }
  window.__fortressSetCosmeticRules = compile;

  const currentDomains = () => [location.hostname, '*'];

  function apply() {
    const hosts = currentDomains();
    const kills = [], keeps = new Set();
    for (const r of rules) {
      if (r.exception && r.domain && hosts.some(h => h === r.domain || h.endsWith('.' + r.domain)))
        keeps.add(r.sel);
    }
    for (const r of rules) {
      if (r.exception) continue;
      const scoped = !r.domain || hosts.some(h => h === r.domain || h.endsWith('.' + r.domain));
      if (!scoped || keeps.has(r.sel)) continue;
      kills.push(r.sel);
    }
    if (!kills.length) return;
    let selector;
    try { selector = kills.join(','); } catch (e) { return; }
    document.querySelectorAll(selector).forEach(el => {
      // Tandai, jangan langsung remove — biar jaga layout stability & observer kita
      el.style.setProperty('display', 'none', 'important');
      el.style.setProperty('visibility', 'hidden', 'important');
      el.removeAttribute('src');
      el.setAttribute('data-fortress-killed', '1');
    });
  }

  // Observasi DOM: iklan sering inject setelah load (lazy ads)
  const mo = new MutationObserver(() => apply());
  const start = () => { apply(); mo.observe(document.documentElement, { childList: true, subtree: true }); };
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', start);
  else start();

  // === Heuristik DOM: hancurkan struktur pola iklan tanpa rules ===
  const AD_HINTS = ['ad-', '-ads', 'ads-', 'advert', 'banner-ad', 'sponsor', 'taboola',
    'outbrain', 'adslot', 'adunit', 'pubads', 'doubleclick', 'adsbygoogle', 'gpt-ad'];
  function heuristicKill(root) {
    root.querySelectorAll('iframe,div,ins,aside,img').forEach(el => {
      const sig = ((el.id || '') + ' ' + (el.className || '')).toLowerCase();
      if (AD_HINTS.some(h => sig.includes(h)) && el.closest('a[href^="mailto"]') === null) {
        el.style.setProperty('display', 'none', 'important');
        el.setAttribute('data-fortress-killed', '1');
      }
    });
    // Adsbygoogle ins + googlesyndication iframe langsung matikan
    root.querySelectorAll('ins.adsbygoogle, iframe[src*="doubleclick"], iframe[src*="googlesyndication"], iframe[src*="taboola"], iframe[src*="outbrain"]').forEach(el => el.remove());
  }
  const mo2 = new MutationObserver(muts => muts.forEach(m => heuristicKill(m.target instanceof Element ? m.target : document)));
  window.__fortressHeuristic = true;
  document.addEventListener('DOMContentLoaded', () => mo2.observe(document.documentElement, { childList: true, subtree: true }));
})();
