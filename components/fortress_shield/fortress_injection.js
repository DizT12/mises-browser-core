// Fortress Shield renderer injection: fingerprint noise + kill switch.
// Di-inject via WebContents::AddScriptToAllFrames saat RenderFrameCreated.
(() => {
  'use strict';
  if (window.__fortress) return;
  window.__fortress = true;

  const noise = (v, spread) => v + (Math.floor(Math.random() * spread) - spread / 2);

  // 1. Canvas fingerprint -> noise
  const origGetContext = HTMLCanvasElement.prototype.getContext;
  HTMLCanvasElement.prototype.getContext = function (...a) {
    const ctx = origGetContext.apply(this, a);
    if (ctx && a[0] === '2d') {
      const origGetImageData = ctx.getImageData;
      ctx.getImageData = function (x, y, w, h) {
        const d = origGetImageData.call(this, x, y, w, h);
        for (let i = 0; i < d.data.length; i += 4) {
          d.data[i] = noise(d.data[i], 2);      // R
          d.data[i + 1] = noise(d.data[i + 1], 2);
        }
        return d;
      };
    }
    return ctx;
  };

  // 2. WebGL vendor/renderer -> generic
  try {
    const proto = WebGLRenderingContext.prototype;
    const origParam = proto.getParameter;
    proto.getParameter = function (p) {
      if (p === 0x9245 || p === 0x9246) return 'Generic Renderer';  // UNMASKED_*
      return origParam.call(this, p);
    };
  } catch (e) {}

  // 3. AudioContext fingerprint -> noise
  try {
    const origFData = AnalyserNode.prototype.getFloatFrequencyData;
    AnalyserNode.prototype.getFloatFrequencyData = function (arr) {
      origFData.call(this, arr);
      for (let i = 0; i < arr.length; i++) arr[i] = noise(arr[i], 2);
    };
  } catch (e) {}

  // 4. navigator.plugins -> kosong
  try { Object.defineProperty(Navigator.prototype, 'plugins', { get: () => [] }); } catch (e) {}

  // 5. sendBeacon + fetch keepalive kill untuk cross-origin tanpa user gesture
  const BLOCKED_HOSTS = ['google-analytics.com', 'analytics.tiktok.com', 'connect.facebook.net',
    'segment.io', 'amplitude.com', 'mixpanel.com', 'hotjar.com', 'clarity.ms', 'matomo.cloud'];
  const isBlocked = (u) => { try { const h = new URL(u, location.href).hostname; return BLOCKED_HOSTS.some(b => h === b || h.endsWith('.' + b)); } catch (e) { return false; } };
  navigator.sendBeacon = function (url) { if (isBlocked(url)) return true; return navigator.sendBeacon.__orig ? navigator.sendBeacon.__orig(url) : false; };
  const origFetch = window.fetch;
  window.fetch = function (input, init) {
    const url = typeof input === 'string' ? input : (input && input.url) || '';
    if (init && init.keepalive && isBlocked(url)) return Promise.resolve(new Response('', { status: 204 }));
    return origFetch.call(this, input, init);
  };

  // 6. WebSocket ke tracking host -> langsung close
  const OrigWS = window.WebSocket;
  window.WebSocket = function (url, protos) {
    if (isBlocked(url)) { const fake = new EventTarget(); fake.close = () => {}; return fake; }
    return new OrigWS(url, protos);
  };
})();
