# Fortress Shield — blokir yang lebih ketat dari Brave Shields

Fork Mises Browser (Chromium 105) + komponen blocking baru `fortress_shield`.

## Kenapa lebih ketat dari Brave

Brave masih "allow by default" untuk iklan self-hosted first-party dan hanya
blokir yang cocok daftar filter. Fortress pakai prinsip **deny by default** di
beberapa layer:

1. **Network layer (net stack intercept)** — semua request lewat satu checkpoint
   sebelum DNS resolve. Blokir berdasarkan:
   - Embedded blocklist (EasyList + EasyPrivacy + uBO badware, dikompilasi ke
     binary flatbuffer saat build — gak ada request ke server filter online)
   - **CNAME uncloaking**: IP hasil DNS resolve dicocokkan ke database IP
     tracking/ads networks. Tracker yang sembunyi di CNAME first-party tetap
     keblok (Brave versi lama gak penuh di sini).
   - Blokir berdasarkan kategori hostname (ads, analytics, fingerprint, session
     replay, font-tracking, push/notification CDP) — list lokal, update via
     file yang bisa di-replace tanpa build ulang.
2. **JS heuristics (renderer)** — hook di `fortress_shield_injection.js`:
   - Proxy trap untuk API fingerprinting umum: `canvas.getContext`,
     `AudioContext`, `navigator.plugins`, `WebGLRenderingContext`,
     `screen.width/height` mengembalikan noise, bukan nilai asli.
   - Kill switch untuk `sendBeacon`, `fetch(..., {keepalive:true})` ke domain
     yang gak di-whitelist user, dan `WebSocket` ke kategori tracking.
3. **Strict mode per-site** — default: semua third-party request ke kategori
   di atas diblok total, gak ada "signal sent" ala Brave. First-party
   yang cocok pola tracker pun diblok (tandai manual di list).
4. **No telemetry, no Google API** — semua komponen Safe Browsing /
   variations / crash reporting dinonaktifkan via GN args + patch flags
   (pola ungoogled-chromium, sudah include di `patches/`).

## Struktur

```
patches/
  001-fortress-shield-network.patch      # hook di content/browser network service
  002-disable-google-services.patch      # kill telemetry & google apis
chromium_src/components/fortress_shield/
  fortress_shield_service.cc/.h          # engine utama (URL checker + rule matcher)
  fortress_rules.{cc,h}                  # rule format + matcher (host suffix, regex-lite)
  fortress_lists/                        # blocklist kategori (plaintext, digabung saat build)
  fortress_injection.js                  # renderer-side fingerprint noise + kill switch
  BUILD.gn
script/
  setup_build_machine.sh                 # provisioning mesin build (16GB+ RAM)
  build_fortress.sh                      # init + apply patch + build arm64 debug/release
```

## Cara pakai (di mesin build, bukan VPS ini)

```bash
git clone https://github.com/mises-id/mises-browser-core.git fortress-browser
cd fortress-browser
# copy folder fortress ke dalam repo, lalu:
bash script/setup_build_machine.sh
bash script/build_fortress.sh --target arm64 --release
```

Output: `out/arm64-release/apks/MisesPublicStable.apk` (rename jadi Fortress Browser).

Butuh mesin: min 16 vCPU / 32GB RAM / 200GB disk untuk release build wajar
(~4-6 jam). Debug arm64 bisa di 8GB RAM tapi sangat lambat.
