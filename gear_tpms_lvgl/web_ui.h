#pragma once
#include <pgmspace.h>

const char WEB_ICON[] PROGMEM = R"ICO(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 192 192"><rect width="192" height="192" rx="40" fill="#080a0e"/><path d="M52 50v92M96 50v92M140 50v92M52 96h88" stroke="#ffb400" stroke-width="12" stroke-linecap="round" fill="none"/><circle cx="96" cy="96" r="16" fill="#22e564"/></svg>)ICO";

const char WEB_MANIFEST[] PROGMEM = R"MAN({
  "name": "Gear TPMS Console",
  "short_name": "Gear·TPMS",
  "start_url": "/#live",
  "scope": "/",
  "display": "standalone",
  "orientation": "any",
  "background_color": "#080a0e",
  "theme_color": "#080a0e",
  "icons": [{
    "src": "/icon.svg",
    "sizes": "192x192 512x512",
    "type": "image/svg+xml",
    "purpose": "any maskable"
  }]
})MAN";

const char WEB_UI[] PROGMEM = R"WEBUI(<!doctype html><html lang="th"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#080a0e">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="apple-mobile-web-app-title" content="Gear·TPMS">
<link rel="manifest" href="/manifest.json">
<link rel="icon" type="image/svg+xml" href="/icon.svg">
<link rel="apple-touch-icon" href="/icon.svg">
<title>Gear·TPMS Console</title>
<style>
:root{
  --bg:#080a0e; --surf:#11141c; --surf2:#171c27; --glass:rgba(16,20,28,.88);
  --line:rgba(255,255,255,.08); --line2:rgba(255,255,255,.16);
  --fg:#f2f4f8; --mute:#8892a4;
  --amber:#ffb400; --cyan:#00e0ff; --green:#22e564; --red:#ff4757; --warn:#ffd43b;
  --ui:"Segoe UI","Noto Sans Thai","Sarabun","Leelawadee UI",system-ui,-apple-system,sans-serif;
  --num:ui-monospace,"SF Mono",Menlo,Consolas,"Roboto Mono",monospace;
  --r:14px; --rs:9px; color-scheme:dark;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{min-height:100%;height:auto;margin:0;padding:0;background:var(--bg);color:var(--fg);font:14px/1.45 var(--ui)}
body{
  background-image:
    radial-gradient(80% 55% at 50% 0%,rgba(0,224,255,.045),transparent 65%),
    repeating-linear-gradient(45deg,rgba(255,255,255,.012) 0 2px,transparent 2px 6px),
    repeating-linear-gradient(-45deg,rgba(255,255,255,.012) 0 2px,transparent 2px 6px);
}
[hidden]{display:none!important}
button,input{font:inherit;color:inherit}
button:focus-visible,input:focus-visible{outline:2px solid var(--cyan);outline-offset:2px}
.num{font-family:var(--num);font-variant-numeric:tabular-nums}
.muted{color:var(--mute)}
.small{font-size:12.5px}

/* ---------- App Shell (Fixed Nav + Normal Document Scroll: 100% WebView safe) ---------- */
.shell{min-height:100vh}
.top{
  position:sticky;top:0;z-index:30;height:48px;
  display:flex;align-items:center;gap:10px;
  padding:0 max(14px,env(safe-area-inset-right,0px)) 0 max(14px,env(safe-area-inset-left,0px));
  background:rgba(9,11,16,.96);border-bottom:1px solid var(--line);
}
.brand{display:flex;align-items:center;gap:8px;font:800 14px var(--num);letter-spacing:.14em}
.brand .mk{width:7px;height:18px;border-radius:2px;background:linear-gradient(180deg,var(--red),var(--amber));transform:skewX(-14deg)}
.brand em{font-style:normal;color:var(--amber)}
.hdr-gear{padding:2px 9px;border-radius:7px;font:800 12px var(--num);border:1px solid var(--line2);background:rgba(255,255,255,.04)}
.sp{flex:1}
.conn{display:inline-flex;align-items:center;gap:7px;padding:4px 10px;border-radius:99px;font:600 11.5px var(--ui);background:rgba(34,229,100,.1);border:1px solid rgba(34,229,100,.28);color:var(--green)}
.conn .dot{width:7px;height:7px;border-radius:50%;background:currentColor;box-shadow:0 0 8px currentColor}
.conn.bad{color:var(--red);background:rgba(255,71,87,.12);border-color:rgba(255,71,87,.35)}
.conn.sim{color:var(--warn);background:rgba(255,212,59,.1);border-color:rgba(255,212,59,.35)}

.body{display:block}
/* Left Nav Rail (Android Head Unit / Tablet / Desktop >=720px) */
nav.rail{
  position:fixed;left:0;top:48px;bottom:0;width:78px;z-index:25;
  display:flex;flex-direction:column;gap:4px;
  padding:10px 6px calc(10px + env(safe-area-inset-bottom,0px));
  background:rgba(11,14,20,.98);border-right:1px solid var(--line);
}
.tab{
  appearance:none;border:0;background:transparent;color:var(--mute);
  display:flex;flex-direction:column;align-items:center;justify-content:center;gap:4px;
  padding:10px 4px;border-radius:11px;cursor:pointer;font:600 11px var(--ui);position:relative;transition:.15s;
}
.tab svg{width:22px;height:22px;stroke:currentColor;fill:none;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
.tab:hover{color:var(--fg);background:rgba(255,255,255,.04)}
.tab[aria-selected=true]{color:var(--amber);background:rgba(255,180,0,.11)}
.tab[aria-selected=true]::before{content:"";position:absolute;left:0;top:22%;bottom:22%;width:3px;border-radius:0 3px 3px 0;background:var(--amber)}

main.cnt{
  margin-left:78px;min-height:calc(100vh - 48px);
  padding:14px max(14px,env(safe-area-inset-right,0px)) 24px 14px;
}

/* Mobile Portrait (<720px): Fixed Bottom Tab Bar like Native App */
@media(max-width:719px){
  nav.rail{
    top:auto;left:0;right:0;bottom:0;width:100%;height:auto;
    flex-direction:row;justify-content:space-around;
    padding:6px 4px calc(8px + env(safe-area-inset-bottom,0px));
    border-right:0;border-top:1px solid var(--line);
  }
  .tab{flex:1;padding:6px 2px;font-size:10.5px}
  .tab[aria-selected=true]::before{left:26%;right:26%;top:0;bottom:auto;width:auto;height:2.5px;border-radius:0 0 3px 3px}
  main.cnt{margin-left:0;padding:12px 12px calc(82px + env(safe-area-inset-bottom,0px))}
}

.page{display:none}.page.on{display:block}
#p-live.on{display:flex;flex-direction:column;min-height:calc(100vh - 76px)}
@media(max-width:719px){#p-live.on{min-height:auto}}
body.cockpit main.cnt{margin-left:0;padding:8px}

/* ---------- Cards & Primitives ---------- */
.card{background:var(--glass);border:1px solid var(--line);border-radius:var(--r);padding:14px;display:flex;flex-direction:column;min-width:0}
.hd{display:flex;align-items:center;justify-content:space-between;gap:8px;flex-wrap:wrap;margin-bottom:10px}
.hd h2{margin:0;font:700 10.5px var(--num);letter-spacing:.12em;text-transform:uppercase;color:var(--amber)}
.hd h3{margin:0;font:700 15px/1.25 var(--ui)}
.pill{display:inline-flex;align-items:center;gap:5px;padding:2px 9px;border-radius:99px;font:600 11.5px var(--ui);border:1px solid currentColor;white-space:nowrap}
.pill.ok{color:var(--green);background:rgba(34,229,100,.08)}
.pill.warn{color:var(--warn);background:rgba(255,212,59,.08)}
.pill.bad{color:var(--red);background:rgba(255,71,87,.08)}
.pill.info{color:var(--cyan);background:rgba(0,224,255,.08)}
.pill.off{color:var(--mute);border-color:var(--line2)}
.btn{
  appearance:none;cursor:pointer;border:1px solid var(--line2);background:var(--surf2);color:var(--fg);
  border-radius:var(--rs);padding:8px 13px;min-height:40px;font:600 13px var(--ui);transition:.15s;
  display:inline-flex;align-items:center;justify-content:center;gap:6px;text-decoration:none;
}
.btn:hover:not(:disabled){border-color:rgba(255,255,255,.32)}
.btn.pri{background:var(--amber);color:#140e00;border-color:var(--amber)}
.btn.pri:hover:not(:disabled){filter:brightness(1.08)}
.btn.dng{color:var(--red);border-color:rgba(255,71,87,.42);background:rgba(255,71,87,.06)}
.btn.sm{min-height:32px;padding:4px 10px;font-size:12px}
.btn:disabled{opacity:.38;cursor:not-allowed}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
.seg{display:inline-flex;background:#090b10;border:1px solid var(--line);border-radius:var(--rs);padding:3px;gap:3px}
.seg button{appearance:none;border:0;background:transparent;color:var(--mute);padding:6px 12px;min-height:34px;border-radius:6px;cursor:pointer;font:600 12.5px var(--ui)}
.seg button[aria-pressed=true]{background:var(--amber);color:#140e00}
.note{padding:10px 12px;border-radius:var(--rs);border:1px solid var(--line);background:rgba(255,255,255,.03);font-size:13px;color:var(--mute)}
.note b{color:var(--fg)}.note.warn{border-color:rgba(255,212,59,.4);color:var(--fg)}
.warn-bar{padding:8px 12px;margin-bottom:10px;border-radius:var(--rs);border:1px solid rgba(255,212,59,.45);background:rgba(255,212,59,.08);display:flex;align-items:center;gap:10px;flex-wrap:wrap;font-size:12.5px}
.simbar{border:1px dashed rgba(255,212,59,.45);border-radius:var(--rs);padding:8px 12px;margin-bottom:12px;font-size:12.5px;color:var(--mute)}
.simbar .row{margin-top:6px;gap:5px}

/* ---------- Sleek Thin H-Pattern ---------- */
.gate{width:100%;max-width:300px;margin:0 auto;display:block;touch-action:manipulation}
.h-bg{fill:none;stroke:#232834;stroke-width:5;stroke-linecap:round;stroke-linejoin:round}
.h-in{fill:none;stroke:#374054;stroke-width:1.4;stroke-linecap:round;stroke-linejoin:round}
.h-glow{fill:none;stroke-width:4.5;stroke-linecap:round;stroke-linejoin:round;filter:drop-shadow(0 0 6px currentColor);transition:stroke .2s}
.hnd{cursor:pointer}
.hnd .rsel{fill:none;stroke:#fff;stroke-width:1.8;stroke-dasharray:4 3;opacity:0;transition:opacity .15s}
.hnd.sel .rsel{opacity:.95}
.hnd .disc{fill:#0e1118;stroke-width:2;transition:all .16s}
.hnd text{font:800 18px var(--num);text-anchor:middle;dominant-baseline:central;pointer-events:none}
.hnd.un .disc{stroke:var(--red)!important;stroke-dasharray:4 3;opacity:.75}
.hnd.un text{fill:var(--red)!important;opacity:.8}
.hnd.cur .disc{fill:currentColor;fill-opacity:.24;stroke-width:2.5}
.hnd.cur{filter:drop-shadow(0 0 10px currentColor)}
.hnd.cur text{fill:#fff!important}
.knob{transition:transform .2s cubic-bezier(.22,1,.36,1);pointer-events:none}
.knob .halo{fill:rgba(255,255,255,.22)}
.knob .core{fill:#fff;stroke:#000;stroke-width:1.5}
@media(prefers-reduced-motion:reduce){.knob{transition:none}}

/* ---------- Page: LIVE COCKPIT ---------- */
.live-wrap{display:grid;grid-template-rows:1fr auto;gap:10px;flex:1;min-height:0}
.live-stage{
  --gc:#22e564; --gcs:rgba(34,229,100,.2);
  position:relative;border:1px solid var(--line);border-radius:var(--r);overflow:hidden;
  display:flex;flex-direction:column;
  background:
    linear-gradient(114deg,transparent 0 54%,rgba(255,71,87,.13) 54% 55.4%,transparent 55.4% 56.6%,rgba(255,180,0,.11) 56.6% 57.3%,transparent 57.3%),
    radial-gradient(55% 75% at 28% 52%,var(--gcs),transparent 72%),
    var(--glass);
}
.lv-top{display:flex;align-items:center;gap:8px;padding:10px 14px;border-bottom:1px solid var(--line);flex-wrap:wrap;z-index:2}
.lv-tag{font:800 11px var(--num);letter-spacing:.22em;color:#fff;background:var(--red);padding:2px 8px;border-radius:4px}
.lv-body{flex:1;display:grid;grid-template-columns:1.1fr 1fr;gap:12px;align-items:center;padding:12px 18px;z-index:1;min-height:0}
@media(max-width:719px){.lv-body{grid-template-columns:1fr;padding:12px}}
.lv-left{display:flex;flex-direction:column;align-items:center;text-align:center}
.lv-cap{font:700 11px var(--num);letter-spacing:.42em;color:var(--mute)}
.lv-num{
  font-family:"Arial Black","Segoe UI Black",Impact,"Helvetica Neue",Arial,sans-serif;
  font-weight:900;font-style:italic;line-height:.9;font-size:150px;
  color:var(--gc);text-shadow:0 0 36px var(--gcs),0 6px 0 rgba(0,0,0,.55);
  transform:skewX(-7deg);margin:4px 0 8px;padding-inline:.06em;
}
@media(min-width:720px){.lv-num{font-size:210px}}
@media(min-width:1000px){.lv-num{font-size:240px}}
.lv-num.flash{animation:fl .45s ease-out}
@keyframes fl{0%{transform:skewX(-7deg) scale(1.14);filter:brightness(1.7)}100%{transform:skewX(-7deg) scale(1);filter:none}}
.lv-state{font:600 15px var(--ui);color:var(--fg)}
.ladder{display:flex;gap:5px;margin-top:8px}
.ladder span{width:34px;height:28px;display:grid;place-items:center;border-radius:6px;font:800 14px var(--num);color:var(--mute);background:rgba(0,0,0,.45);border:1px solid var(--line);transform:skewX(-7deg)}
.ladder span.on{color:#080a0e;border-color:transparent}
.lv-right{display:flex;flex-direction:column;align-items:center;gap:8px}
.lv-hall{font:600 11.5px var(--num);color:var(--mute);background:rgba(0,0,0,.4);padding:4px 12px;border-radius:99px;border:1px solid var(--line)}
.lv-lost{position:absolute;inset:0;z-index:5;display:none;align-items:center;justify-content:center;background:rgba(0,0,0,.78);font:700 18px var(--ui);color:var(--red);text-align:center;padding:20px}
.live-stage.lost .lv-lost{display:flex}
.lv-exit{display:none}
body.cockpit .top,body.cockpit nav.rail,body.cockpit .simbar,body.cockpit .warn-bar{display:none!important}
body.cockpit main.cnt{padding:8px}
body.cockpit .lv-exit{display:inline-flex}
.dim-1{filter:brightness(.62)}.dim-2{filter:brightness(.36)}

/* Tire Strip (Live & TPMS) */
.tstrip{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px}
@media(max-width:719px){.tstrip{grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}}
.tcard{
  background:var(--glass);border:1px solid var(--line);border-top:3px solid var(--mute);
  border-radius:12px;padding:9px 12px;display:flex;flex-direction:column;gap:2px;min-width:0;
}
.tcard.ok{border-top-color:var(--green)}
.tcard.warn{border-top-color:var(--warn);background:rgba(46,36,0,.42)}
.tcard.bad{border-top-color:var(--red);background:rgba(56,8,8,.48)}
.tcard-hd{display:flex;justify-content:space-between;align-items:center;gap:4px;font:700 11px var(--num);color:var(--mute)}
.tcard-p{font:800 26px/1.1 var(--num);margin:2px 0}
.tcard-p small{font-size:12px;color:var(--mute);margin-left:3px;font-weight:600}
.tcard-m{display:flex;justify-content:space-between;font:600 11.5px var(--num);color:var(--mute);gap:6px;flex-wrap:wrap}
.tcard-mac{font:10.5px var(--num);color:var(--mute);overflow-wrap:anywhere;margin-top:2px}

/* ---------- Page: GEAR LEARN (Zero-scroll mobile!) ---------- */
.g-grid{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1.08fr);gap:12px;align-items:start}
@media(max-width:860px){.g-grid{grid-template-columns:minmax(0,1fr)}}
.col{display:flex;flex-direction:column;gap:12px;min-width:0}

.ql{margin-top:10px;padding-top:12px;border-top:1px solid var(--line);display:flex;flex-direction:column;gap:10px}
.ql-top{display:flex;align-items:center;gap:10px;flex-wrap:wrap}
.ql-big{width:42px;height:42px;border-radius:10px;display:grid;place-items:center;font:900 italic 24px/1 var(--num);border:1px solid var(--line2);flex-shrink:0}
.ql-info{flex:1;min-width:120px}
.ql-r1{display:flex;align-items:center;gap:6px;flex-wrap:wrap;font-weight:700;font-size:14px}
.ql-r2{font:600 11.5px var(--num);color:var(--mute);margin-top:2px}
.ql-act{display:flex;gap:8px;align-items:center}
.ql-act .btn.pri{flex:1;min-height:44px;font-size:14px}

.capbox{padding:11px;border:1px solid var(--red);border-radius:var(--rs);background:rgba(255,71,87,.08)}
.rec{display:inline-block;width:9px;height:9px;border-radius:50%;background:var(--red);box-shadow:0 0 8px var(--red);animation:bk 1s infinite;margin-right:6px;vertical-align:middle}
@keyframes bk{50%{opacity:.25}}
.prog{height:10px;background:#07090d;border:1px solid var(--line);border-radius:99px;overflow:hidden;margin:8px 0}
.prog i{display:block;height:100%;width:0;background:linear-gradient(90deg,var(--amber),var(--red));transition:width .25s linear}
.res{padding:9px 11px;border:1px solid var(--line);border-left:3px solid var(--green);border-radius:6px;background:rgba(255,255,255,.03);font-size:13px}
.res.bad{border-left-color:var(--red)}

/* Hall bars */
.hall{display:grid;gap:10px}
.hrow{display:grid;grid-template-columns:50px minmax(0,1fr) 52px;gap:8px;align-items:center}
.hrow .lb{font:700 12px var(--num);line-height:1.15}
.hrow .lb small{display:block;font:400 10.5px var(--ui);color:var(--mute)}
.meter{position:relative;height:14px;background:#07090d;border:1px solid var(--line);border-radius:99px;overflow:hidden}
.meter .fill{position:absolute;left:0;top:0;bottom:0;background:linear-gradient(90deg,rgba(255,180,0,.22),var(--amber));width:0;transition:width .15s linear}
.meter .tick{position:absolute;top:0;bottom:0;width:3px;margin-left:-1px;background:var(--cyan);box-shadow:0 0 6px var(--cyan);display:none}
.scale{display:flex;justify-content:space-between;font:10px var(--num);color:var(--mute);margin-top:2px}
.hval{font:700 15px var(--num);text-align:right}

/* Tables & Risk */
.tbl{overflow-x:auto}
table{width:100%;border-collapse:collapse;font:12.5px var(--num);font-variant-numeric:tabular-nums;min-width:360px}
th{font:600 11px var(--ui);color:var(--mute);text-align:right;padding:6px;border-bottom:1px solid var(--line);white-space:nowrap}
th:first-child,td:first-child{text-align:left}
td{padding:7px 6px;text-align:right;border-bottom:1px solid rgba(255,255,255,.04);white-space:nowrap}
tr.cur td{background:rgba(255,180,0,.08)}
tr.pick td:first-child{box-shadow:inset 3px 0 var(--cyan)}
tr.click{cursor:pointer}
.dbar{display:inline-block;width:44px;height:5px;background:#07090d;border-radius:99px;vertical-align:middle;margin-left:5px;overflow:hidden}
.dbar i{display:block;height:100%;background:var(--amber)}
.xbtn{appearance:none;border:1px solid var(--line);background:none;color:var(--red);border-radius:5px;padding:2px 8px;cursor:pointer;min-height:28px;font-weight:600}
.risk{display:grid;gap:7px}
.risk .rw{display:grid;grid-template-columns:56px minmax(0,1fr) auto;gap:8px;align-items:center;font-size:12.5px}
.risk .pr{font:800 14px var(--num)}
details.how{margin-top:8px;border-top:1px solid var(--line);padding-top:8px}
details.how summary{cursor:pointer;color:var(--mute);font-size:12.5px}
.steps{margin:8px 0 0;padding-left:1.2em;color:var(--mute);font-size:12.5px;display:grid;gap:4px}
.steps b{color:var(--fg)}

/* ---------- TPMS / Settings / System ---------- */
.two{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px;align-items:start}
@media(max-width:780px){.two{grid-template-columns:minmax(0,1fr)}}
.t2x2{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}
.wrow{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:8px}
@media(max-width:520px){.wrow{grid-template-columns:repeat(2,minmax(0,1fr))}}
.wchip{border:1px solid var(--line);border-radius:8px;padding:8px;font-size:12.5px;background:rgba(0,0,0,.3)}
.wchip b{display:block;font:700 11px var(--num);color:var(--mute)}
.wchip.done{border-color:rgba(34,229,100,.45)}
.wchip.wait{border-color:var(--amber);box-shadow:0 0 0 1px var(--amber) inset}
.fields{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px}
@media(max-width:480px){.fields{grid-template-columns:1fr}}
.field{display:grid;gap:4px}
.field label{font-size:12px;color:var(--mute)}
.inp{width:100%;background:#080a0e;border:1px solid var(--line2);border-radius:8px;padding:8px 10px;font:700 16px var(--num);min-height:42px}
.kvt{display:grid;grid-template-columns:minmax(0,max-content) 1fr;gap:7px 14px;font-size:13px;margin:0}
.kvt dt{color:var(--mute)}.kvt dd{margin:0;font-family:var(--num);text-align:right;overflow-wrap:anywhere}
.toast{position:fixed;left:50%;bottom:calc(74px + env(safe-area-inset-bottom,0px));transform:translateX(-50%);z-index:80;background:#090b10;border:1px solid var(--amber);color:var(--fg);padding:9px 16px;border-radius:99px;font-size:13px;max-width:calc(100vw - 28px);box-shadow:0 10px 30px rgba(0,0,0,.6)}
</style>
</head><body>
<div class="shell" id="shell">
  <header class="top">
    <div class="brand"><span class="mk"></span>GEAR<em>·</em>TPMS</div>
    <span class="hdr-gear" id="hdrGear">—</span>
    <div class="sp"></div>
    <div class="conn" id="conn"><span class="dot"></span><span id="connTxt">เชื่อมต่อ</span></div>
  </header>

  <div class="body">
    <nav class="rail" role="tablist" aria-label="เมนูหลัก">
      <button class="tab" role="tab" id="t-live" data-p="live">
        <svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/></svg><span>หน้าปัด</span>
      </button>
      <button class="tab" role="tab" id="t-gear" data-p="gear">
        <svg viewBox="0 0 24 24"><path d="M6 4v16M12 4v16M18 4v16M6 12h12"/><circle cx="6" cy="4" r="1.5" fill="currentColor"/><circle cx="12" cy="12" r="1.5" fill="currentColor"/></svg><span>เรียนรู้</span>
      </button>
      <button class="tab" role="tab" id="t-connect" data-p="connect">
        <svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="8"/><circle cx="12" cy="12" r="3"/><path d="M12 4v2M12 18v2M4 12h2M18 12h2"/></svg><span>TPMS</span>
      </button>
      <button class="tab" role="tab" id="t-settings" data-p="settings">
        <svg viewBox="0 0 24 24"><path d="M4 21v-7M4 10V3M12 21v-9M12 8V3M20 21v-5M20 12V3M1 14h6M9 8h6M17 16h6"/></svg><span>ตั้งค่า</span>
      </button>
      <button class="tab" role="tab" id="t-system" data-p="system">
        <svg viewBox="0 0 24 24"><rect x="4" y="4" width="16" height="16" rx="2"/><path d="M9 9h6v6H9z"/></svg><span>ระบบ</span>
      </button>
    </nav>

    <main class="cnt" id="mainCnt">
      <div class="warn-bar" id="wifiWarn" hidden>
        <span>⏱ WiFi จะปิดอัตโนมัติใน <b class="num" id="wifiWarnSec"></b></span>
        <div class="sp"></div>
        <button class="btn sm pri" id="btnExtendWifi">ต่อเวลา (+15 นาที)</button>
      </div>

      <div class="simbar" id="simbar" hidden>
        <b>โหมดตัวอย่าง (ไม่ได้ต่อบอร์ด)</b> เลือกเกียร์จำลอง:
        <div class="row" id="simPos"></div>
      </div>

      <!-- ===================== LIVE COCKPIT ===================== -->
      <section class="page on" id="p-live" aria-labelledby="t-live">
        <div class="live-wrap">
          <div class="live-stage" id="live">
            <div class="lv-top">
              <span class="lv-tag">LIVE</span>
              <span class="muted small">หน้าปัดแสดงผลสด</span>
              <div class="sp"></div>
              <button class="btn sm dng" id="lvMark" title="มาร์กว่าตอนนี้แสดงเกียร์ผิด">มาร์กผิด</button>
              <button class="btn sm" id="lvDim" title="หรี่แสงตอนกลางคืน">แสง: 100%</button>
              <button class="btn sm" id="lvBeep" aria-pressed="false">เสียง: ปิด</button>
              <button class="btn sm" id="lvWake" aria-pressed="false">คงจอ</button>
              <button class="btn sm pri" id="lvFull">เต็มจอ</button>
              <button class="btn sm dng lv-exit" id="lvExit">ออก</button>
            </div>
            <div class="lv-body">
              <div class="lv-left">
                <div class="lv-cap">GEAR</div>
                <div class="lv-num" id="lvNum">N</div>
                <div class="lv-state" id="lvState">—</div>
                <div class="ladder" id="lvLadder" aria-hidden="true"></div>
              </div>
              <div class="lv-right">
                <svg class="gate" id="lvGate" viewBox="0 0 260 210" role="img" aria-label="แผนผังเกียร์ H">
                  <path class="h-bg" d="M52 44V166M130 44V166M208 44V166M52 105H208"/>
                  <path class="h-in" d="M52 44V166M130 44V166M208 44V166M52 105H208"/>
                  <path class="h-glow" id="lvGlow" d="" stroke="#22e564"/>
                  <g id="lvNodes"></g>
                  <g class="knob" id="lvKnob" style="transform:translate(130px,105px)" hidden><circle class="halo" r="11"/><circle class="core" r="5"/></g>
                </svg>
                <div class="lv-hall num" id="lvHall">H0 — · H1 — · H2 —</div>
              </div>
            </div>
            <div class="lv-lost">ขาดการเชื่อมต่อกับบอร์ด<br>ตรวจว่ายังเชื่อม WiFi GearTPMS อยู่</div>
          </div>
          <div class="tstrip" id="lvTires"></div>
        </div>
      </section>

      <!-- ===================== GEAR LEARN ===================== -->
      <section class="page" id="p-gear" aria-labelledby="t-gear">
        <div class="g-grid">
          <div class="col">
            <!-- แผนผัง H + ปุ่มเรียนรู้ติดกัน จบในจอเดียวบนมือถือ! -->
            <div class="card">
              <div class="hd">
                <div><h2>H-PATTERN &amp; LEARN</h2><h3>แตะตำแหน่งเกียร์แล้วกดเก็บได้ทันที</h3></div>
                <span class="pill off" id="steady">—</span>
              </div>
              <svg class="gate" id="gate" viewBox="0 0 260 210" role="img" aria-label="แผนผังเกียร์ H กดเลือกเกียร์ที่จะเรียนรู้">
                <path class="h-bg" d="M52 44V166M130 44V166M208 44V166M52 105H208"/>
                <path class="h-in" d="M52 44V166M130 44V166M208 44V166M52 105H208"/>
                <path class="h-glow" id="gGlow" d="" stroke="#22e564"/>
                <g id="nodes"></g>
                <g class="knob" id="knob" style="transform:translate(130px,105px)" hidden><circle class="halo" r="11"/><circle class="core" r="5"/></g>
              </svg>

              <div class="ql">
                <div class="ql-top">
                  <div class="ql-big" id="selBig">N</div>
                  <div class="ql-info">
                    <div class="ql-r1"><span id="selTitle">เกียร์ N</span><span class="pill off" id="selState">—</span><span class="pill" id="lockPill">เปิด</span></div>
                    <div class="ql-r2" id="qlHall">สด: — | เก็บไว้: —</div>
                  </div>
                  <div class="seg" id="durSeg"><button data-v="5">5วิ</button><button data-v="10">10วิ</button><button data-v="20">20วิ</button></div>
                </div>
                <div class="ql-act">
                  <button class="btn pri" id="btnLearn">เก็บรอบแรก</button>
                  <button class="btn" id="btnLock">ล็อก</button>
                  <button class="btn dng" id="btnMark" title="มาร์กว่าตอนนี้แสดงเกียร์ผิด">มาร์กผิด</button>
                </div>
                <div class="capbox" id="capBox" hidden>
                  <div><span class="rec"></span><b id="capTitle">กำลังเก็บ</b></div>
                  <div class="prog"><i id="capBar"></i></div>
                  <div class="small muted num" id="capLive"></div>
                  <div class="row" style="margin-top:8px"><button class="btn sm dng" id="btnCancel">ยกเลิกรอบนี้</button></div>
                </div>
                <div class="res" id="lrnRes" hidden></div>
                <details class="how"><summary>วิธีเก็บค่าให้แม่น (แนะนำ 5-6 รอบ/เกียร์)</summary>
                  <ol class="steps">
                    <li><b>แตะตำแหน่งเกียร์</b> บนแผนผัง H ด้านบน แล้วเข้าเกียร์จริงให้นิ่ง</li>
                    <li>กดปุ่ม <b>เก็บเกียร์</b> แล้วขับตามปกติจนครบเวลา</li>
                    <li>เก็บซ้ำหลายรอบตามจังหวะขับจริง (สูงสุด 10 รอบ) แล้วดูช่อง <b>ความเสี่ยงสับสน</b></li>
                    <li>เสร็จแล้วกด <b>ล็อก</b> เพื่อกันมือไปกดทับ</li>
                  </ol>
                </details>
              </div>
            </div>

            <div class="card">
              <div class="hd"><div><h2>HALL SENSORS</h2><h3>กราฟค่าฮอลล์สด</h3></div><span class="pill info" id="curPill">ตอนนี้ —</span></div>
              <div class="hall" id="hall"></div>
              <div class="small muted" id="steadyTxt" style="margin-top:8px"></div>
            </div>
          </div>

          <div class="col">
            <div class="card">
              <div class="hd"><div><h2>RUNS DATA</h2><h3 id="runsTitle">ข้อมูลที่เก็บไว้ · เกียร์ N</h3></div><span class="pill off" id="runsPill">0/10 รอบ</span></div>
              <div id="runsSum" class="small" style="margin-bottom:8px"></div>
              <div class="tbl"><table id="runsTbl"><thead><tr><th>รอบ</th><th>H0</th><th>H1</th><th>H2</th><th>แกว่ง</th><th></th></tr></thead><tbody></tbody></table></div>
              <p class="muted small" style="margin:8px 0 0" id="runsNote"></p>
              <div class="row" style="margin-top:10px"><button class="btn sm dng" id="btnGearClear">ลบข้อมูลของเกียร์นี้</button></div>
            </div>

            <div class="card">
              <div class="hd"><div><h2>LEARNED TABLE</h2><h3>ตารางค่าทุกเกียร์</h3></div><span class="pill off" id="cnt">0/7</span></div>
              <div class="tbl"><table id="tbl"><thead><tr><th>เกียร์</th><th>รอบ</th><th>H0</th><th>H1</th><th>H2</th><th>ห่างสด</th><th>ห่างอื่น</th></tr></thead><tbody></tbody></table></div>
              <div class="row" style="margin-top:10px">
                <button class="btn sm dng" id="btnClear">ลบค่าทั้งหมด</button>
                <span class="muted small" id="clearHint"></span>
              </div>
            </div>

            <div class="card">
              <div class="hd"><div><h2>CONFUSION RISK</h2><h3>ความเสี่ยงสับสนระหว่างคู่เกียร์</h3></div></div>
              <div class="risk" id="risk"><span class="muted small">เก็บข้อมูลอย่างน้อย 2 เกียร์ก่อน</span></div>
            </div>
          </div>
        </div>
      </section>

      <!-- ===================== TPMS CONNECT ===================== -->
      <section class="page" id="p-connect" aria-labelledby="t-connect">
        <div class="two">
          <div class="card">
            <div class="hd"><div><h2>TIRE STATUS</h2><h3>สถานะล้อทั้ง 4</h3></div><span class="pill off" id="modePill">—</span></div>
            <div class="t2x2" id="tires"></div>
          </div>
          <div class="col">
            <div class="card">
              <div class="hd"><div><h2>OPERATION MODE</h2><h3>โหมดจำลอง หรือ เซนเซอร์จริง</h3></div></div>
              <div class="row"><div class="seg" id="modeSeg"><button data-v="1">DEMO จำลอง</button><button data-v="0">REAL เซนเซอร์จริง</button></div></div>
              <p class="muted small" style="margin:10px 0 0">เปลี่ยนโหมดแล้วบอร์ดจะรีสตาร์ทอัตโนมัติ ค่าเกียร์ที่เรียนรู้ไม่หาย</p>
            </div>
            <div class="card">
              <div class="hd"><div><h2>SENSOR PAIRING</h2><h3>จับคู่เซนเซอร์ทีละล้อ</h3></div></div>
              <div class="wrow" id="pairRow"></div>
              <p class="note" style="margin:10px 0" id="pairNote"></p>
              <div class="row">
                <button class="btn pri" id="pairStart">เริ่มจับคู่</button>
                <button class="btn" id="pairSkip">ข้ามล้อนี้</button>
                <button class="btn dng" id="pairCancel">ยกเลิก</button>
              </div>
            </div>
          </div>
        </div>
      </section>

      <!-- ===================== TPMS SETTINGS ===================== -->
      <section class="page" id="p-settings" aria-labelledby="t-settings">
        <div class="two">
          <div class="col">
            <div class="card">
              <div class="hd"><div><h2>PRESSURE UNIT</h2><h3>หน่วยความดัน</h3></div></div>
              <div class="seg" id="unitSeg"><button data-v="0">PSI</button><button data-v="1">BAR</button></div>
            </div>
            <div class="card">
              <div class="hd"><div><h2>THRESHOLDS</h2><h3>เกณฑ์แจ้งเตือนลมยาง</h3></div><span class="muted small" id="unitHint"></span></div>
              <div class="fields">
                <div class="field"><label for="fLo">ต่ำ (แดง)</label><input class="inp" id="fLo" type="number" inputmode="decimal" step="any"></div>
                <div class="field"><label for="fWa">เตือน (เหลือง)</label><input class="inp" id="fWa" type="number" inputmode="decimal" step="any"></div>
                <div class="field"><label for="fHi">สูง (แดง)</label><input class="inp" id="fHi" type="number" inputmode="decimal" step="any"></div>
              </div>
              <p class="note warn" id="setErr" style="margin:10px 0 0" hidden></p>
              <div class="row" style="margin-top:12px">
                <button class="btn pri" id="setSave">บันทึกเกณฑ์</button>
                <button class="btn" id="setDef">ค่าเริ่มต้น</button>
              </div>
            </div>
          </div>
          <div class="col">
            <div class="card">
              <div class="hd"><div><h2>PREVIEW</h2><h3>ช่วงสถานะความดัน</h3></div></div>
              <div id="bands" class="small" style="display:grid;gap:8px"></div>
            </div>
            <div class="card">
              <div class="hd"><div><h2>FIXED LIMITS</h2><h3>เกณฑ์คงที่</h3></div></div>
              <dl class="kvt"><dt>อุณหภูมิสูง</dt><dd>&gt; 70 °C</dd><dt>แบตเซนเซอร์ต่ำ</dt><dd>&lt; 20 %</dd><dt>ไม่มีสัญญาณ</dt><dd>เกิน 5 นาที</dd></dl>
            </div>
          </div>
        </div>
      </section>

      <!-- ===================== SYSTEM ===================== -->
      <section class="page" id="p-system" aria-labelledby="t-system">
        <div class="two">
          <div class="col">
            <div class="card">
              <div class="hd"><div><h2>WIFI ACCESS POINT</h2><h3>การเชื่อมต่อบอร์ด</h3></div></div>
              <dl class="kvt" id="sysWifi"></dl>
              <div class="row" style="margin-top:12px">
                <button class="btn" id="wifiKeep">ต่อเวลา (+15 นาที)</button>
                <button class="btn dng" id="wifiOff">ปิด WiFi</button>
              </div>
            </div>

            <div class="card">
              <div class="hd"><div><h2>BACKUP &amp; RESTORE</h2><h3>สำรอง / กู้คืนค่าเกียร์</h3></div></div>
              <p class="muted small" style="margin:0 0 10px">นำเข้าไฟล์ <span class="num">geartpms-log.json</span> ที่เคยดาวน์โหลดไว้ เพื่อกู้คืนค่าเกียร์ที่เรียนรู้ทั้ง 7 เกียร์ได้ทันที</p>
              <div class="row">
                <a class="btn pri" href="/api/export.json" download="geartpms-log.json">สำรอง JSON</a>
                <label class="btn" style="cursor:pointer">กู้คืนค่าเกียร์<input type="file" id="impFile" accept=".json" hidden></label>
              </div>
            </div>

            <div class="card">
              <div class="hd"><div><h2>LOCAL WEB OTA</h2><h3>อัปเดตเฟิร์มแวร์ผ่าน WiFi</h3></div></div>
              <p class="muted small" style="margin:0 0 10px">เลือกไฟล์ <span class="num">.bin</span> จาก GitHub Releases หรือ Arduino IDE (ไม่ต้องต่อเน็ต ค่าเกียร์ไม่หาย)</p>
              <div class="row">
                <input type="file" id="otaFile" accept=".bin" style="font-size:12.5px;max-width:100%">
                <button class="btn pri" id="btnOta">อัปเดตเฟิร์มแวร์</button>
              </div>
              <div id="otaBox" hidden style="margin-top:10px">
                <div class="prog"><i id="otaBar"></i></div>
                <div class="small muted num" id="otaTxt">กำลังอัปโหลด…</div>
              </div>
            </div>
          </div>

          <div class="col">
            <div class="card">
              <div class="hd"><div><h2>ESP32 STATUS</h2><h3>สถานะบอร์ด</h3></div></div>
              <dl class="kvt" id="sysInfo"></dl>
            </div>
            <div class="card">
              <div class="hd"><div><h2>DIAGNOSTICS</h2><h3>ประวัติบูต &amp; อาการค้าง</h3></div></div>
              <dl class="kvt" id="sysDiag"></dl>
              <div class="tbl" style="margin-top:10px"><table id="bootTbl"></table></div>
              <div class="row" style="margin-top:12px">
                <a class="btn sm" href="/api/stats.csv" download="geartpms-gearstats.csv">สถิติเกียร์ CSV</a>
                <a class="btn sm" href="/api/events.csv" download="geartpms-events.csv">เปลี่ยนเกียร์ CSV</a>
                <button class="btn sm dng" id="logClear">ล้าง log</button>
              </div>
            </div>
            <div class="card">
              <div class="hd"><div><h2>SYSTEM EVENTS</h2><h3>ประวัติ WiFi / ค้าง / มาร์กเกียร์ผิด</h3></div><span class="pill off" id="sysEvCnt">0</span></div>
              <div class="tbl"><table id="sysEvTbl"></table></div>
            </div>
          </div>
        </div>
      </section>
    </main>
  </div>
</div>
<div class="toast" id="toast" hidden></div>

<script>
(function(){
'use strict';
const SIM = location.protocol !== 'http:' && location.protocol !== 'https:';
const GN = ['N','1','2','3','4','5','R'];
const GCOL = ['#22e564','#ffb400','#ffb400','#ffb400','#ffb400','#ffb400','#00e0ff'];
const POS = [[130,105],[52,44],[52,166],[130,44],[130,166],[208,44],[208,166]];
const PATHS = ['','M130 105H52V44','M130 105H52V166','M130 105V44','M130 105V166','M130 105H208V44','M130 105H208V166'];
const WHEEL = [['FL','หน้าซ้าย'],['FR','หน้าขวา'],['RL','หลังซ้าย'],['RR','หลังขวา']];
const ST = [['ไม่มีสัญญาณ','off'],['ปกติ','ok'],['ควรตรวจ','warn'],['ลมอ่อน','bad'],['ลมสูง','bad'],['ร้อนจัด','bad'],['แบตต่ำ','warn'],['เตือน','bad']];
const DEF = {lo:200, wa:220, hi:320};
const PAGES = ['live','gear','connect','settings','system'];
const $ = id => document.getElementById(id);
const el = (t,c,h) => { const e=document.createElement(t); if(c) e.className=c; if(h!=null) e.innerHTML=h; return e; };

let S=null, selIdx=0, hist=[], failCount=0, clearArmed=false, gClrArmed=false, logClrArmed=false;
let G=null, R={}, durSel=10, lastSeq=null, lastRc='', D=null, lastDiag=0, curPage='live';
let settingsDirty=false, lastLive=null, wakeLock=null, dimLvl=0, beepOn=false, audioCtx=null, lastAlertMs=0;

/* ---------------- Simulator (offline preview) ---------------- */
const sim = {
  base:[[1240,1271,1250],[1480,1180,990],[1500,1190,1520],[1330,1480,1260],[1360,1500,1520],null,null],
  v:[null,null,null,null,null,null,null], runs:[[],[],[],[],[],[],[]],
  lever:0, h:[1240,1271,1250], lrn:true, bar:false, demo:true, pair:-1, t0:Date.now(),
  tp:{lo:200,wa:220,hi:320}, cap:null, seq:0, lastOk:true, lastIdx:0,
  tires:[{k:235,c:31,b:90},{k:210,c:32,b:65},{k:232,c:33,b:40},{k:190,c:34,b:15}],
  macs:['a1:b2:c3:d4:e5:01','a1:b2:c3:d4:e5:02','',''],
  init(){
    const cnt=[6,5,4,5,5,0,0];
    this.base.forEach((b,i)=>{ if(!b) return;
      for(let r=0;r<cnt[i];r++){ const m=b.map(x=>Math.round(x+(Math.random()*14-7)));
        this.runs[i].push(m.concat(m.map(x=>x-Math.round(5+Math.random()*8)),m.map(x=>x+Math.round(5+Math.random()*8)))); }
      this.recalc(i); });
  },
  med(a){ const b=a.slice().sort((x,y)=>x-y), n=b.length; return n%2?b[(n-1)/2]:Math.round((b[n/2-1]+b[n/2])/2); },
  recalc(i){ const r=this.runs[i]; this.v[i]=r.length?[0,1,2].map(k=>this.med(r.map(x=>x[k]))):null; },
  tick(){ const t=this.v[this.lever]||this.v[0]; this.h=this.h.map((x,i)=>Math.round(x+(t[i]-x)*.4+(Math.random()*10-5))); },
  capStep(){
    const c=this.cap; if(!c) return;
    c.n++; this.h.forEach((x,k)=>{ c.sum[k]+=x; c.lo[k]=Math.min(c.lo[k],x); c.hi[k]=Math.max(c.hi[k],x); });
    if(Date.now()-c.t0>=c.d){ const m=c.sum.map(x=>Math.round(x/c.n));
      if(this.runs[c.i].length>=10) this.runs[c.i].shift();
      this.runs[c.i].push(m.concat(c.lo,c.hi)); this.recalc(c.i); this.lastIdx=c.i; this.lastOk=true; this.seq++; this.cap=null; }
  },
  state(){
    this.tick(); this.capStep();
    let mask=0; this.v.forEach((x,i)=>{ if(x) mask|=1<<i; });
    const c=this.cap;
    return { h:this.h, g:this.curGear(), m:mask, v:this.v.map(x=>x||[0,0,0]), lrn:this.lrn, rc:this.runs.map(r=>r.length),
      ln:{on:c?1:0,i:c?c.i:0,t:c?Date.now()-c.t0:0,d:c?c.d:10000,n:c?c.n:0,seq:this.seq,ok:this.lastOk?1:0,li:this.lastIdx,lo:c?c.lo:[0,0,0],hi:c?c.hi:[0,0,0]},
      tp:{demo:this.demo,bar:this.bar,lo:this.tp.lo,wa:this.tp.wa,hi:this.tp.hi,pair:this.pair,
          tires:this.tires.map((x,i)=>({k:+(x.k+Math.random()*2-1).toFixed(1),c:x.c,b:x.b,s:this.status(x),m:this.macs[i],a:3}))},
      sys:{ssid:'GearTPMS',pw:'12345678',ip:'192.168.50.1',cl:1,off:842,heap:124000,up:Math.round((Date.now()-this.t0)/1000),ver:'v2.0-ota',rs:'POWERON',bs:5,lm:28,st:0,mh:108000,vv:[0,0,0]} };
  },
  get(path){
    if(path==='/api/gears') return {g:this.runs.map((r,i)=>{ const c=this.v[i]||[0,0,0];
      return {n:r.length,c:c,mn:[0,1,2].map(k=>r.length?Math.min(...r.map(x=>x[3+k])):c[k]),mx:[0,1,2].map(k=>r.length?Math.max(...r.map(x=>x[6+k])):c[k])}; })};
    if(path==='/api/diag'){ const p=(n,up,mh,lm,st)=>({seq:n,e0:0,up:up,heap:mh+9000,mh:mh,lm:lm,st:st,v:[0,0,0],g:2,w:1});
      return {boot:{seq:5,rs:'POWERON',e0:0},now:p(5,600,108000,28,0),boots:[{seq:5,rs:'POWERON',p:p(4,3200,110000,45,0)}],ne:12,ns:2,sysLog:[{s:5,t:10,e:0,ty:1,g:0,a:100,w:1,c:0,h:[1240,1271,1250]},{s:5,t:45,e:0,ty:6,g:4,a:-1,w:1,c:88,h:[1351,1397,1538]}]}; }
    const m=path.match(/runs\?i=(\d)/); if(m) return {i:+m[1],r:this.runs[+m[1]]};
    return {};
  },
  curGear(){ let best=-1,bd=1e9; this.v.forEach((x,i)=>{ if(!x) return; const d=Math.hypot(x[0]-this.h[0],x[1]-this.h[1],x[2]-this.h[2]); if(d<bd){bd=d;best=i;} }); return bd<250?(best===6?-1:best):null; },
  status(x){ if(x.k>this.tp.hi) return 4; if(x.k<this.tp.lo) return 3; if(x.c>70) return 5; if(x.b<20) return 6; if(x.k<this.tp.wa) return 2; return 1; },
  async post(path,p){
    if(path==='/api/learn'){ if(this.cap) return {ok:false,err:'busy'}; this.cap={i:+p.i,d:(+p.s||10)*1000,t0:Date.now(),n:0,sum:[0,0,0],lo:[9999,9999,9999],hi:[-1,-1,-1]}; return {ok:true}; }
    if(path==='/api/learncancel'){ this.cap=null; return {ok:true}; }
    if(path==='/api/rundel'){ this.runs[+p.i].splice(+p.r,1); this.recalc(+p.i); return {ok:true}; }
    if(path==='/api/gearclear'){ this.runs[+p.i]=[]; this.recalc(+p.i); return {ok:true}; }
    if(path==='/api/clear'){ this.runs=[[],[],[],[],[],[],[]]; this.v=[null,null,null,null,null,null,null]; return {ok:true}; }
    if(path==='/api/lock'){ this.lrn=p.on==='1'; return {ok:true}; }
    if(path==='/api/unit'){ this.bar=p.bar==='1'; return {ok:true}; }
    if(path==='/api/mode'){ this.demo=p.demo==='1'; return {ok:true,restart:true}; }
    if(path==='/api/tpms'){ this.tp={lo:+p.lo,wa:+p.wa,hi:+p.hi}; return {ok:true}; }
    if(path==='/api/pair'){ if(p.a==='start'){ if(this.demo) return {ok:false,err:'demo'}; this.pair=0; } else if(p.a==='skip'){ this.pair=this.pair>=3?-1:this.pair+1; } else this.pair=-1; return {ok:true}; }
    return {ok:true};
  }
};
sim.init();

/* ---------------- Fetch with Timeout ---------------- */
async function fetchT(url, opts, ms){
  const ctrl = typeof AbortController!=='undefined' ? new AbortController() : null;
  const tm = ctrl ? setTimeout(()=>ctrl.abort(), ms||2500) : 0;
  try{
    const r = await fetch(url, Object.assign({cache:'no-store'}, opts||{}, ctrl?{signal:ctrl.signal}:{}));
    if(!r.ok) throw new Error(r.status);
    return await r.json();
  } finally { if(tm) clearTimeout(tm); }
}
const getState = () => SIM ? Promise.resolve(sim.state()) : fetchT('/api/state', null, 3500);
const getJson  = p => SIM ? Promise.resolve(sim.get(p)) : fetchT(p, null, 3500);
const post     = (p,d) => SIM ? sim.post(p,d||{}) : fetchT(p, {method:'POST', body:new URLSearchParams(d||{})}, 4000);
function toast(msg){ const t=$('toast'); t.textContent=msg; t.hidden=false; clearTimeout(toast.k); toast.k=setTimeout(()=>{t.hidden=true;},2600); }

/* ---------------- Helpers ---------------- */
const learned = i => !!(S && (S.m>>i)&1);
const dist = (a,b) => Math.hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]);
const toUnit = k => S.tp.bar ? k/100 : k*0.145038;
const fromUnit = v => S.tp.bar ? v*100 : v/0.145038;
const fmtU = k => S.tp.bar ? (k/100).toFixed(2) : (k*0.145038).toFixed(1);
const uName = () => S.tp.bar ? 'bar' : 'psi';
const gIdx = g => g===-1 ? 6 : g;
function hexA(h,a){ const n=parseInt(h.slice(1),16); return 'rgba('+(n>>16)+','+((n>>8)&255)+','+(n&255)+','+a+')'; }
function fmtT(sec){ sec=Math.max(0,Math.round(sec)); const m=Math.floor(sec/60), s=sec%60; return m+' นาที '+String(s).padStart(2,'0')+' วิ'; }
function beep(freq, ms){
  if(!beepOn) return;
  try{
    if(!audioCtx) audioCtx = new (window.AudioContext||window.webkitAudioContext)();
    const o=audioCtx.createOscillator(), g=audioCtx.createGain();
    o.type='sine'; o.frequency.value=freq||880; g.gain.value=0.12;
    o.connect(g); g.connect(audioCtx.destination); o.start();
    g.gain.exponentialRampToValueAtTime(0.001, audioCtx.currentTime+(ms||120)/1000);
    o.stop(audioCtx.currentTime+(ms||120)/1000);
  }catch(e){}
}
function nearestOther(v,idx){
  let best=-1,bd=1e9;
  v.forEach((x,i)=>{ if(!x||i===idx||!v[idx]) return; const d=Math.hypot(x[0]-v[idx][0],x[1]-v[idx][1],x[2]-v[idx][2]); if(d<bd){bd=d;best=i;} });
  return best<0?null:{i:best,d:Math.round(bd)};
}
function leverPos(){
  let sx=0,sy=0,sw=0;
  for(let i=0;i<7;i++){ if(!learned(i)) continue;
    const d=dist(S.h,S.v[i]); const w=1/(d*d+400); sx+=POS[i][0]*w; sy+=POS[i][1]*w; sw+=w; }
  return sw?[sx/sw,sy/sw]:null;
}

/* ---------------- Build Static DOM ---------------- */
function makeGateNodes(id, onPick){
  const g=$(id);
  GN.forEach((n,i)=>{
    const [x,y]=POS[i];
    const nd=document.createElementNS('http://www.w3.org/2000/svg','g');
    nd.setAttribute('class','hnd'); nd.style.color=GCOL[i]; nd.dataset.i=i;
    if(onPick){ nd.setAttribute('tabindex','0'); nd.setAttribute('role','button'); nd.setAttribute('aria-label','เกียร์ '+n); }
    nd.innerHTML='<circle class="rsel" cx="'+x+'" cy="'+y+'" r="24"/><circle class="disc" cx="'+x+'" cy="'+y+'" r="19" style="stroke:'+GCOL[i]+'"/><text x="'+x+'" y="'+y+'" fill="'+GCOL[i]+'">'+n+'</text>';
    if(onPick){
      nd.addEventListener('click',()=>onPick(i));
      nd.addEventListener('keydown',e=>{ if(e.key==='Enter'||e.key===' '){e.preventDefault();onPick(i);} });
    }
    g.appendChild(nd);
  });
}
function buildAll(){
  makeGateNodes('nodes', selectGear);
  makeGateNodes('lvNodes', null);
  const L=$('lvLadder');
  GN.forEach((n,i)=>{ const sp=el('span',null,n); sp.id='ld'+i; L.appendChild(sp); });
  const lt=$('lvTires'); WHEEL.forEach((_,i)=>{ const d=el('div','tcard'); d.id='lt'+i; lt.appendChild(d); });
  const h=$('hall');
  ['H0|บน','H1|กลาง','H2|ล่าง'].forEach((s,i)=>{
    const [a,b]=s.split('|');
    h.appendChild(el('div','hrow','<div class="lb">'+a+'<small>'+b+'</small></div><div><div class="meter"><div class="fill" id="hf'+i+'"></div><div class="tick" id="ht'+i+'"></div></div><div class="scale"><span id="hl'+i+'"></span><span id="hh'+i+'"></span></div></div><div class="hval num" id="hv'+i+'">—</div>'));
  });
  const tb=$('tbl').querySelector('tbody');
  GN.forEach((n,i)=>{
    const tr=el('tr','click','<td><b style="color:'+GCOL[i]+'">'+n+'</b></td><td></td><td></td><td></td><td></td><td></td><td></td>');
    tr.id='tr'+i; tr.addEventListener('click',()=>selectGear(i)); tb.appendChild(tr);
  });
  if(SIM){
    $('simbar').hidden=false;
    const row=$('simPos');
    GN.forEach((n,i)=>{ const b=el('button','btn sm',n); b.addEventListener('click',()=>{ sim.lever=i; refresh(); }); row.appendChild(b); });
  }
}

/* ---------------- Render: Header + Active Page Only ---------------- */
function renderHeader(){
  const cur=(S.g==null)?-2:gIdx(S.g);
  const hg=$('hdrGear');
  if(cur>=0){
    hg.textContent='GEAR '+GN[cur]; hg.style.color=GCOL[cur];
    hg.style.borderColor=hexA(GCOL[cur],.45); hg.style.background=hexA(GCOL[cur],.12);
  } else {
    hg.textContent='GEAR —'; hg.style.color=''; hg.style.borderColor=''; hg.style.background='';
  }
  const warn=$('wifiWarn');
  if(!SIM && S.sys.off>0 && S.sys.off<=120){
    warn.hidden=false; $('wifiWarnSec').textContent=fmtT(S.sys.off);
  } else warn.hidden=true;
}

function renderLive(){
  const cur=(S.g==null)?-2:gIdx(S.g);
  const live=$('live');
  live.classList.toggle('lost', !SIM && failCount>=5);
  const col=cur>=0?GCOL[cur]:'#8892a4';
  live.style.setProperty('--gc',col); live.style.setProperty('--gcs',hexA(col,.22));
  $('lvGlow').setAttribute('d', cur>=0?PATHS[cur]:'');
  $('lvGlow').style.stroke=col; $('lvGlow').style.color=col;
  $('lvNodes').querySelectorAll('.hnd').forEach(nd=>{
    const i=+nd.dataset.i;
    nd.classList.toggle('cur', i===cur);
    nd.classList.toggle('un', !learned(i));
  });
  GN.forEach((_,i)=>{ const ld=$('ld'+i); ld.classList.toggle('on',i===cur); ld.style.background=i===cur?GCOL[i]:''; });
  const lp=leverPos(), kn=$('lvKnob'); kn.hidden=!lp;
  if(lp) kn.style.transform='translate('+lp[0].toFixed(1)+'px,'+lp[1].toFixed(1)+'px)';
  const num=$('lvNum'); num.textContent=cur===-2?'–':GN[cur];
  if(lastLive!==null && lastLive!==cur){
    num.classList.remove('flash'); void num.offsetWidth; num.classList.add('flash');
    if(cur===6) beep(920, 140);
  }
  lastLive=cur;
  $('lvState').textContent = cur===-2?'ไม่ทราบตำแหน่ง':cur===0?'เกียร์ว่าง':cur===6?'เกียร์ถอย':'เกียร์ '+GN[cur];
  let anyBad=false;
  S.tp.tires.forEach((t,i)=>{
    const st=ST[t.s]||ST[0], d=$('lt'+i);
    if(st[1]==='bad') anyBad=true;
    d.className='tcard '+(st[1]==='off'?'':st[1]);
    d.innerHTML='<div class="tcard-hd"><span>'+WHEEL[i][0]+' · '+WHEEL[i][1]+'</span><span style="color:'+(st[1]==='ok'?'var(--green)':st[1]==='warn'?'var(--warn)':st[1]==='bad'?'var(--red)':'var(--mute)')+'">'+st[0]+'</span></div>'+
      '<div class="tcard-p">'+(t.k==null?'—':fmtU(t.k)+'<small>'+uName()+'</small>')+'</div>'+
      '<div class="tcard-m"><span>'+(t.k==null||t.c==null?'—':t.c.toFixed(0)+'°C')+'</span><span>'+(t.b<0?'แบต —':'แบต '+t.b+'%')+'</span></div>';
  });
  if(anyBad && Date.now()-lastAlertMs>8000){ lastAlertMs=Date.now(); beep(620, 180); }
  $('lvHall').textContent='H0 '+S.h[0]+' · H1 '+S.h[1]+' · H2 '+S.h[2];
}

function selectGear(i){ selIdx=i; $('lrnRes').hidden=true; gClrArmed=false; if(S) renderGear(); loadRuns(i); }

function renderGear(){
  const cur=(S.g==null)?-2:gIdx(S.g);
  const col=cur>=0?GCOL[cur]:'#8892a4';
  $('gGlow').setAttribute('d', cur>=0?PATHS[cur]:'');
  $('gGlow').style.stroke=col; $('gGlow').style.color=col;
  $('nodes').querySelectorAll('.hnd').forEach(nd=>{
    const i=+nd.dataset.i;
    nd.classList.toggle('un', !learned(i));
    nd.classList.toggle('cur', i===cur);
    nd.classList.toggle('sel', i===selIdx);
  });
  const lp=leverPos(), kn=$('knob'); kn.hidden=!lp;
  if(lp) kn.style.transform='translate('+lp[0].toFixed(1)+'px,'+lp[1].toFixed(1)+'px)';
  const cp=$('curPill'); cp.textContent=cur===-2?'ตอนนี้ ไม่ทราบ':'ตอนนี้ เกียร์ '+GN[cur]; cp.className='pill '+(cur===-2?'off':'info');

  // Hall bars
  for(let k=0;k<3;k++){
    const c=[S.h[k]]; for(let i=0;i<7;i++) if(learned(i)) c.push(S.v[i][k]);
    let lo=Math.min(...c)-80, hi=Math.max(...c)+80;
    if(hi-lo<300){ const m=(hi+lo)/2; lo=m-150; hi=m+150; }
    lo=Math.max(0,Math.floor(lo/10)*10); hi=Math.min(4095,Math.ceil(hi/10)*10);
    const pct=v=>Math.max(0,Math.min(100,(v-lo)/(hi-lo)*100));
    $('hf'+k).style.width=pct(S.h[k])+'%'; $('hv'+k).textContent=S.h[k];
    $('hl'+k).textContent=lo; $('hh'+k).textContent=hi;
    const tk=$('ht'+k);
    if(learned(selIdx)){ tk.style.display='block'; tk.style.left=pct(S.v[selIdx][k])+'%'; } else tk.style.display='none';
  }

  // Steadiness
  hist.push(S.h.slice()); if(hist.length>10) hist.shift();
  let sp=0; if(hist.length>=5){ for(let k=0;k<3;k++){ const a=hist.map(x=>x[k]); sp=Math.max(sp,Math.max(...a)-Math.min(...a)); } }
  const st=$('steady');
  if(hist.length<5){ st.textContent='กำลังวัด'; st.className='pill off'; $('steadyTxt').textContent=''; }
  else if(sp<=12){ st.textContent='นิ่ง ±'+Math.ceil(sp/2); st.className='pill ok'; $('steadyTxt').textContent='สัญญาณนิ่ง พร้อมกดเก็บค่า'; }
  else { st.textContent='แกว่ง '+sp; st.className='pill warn'; $('steadyTxt').textContent='จับคันเกียร์ให้นิ่งก่อนกดเก็บ'; }

  // Quick Learn bar (right under H-pattern!)
  const sc=GCOL[selIdx], L=learned(selIdx), nr=S.rc[selIdx], ln=S.ln, capOn=ln.on===1;
  const sb=$('selBig'); sb.textContent=GN[selIdx]; sb.style.color=sc; sb.style.borderColor=hexA(sc,.45); sb.style.background=hexA(sc,.14);
  $('selTitle').textContent='เกียร์ '+GN[selIdx];
  const ss=$('selState'); ss.textContent=L?(nr?nr+'/10 รอบ':'เรียนรู้แล้ว'):'ยังไม่เรียนรู้'; ss.className='pill '+(L?'ok':'bad');
  $('qlHall').textContent='สด: '+S.h.join(' · ')+'  |  เก็บไว้: '+(L?S.v[selIdx].join(' · '):'—');
  document.querySelectorAll('#durSeg button').forEach(b=>b.setAttribute('aria-pressed',String(+b.dataset.v===durSel)));
  $('btnLearn').disabled=!S.lrn||capOn;
  $('btnLearn').textContent=(nr>0?'เก็บเกียร์ '+GN[selIdx]+' เพิ่ม':'เก็บเกียร์ '+GN[selIdx]+' รอบแรก')+' · '+durSel+' วิ';
  const lp2=$('lockPill'); lp2.textContent=S.lrn?'เปิดเรียนรู้':'ล็อกอยู่'; lp2.className='pill '+(S.lrn?'warn':'ok');
  $('btnLock').textContent=S.lrn?'ล็อก':'ปลดล็อก';
  $('capBox').hidden=!capOn;
  if(capOn){
    const left=Math.max(0,Math.ceil((ln.d-ln.t)/1000));
    $('capTitle').textContent='กำลังเก็บเกียร์ '+GN[ln.i]+' · เหลือ '+left+' วิ';
    $('capBar').style.width=Math.min(100,ln.t/ln.d*100)+'%';
    $('capLive').textContent='ตัวอย่าง '+ln.n+' · H0 '+ln.lo[0]+'–'+ln.hi[0]+' · H1 '+ln.lo[1]+'–'+ln.hi[1]+' · H2 '+ln.lo[2]+'–'+ln.hi[2];
  }
  $('btnClear').disabled=!S.lrn||!S.m||capOn;
  $('btnGearClear').disabled=!S.lrn||capOn||(!nr&&!L);
  $('clearHint').textContent=!S.lrn?'ปลดล็อกก่อนจึงลบได้':'';
  if(!clearArmed) $('btnClear').textContent='ลบค่าทั้งหมด';

  // Learned table
  let n=0;
  for(let i=0;i<7;i++){
    const tr=$('tr'+i), td=tr.children, rc=S.rc[i];
    tr.classList.toggle('cur',i===cur); tr.classList.toggle('pick',i===selIdx);
    td[1].innerHTML=rc?'<span class="pill '+(rc<5?'warn':'ok')+'">'+rc+'</span>':'—';
    if(!learned(i)){ td[2].textContent=td[3].textContent=td[4].textContent=td[5].textContent='—'; td[6].innerHTML='<span class="pill bad">ว่าง</span>'; continue; }
    n++; td[2].textContent=S.v[i][0]; td[3].textContent=S.v[i][1]; td[4].textContent=S.v[i][2];
    const d=Math.round(dist(S.h,S.v[i]));
    td[5].innerHTML=d+'<span class="dbar"><i style="width:'+Math.min(100,d/3)+'%"></i></span>';
    const o=nearestOther(S.v.map((x,k)=>learned(k)?x:null),i);
    if(!o) td[6].textContent='—';
    else { const c=o.d<30?'bad':o.d<60?'warn':'ok'; td[6].innerHTML='<span class="pill '+c+'">'+o.d+'→'+GN[o.i]+'</span>'; }
  }
  $('cnt').textContent=n+'/7'; $('cnt').className='pill '+(n===7?'ok':'warn');
}

async function loadGears(){ try{ G=(await getJson('/api/gears')).g; }catch(e){} renderRisk(); }
async function loadRuns(i){ try{ R[i]=(await getJson('/api/runs?i='+i)).r; }catch(e){} renderRuns(); }
function renderRuns(){
  if(!S) return;
  const i=selIdx, rr=R[i]||[], n=S.rc[i];
  $('runsTitle').textContent='ข้อมูลที่เก็บไว้ · เกียร์ '+GN[i];
  const pl=$('runsPill'); pl.textContent=n+'/10 รอบ'; pl.className='pill '+(n===0?'off':n<5?'warn':'ok');
  const sum=$('runsSum');
  if(n>0 && rr.length===n){
    const sp=[0,1,2].map(k=>{ const a=rr.map(x=>x[k]); return Math.max(...a)-Math.min(...a); });
    sum.innerHTML='ค่ากลาง <b class="num">'+S.v[i].join(' · ')+'</b> <span class="muted">(ต่างระหว่างรอบ '+sp.join('/')+')</span>';
  } else if(n===0 && learned(i)) sum.innerHTML='ค่าเดิม <b class="num">'+S.v[i].join(' · ')+'</b> (เก็บรอบใหม่เพื่อใช้ค่ากลางหลายรอบ)';
  else sum.innerHTML='<span class="muted">ยังไม่มีข้อมูลเกียร์นี้</span>';
  const tb=$('runsTbl').querySelector('tbody'); tb.innerHTML='';
  if(rr.length===n) rr.forEach((x,k)=>{
    tb.appendChild(el('tr',null,'<td>'+(k+1)+'</td><td>'+x[0]+'</td><td>'+x[1]+'</td><td>'+x[2]+'</td><td>'+(x[6]-x[3])+'/'+(x[7]-x[4])+'/'+(x[8]-x[5])+'</td><td><button class="xbtn" data-r="'+k+'"'+(S.lrn?'':' disabled')+'>ลบ</button></td>'));
  });
  $('runsNote').textContent=n===0?'':n<5?'แนะนำเก็บอย่างน้อย 5 รอบ':n>=10?'เต็ม 10 รอบแล้ว เก็บเพิ่มจะทับรอบเก่าสุด':'ข้อมูลเพียงพอแล้ว';
  if(!gClrArmed) $('btnGearClear').textContent='ลบข้อมูลของเกียร์นี้';
}
function renderRisk(){
  const box=$('risk'); if(!S||!G) return;
  const ids=[]; for(let i=0;i<7;i++) if(learned(i)) ids.push(i);
  if(ids.length<2){ box.innerHTML='<span class="muted small">เก็บข้อมูลอย่างน้อย 2 เกียร์ก่อน</span>'; return; }
  const pairs=[];
  for(let x=0;x<ids.length;x++) for(let y=x+1;y<ids.length;y++){
    const a=G[ids[x]], b=G[ids[y]]; let best=-1e9, bk=0;
    for(let k=0;k<3;k++){ const gap=Math.max(b.mn[k]-a.mx[k], a.mn[k]-b.mx[k]); if(gap>best){best=gap;bk=k;} }
    pairs.push({a:ids[x],b:ids[y],gap:best,k:bk,few:(a.n<3||b.n<3)});
  }
  pairs.sort((p,q)=>p.gap-q.gap); box.innerHTML='';
  pairs.slice(0,6).forEach(p=>{
    const c=p.gap>=40?'ok':p.gap>=0?'warn':'bad', t=p.gap>=40?'แยกได้':p.gap>=0?'แคบ':'ซ้อนกัน';
    const txt=p.gap>=0?'แยกด้วย H'+p.k+' ห่าง '+p.gap:'ซ้อนทับทุกฮอลล์ ('+(-p.gap)+' ที่ H'+p.k+')';
    box.appendChild(el('div','rw','<div class="pr"><span style="color:'+GCOL[p.a]+'">'+GN[p.a]+'</span>↔<span style="color:'+GCOL[p.b]+'">'+GN[p.b]+'</span></div><div>'+txt+(p.few?' <span class="muted">(รอบน้อย)</span>':'')+'</div><span class="pill '+c+'">'+t+'</span>'));
  });
}

function renderTpms(){
  const T=S.tp;
  const mp=$('modePill'); mp.textContent=T.demo?'DEMO จำลอง':'REAL จริง'; mp.className='pill '+(T.demo?'warn':'ok');
  document.querySelectorAll('#modeSeg button').forEach(b=>b.setAttribute('aria-pressed',String((b.dataset.v==='1')===T.demo)));
  const box=$('tires');
  if(!box.children.length) WHEEL.forEach(()=>box.appendChild(el('div','tcard')));
  T.tires.forEach((t,i)=>{
    const [code,name]=WHEEL[i], st=ST[t.s]||ST[0], d=box.children[i];
    d.className='tcard '+(st[1]==='off'?'':st[1]);
    d.innerHTML='<div class="tcard-hd"><span>'+code+' · '+name+'</span><span class="pill '+st[1]+'">'+st[0]+'</span></div>'+
      '<div class="tcard-p">'+(t.k==null?'—':fmtU(t.k)+'<small>'+uName()+'</small>')+'</div>'+
      '<div class="tcard-m"><span>'+(t.k==null||t.c==null?'—':t.c.toFixed(0)+'°C')+'</span><span>'+(t.b<0?'แบต —':'แบต '+t.b+'%')+'</span></div>'+
      '<div class="tcard-mac">'+(t.m||'ยังไม่จับคู่')+'</div>';
  });
  const pr=$('pairRow'); pr.innerHTML='';
  T.tires.forEach((t,i)=>{
    const c=T.pair===i?'wait':(t.m?'done':'');
    pr.appendChild(el('div','wchip '+c,'<b>'+WHEEL[i][0]+'</b>'+WHEEL[i][1]+'<div class="muted small num">'+(T.pair===i?'รอสัญญาณ…':(t.m?'จับคู่แล้ว':'ว่าง'))+'</div>'));
  });
  const pn=$('pairNote');
  if(T.demo) pn.innerHTML='<b>อยู่ในโหมด DEMO</b> สลับเป็น REAL ด้านบนก่อนจึงจับคู่ได้';
  else if(T.pair>=0) pn.innerHTML='<b>ถือเซนเซอร์ล้อ'+WHEEL[T.pair][1]+'</b> ไว้ใกล้บอร์ด (RSSI &gt; -60)';
  else pn.innerHTML='กด <b>เริ่มจับคู่</b> แล้วทำทีละล้อตามลำดับ (FL → FR → RL → RR)';
  $('pairStart').disabled=T.demo||T.pair>=0; $('pairSkip').disabled=T.pair<0; $('pairCancel').disabled=T.pair<0;
}

function renderSettings(){
  const T=S.tp;
  document.querySelectorAll('#unitSeg button').forEach(b=>b.setAttribute('aria-pressed',String((b.dataset.v==='1')===T.bar)));
  $('unitHint').textContent='หน่วย '+uName().toUpperCase();
  const dec=T.bar?2:1;
  const ae=document.activeElement;
  if(!settingsDirty && (!ae || ['fLo','fWa','fHi'].indexOf(ae.id)<0)){
    $('fLo').value=toUnit(T.lo).toFixed(dec); $('fWa').value=toUnit(T.wa).toFixed(dec); $('fHi').value=toUnit(T.hi).toFixed(dec);
    ['fLo','fWa','fHi'].forEach(id=>$(id).step=T.bar?'0.01':'0.1');
  }
  const b=$('bands'); b.innerHTML='';
  const lo=fmtU(T.lo), wa=fmtU(T.wa), hi=fmtU(T.hi), u=uName();
  [['bad','ลมอ่อน','< '+lo+' '+u],['warn','ควรตรวจ',lo+' – '+wa+' '+u],['ok','ปกติ',wa+' – '+hi+' '+u],['bad','ลมสูง','> '+hi+' '+u]]
    .forEach(r=>b.appendChild(el('div','row','<span class="pill '+r[0]+'" style="min-width:80px;justify-content:center">'+r[1]+'</span><span class="num">'+r[2]+'</span>')));
}
const readFields=()=>({lo:fromUnit(parseFloat($('fLo').value)),wa:fromUnit(parseFloat($('fWa').value)),hi:fromUnit(parseFloat($('fHi').value))});
function validate(v){ if([v.lo,v.wa,v.hi].some(x=>!isFinite(x))) return 'กรอกตัวเลขให้ครบทั้ง 3 ช่อง'; if(!(v.lo>0&&v.lo<v.wa&&v.wa<v.hi&&v.hi<1000)) return 'ต้องเรียงจากน้อยไปมาก: ต่ำ < เตือน < สูง'; return ''; }

const RS={POWERON:'ไฟเข้าใหม่ (ปกติ)',EXT:'รีเซ็ตภายนอก',SW:'สั่งรีสตาร์ต',PANIC:'ค้าง/พัง (Panic)',INT_WDT:'ค้าง (WDT)',TASK_WDT:'ค้าง (WDT)',WDT:'ค้าง (WDT)',BROWNOUT:'ไฟตก (Brownout)',DEEPSLEEP:'ตื่นจากหลับ',UNKNOWN:'ไม่ทราบ'};
const rsT=r=>RS[r]||r;
const EVTY={1:'WiFi เปิด',2:'WiFi ปิด',3:'มือถือต่อ',4:'WiFi หลุด',5:'บอร์ดค้าง',6:'มาร์กผิด (ปุ่ม)',7:'มาร์กผิด (เว็บ)',8:'กันเด้ง R'};
const gnmEv=g=>g===-1?'R':(g>=0&&g<=5?GN[g]:'—');
const fmtV=v=>v>0?(v/1000).toFixed(2)+' V':'—';
function renderSys(){
  const s=S.sys;
  const setKv=(box,rows)=>{ box.innerHTML=rows.map(r=>'<dt>'+r[0]+'</dt><dd>'+r[1]+'</dd>').join(''); };
  setKv($('sysWifi'),[['ชื่อ WiFi',s.ssid],['ที่อยู่','http://'+s.ip+' · geartpms.local'],['ผู้เชื่อมต่อ',s.cl+' เครื่อง (หลุดสะสม '+(s.wd||0)+' ครั้ง)'],['ปิดอัตโนมัติใน',fmtT(s.off)]]);
  setKv($('sysInfo'),[['เวลาที่เปิดอยู่',fmtT(s.up)],['RAM ว่าง',(s.heap/1024).toFixed(0)+' KB (ต่ำสุด '+(s.mh/1024).toFixed(0)+' KB)'],['เฟิร์มแวร์',s.ver||'—']]);
  setKv($('sysDiag'),[['บูตครั้งนี้เพราะ',rsT(s.rs)],['เปิดเครื่องครั้งที่',s.bs],['ลูปช้าสุด / ช้า>0.5วิ',s.lm+' ms / '+s.st+' ครั้ง'],['แรงดัน 5V',s.vv&&s.vv[0]>0?fmtV(s.vv[0])+' ('+fmtV(s.vv[1])+'–'+fmtV(s.vv[2])+')':'ไม่ได้ต่อวงจรวัด']]);
  if(D&&D.boots){
    let h='<thead><tr><th>ครั้ง</th><th>สาเหตุ</th><th>รันนาน</th><th>RAM ต่ำ</th><th>ลูปช้า</th></tr></thead><tbody>';
    D.boots.slice().reverse().forEach(b=>{ const p=b.p; h+='<tr><td>'+b.seq+'</td><td>'+rsT(b.rs)+'</td><td>'+fmtT(p.up)+'</td><td>'+(p.mh/1024).toFixed(0)+'K</td><td>'+p.lm+'ms</td></tr>'; });
    $('bootTbl').innerHTML=h+'</tbody>';
  }
  if(D&&D.sysLog){
    $('sysEvCnt').textContent=(D.ns||D.sysLog.length)+' รายการ';
    if(!D.sysLog.length){
      $('sysEvTbl').innerHTML='<tbody><tr><td class="muted" style="text-align:center">ยังไม่มีเหตุการณ์</td></tr></tbody>';
    } else {
      let h='<thead><tr><th>บูต/เวลา</th><th>เหตุการณ์</th><th>เกียร์</th><th>รายละเอียด</th></tr></thead><tbody>';
      D.sysLog.slice().reverse().forEach(e=>{
        const m=Math.floor(e.t/60), sc=String(e.t%60).padStart(2,'0');
        let det='';
        if(e.ty===4) det='reason '+e.c;
        else if(e.ty===5) det=e.c+' ms';
        else if(e.ty===6||e.ty===7) det='H:'+e.h.join('/')+' d:'+e.c+(e.a!==100?' รอง:'+gnmEv(e.a):'');
        else if(e.ty===8) det='H:'+e.h.join('/')+' d:'+e.c;
        else det=e.w?'WiFi ON':'WiFi OFF';
        const hi=(e.ty===6||e.ty===7||e.ty===4||e.ty===5)?' style="color:var(--red)"':(e.ty===8?' style="color:var(--amber)"':'');
        h+='<tr><td>#'+e.s+' '+m+':'+sc+'</td><td'+hi+'>'+(EVTY[e.ty]||e.ty)+'</td><td>'+gnmEv(e.g)+'</td><td>'+det+'</td></tr>';
      });
      $('sysEvTbl').innerHTML=h+'</tbody>';
    }
  }
}

function renderActive(){
  if(!S) return;
  try{
    renderHeader();
    if(curPage==='live') renderLive();
    else if(curPage==='gear') renderGear();
    else if(curPage==='connect') renderTpms();
    else if(curPage==='settings') renderSettings();
    else if(curPage==='system') renderSys();
  }catch(e){}
}
async function syncRuns(){
  const rc=S.rc.join(',');
  if(rc!==lastRc){ lastRc=rc; await loadGears(); await loadRuns(selIdx); }
  if(lastSeq===null) lastSeq=S.ln.seq;
  else if(S.ln.seq!==lastSeq){
    lastSeq=S.ln.seq;
    const i=S.ln.li, box=$('lrnRes'); box.hidden=false;
    if(S.ln.ok){ box.className='res'; box.innerHTML='เก็บเกียร์ <b>'+GN[i]+'</b> สำเร็จ (รวม '+S.rc[i]+' รอบ)'; if(i!==selIdx) selectGear(i); }
    else { box.className='res bad'; box.textContent='เก็บไม่สำเร็จ ข้อมูลไม่พอ ลองใหม่'; }
  }
}
function setConn(){
  const c=$('conn'), t=$('connTxt');
  c.className='conn'+(SIM?' sim':(failCount>=5?' bad':''));
  t.textContent=SIM?'โหมดตัวอย่าง':(failCount>=5?'ขาดการเชื่อมต่อ':'เชื่อมต่อแล้ว');
}
async function refresh(){
  try{ S=await getState(); failCount=0; setConn(); renderActive(); await syncRuns(); }
  catch(e){ failCount++; setConn(); if(curPage==='live'&&S) $('live').classList.toggle('lost',!SIM&&failCount>=5); }
}

/* ---------------- Smart Adaptive Polling Loop ---------------- */
let lastKeep=0, timerId=0;
async function loop(){
  if(document.visibilityState!=='hidden'){
    await refresh();
    if(!SIM && curPage==='live' && Date.now()-lastKeep>60000){ lastKeep=Date.now(); post('/api/wifi',{on:'1'}).catch(()=>{}); }
    if(curPage==='system' && Date.now()-lastDiag>10000){ lastDiag=Date.now(); try{ D=await getJson('/api/diag'); if(curPage==='system') renderSys(); }catch(e){} }
  }
  const delay = (curPage==='live') ? 400 : (curPage==='gear' ? 650 : 1200);
  timerId = setTimeout(loop, delay);
}

/* ---------------- Navigation & Events ---------------- */
function showPage(p){
  if(!PAGES.includes(p)) p='live';
  curPage=p;
  PAGES.forEach(k=>{ $('p-'+k).classList.toggle('on',k===p); $('t-'+k).setAttribute('aria-selected',String(k===p)); });
  try{ history.replaceState(null,'','#'+p); }catch(e){}
  try{ window.scrollTo(0,0); }catch(e){}
  if(p!=='live' && document.body.classList.contains('cockpit')) setCockpit(false);
  if(p==='system' && !D) getJson('/api/diag').then(d=>{ D=d; renderSys(); }).catch(()=>{});
  if(S) renderActive();
}
function setCockpit(on){
  document.body.classList.toggle('cockpit',on);
  try{
    if(on){ const r=document.documentElement.requestFullscreen&&document.documentElement.requestFullscreen(); if(r&&r.catch) r.catch(()=>{}); }
    else if(document.fullscreenElement){ const r=document.exitFullscreen(); if(r&&r.catch) r.catch(()=>{}); }
  }catch(e){}
}
async function setWake(on){
  const b=$('lvWake');
  try{
    if(on){ if(!navigator.wakeLock) throw 0; wakeLock=await navigator.wakeLock.request('screen'); wakeLock.addEventListener('release',()=>{ b.setAttribute('aria-pressed','false'); b.textContent='คงจอ'; }); b.setAttribute('aria-pressed','true'); b.textContent='คงจอ: เปิด'; }
    else if(wakeLock){ await wakeLock.release(); wakeLock=null; b.setAttribute('aria-pressed','false'); b.textContent='คงจอ'; }
  }catch(e){ toast('เครื่องนี้ไม่รองรับการคงหน้าจอ'); }
}

function bind(){
  document.querySelectorAll('.tab').forEach(b=>b.addEventListener('click',()=>showPage(b.dataset.p)));
  window.addEventListener('hashchange',()=>showPage(location.hash.slice(1)));
  document.addEventListener('visibilitychange',()=>{
    if(document.visibilityState==='visible'){
      clearTimeout(timerId); loop();
      if(wakeLock===null && $('lvWake').getAttribute('aria-pressed')==='true') setWake(true);
    }
  });
  const doMark=async()=>{
    try{
      const r=await post('/api/mark',{});
      if(r&&r.ok){ toast('มาร์กจุดนี้ลง Log แล้ว!'); beep(660,120); lastDiag=0; }
      else toast('มาร์กไม่สำเร็จ');
    }catch(e){ toast('ติดต่อบอร์ดไม่ได้'); }
  };
  $('lvMark').addEventListener('click',doMark);
  $('btnMark').addEventListener('click',doMark);
  $('lvFull').addEventListener('click',()=>setCockpit(true));
  $('lvExit').addEventListener('click',()=>setCockpit(false));
  $('lvWake').addEventListener('click',()=>setWake(!wakeLock));
  $('lvDim').addEventListener('click',()=>{
    dimLvl=(dimLvl+1)%3;
    const sh=$('shell'); sh.classList.remove('dim-1','dim-2');
    if(dimLvl) sh.classList.add('dim-'+dimLvl);
    $('lvDim').textContent='แสง: '+['100%','60%','30%'][dimLvl];
  });
  $('lvBeep').addEventListener('click',()=>{
    beepOn=!beepOn; $('lvBeep').setAttribute('aria-pressed',String(beepOn));
    $('lvBeep').textContent='เสียง: '+(beepOn?'เปิด':'ปิด');
    if(beepOn) beep(880, 90);
  });
  document.addEventListener('fullscreenchange',()=>{ if(!document.fullscreenElement) document.body.classList.remove('cockpit'); });

  $('btnLearn').addEventListener('click',async()=>{
    if(!S.lrn||S.ln.on) return;
    try{ const r=await post('/api/learn',{i:selIdx,s:durSel}); if(!r.ok) toast(r.err==='busy'?'กำลังเก็บอยู่':'ถูกล็อกอยู่'); else $('lrnRes').hidden=true; }
    catch(e){ toast('ติดต่อบอร์ดไม่ได้'); }
    refresh();
  });
  $('btnCancel').addEventListener('click',async()=>{ await post('/api/learncancel'); toast('ยกเลิกรอบนี้แล้ว'); refresh(); });
  $('durSeg').addEventListener('click',e=>{ const b=e.target.closest('button'); if(!b) return; durSel=+b.dataset.v; if(S) renderGear(); });
  $('runsTbl').addEventListener('click',async e=>{ const b=e.target.closest('.xbtn'); if(!b) return; await post('/api/rundel',{i:selIdx,r:b.dataset.r}); toast('ลบรอบที่ '+(+b.dataset.r+1)+' แล้ว'); refresh(); });
  $('btnGearClear').addEventListener('click',async()=>{
    const b=$('btnGearClear');
    if(!gClrArmed){ gClrArmed=true; b.textContent='กดซ้ำเพื่อยืนยัน'; setTimeout(()=>{ gClrArmed=false; if(S) renderRuns(); },4000); return; }
    gClrArmed=false; await post('/api/gearclear',{i:selIdx}); toast('ลบข้อมูลเกียร์ '+GN[selIdx]+' แล้ว'); refresh();
  });
  $('btnLock').addEventListener('click',async()=>{ await post('/api/lock',{on:S.lrn?'0':'1'}); toast(S.lrn?'ล็อกการเรียนรู้แล้ว':'ปลดล็อกแล้ว'); refresh(); });
  $('btnClear').addEventListener('click',async()=>{
    const b=$('btnClear');
    if(!clearArmed){ clearArmed=true; b.textContent='กดซ้ำเพื่อยืนยัน'; setTimeout(()=>{ clearArmed=false; b.textContent='ลบค่าทั้งหมด'; },4000); return; }
    clearArmed=false; await post('/api/clear'); toast('ลบค่าทั้งหมดแล้ว'); $('lrnRes').hidden=true; refresh();
  });

  $('modeSeg').addEventListener('click',async e=>{
    const b=e.target.closest('button'); if(!b) return;
    const demo=b.dataset.v==='1'; if(demo===S.tp.demo) return;
    await post('/api/mode',{demo:demo?'1':'0'}); toast('กำลังรีสตาร์ทบอร์ด…');
  });
  $('pairStart').addEventListener('click',async()=>{ const r=await post('/api/pair',{a:'start'}); if(!r.ok) toast('จับคู่ไม่ได้ในโหมด DEMO'); refresh(); });
  $('pairSkip').addEventListener('click',async()=>{ await post('/api/pair',{a:'skip'}); refresh(); });
  $('pairCancel').addEventListener('click',async()=>{ await post('/api/pair',{a:'cancel'}); refresh(); });
  $('unitSeg').addEventListener('click',async e=>{ const b=e.target.closest('button'); if(!b) return; settingsDirty=false; await post('/api/unit',{bar:b.dataset.v}); refresh(); });
  ['fLo','fWa','fHi'].forEach(id=>$(id).addEventListener('input',()=>{ settingsDirty=true; const e=validate(readFields()); const n=$('setErr'); n.hidden=!e; n.textContent=e; }));
  $('setSave').addEventListener('click',async()=>{
    const v=readFields(), e=validate(v); const n=$('setErr'); n.hidden=!e; n.textContent=e; if(e) return;
    const r=await post('/api/tpms',{lo:v.lo.toFixed(1),wa:v.wa.toFixed(1),hi:v.hi.toFixed(1)});
    if(r.ok){ settingsDirty=false; toast('บันทึกเกณฑ์แล้ว'); refresh(); } else toast('บอร์ดไม่รับค่า');
  });
  $('setDef').addEventListener('click',()=>{
    const d=S.tp.bar?2:1; $('fLo').value=toUnit(DEF.lo).toFixed(d); $('fWa').value=toUnit(DEF.wa).toFixed(d); $('fHi').value=toUnit(DEF.hi).toFixed(d);
    settingsDirty=true; $('setErr').hidden=true;
  });

  const keepWifi=async()=>{ await post('/api/wifi',{on:'1'}); toast('ต่อเวลา WiFi +15 นาทีแล้ว'); refresh(); };
  $('btnExtendWifi').addEventListener('click', keepWifi);
  $('wifiKeep').addEventListener('click', keepWifi);
  $('wifiOff').addEventListener('click',async()=>{ await post('/api/wifi',{on:'0'}); toast('ปิด WiFi แล้ว'); });
  $('logClear').addEventListener('click',async()=>{
    const b=$('logClear');
    if(!logClrArmed){ logClrArmed=true; b.textContent='กดซ้ำเพื่อยืนยัน'; setTimeout(()=>{ logClrArmed=false; b.textContent='ล้าง log'; },4000); return; }
    logClrArmed=false; b.textContent='ล้าง log'; await post('/api/logclear'); toast('ล้าง log แล้ว'); lastDiag=0;
  });

  // Restore / Import gear calibration JSON
  $('impFile').addEventListener('change',async e=>{
    const f=e.target.files[0]; e.target.value=''; if(!f) return;
    try{
      const data=JSON.parse(await f.text());
      const L=data.learned||data;
      if(!L||typeof L.mask!=='number'||!Array.isArray(L.vec)||L.vec.length!==7) throw 0;
      const flat=L.vec.map(v=>v.join(',')).join(';');
      const r=await post('/api/import',{mask:L.mask, vec:flat});
      if(r.ok){ toast('กู้คืนค่าเกียร์สำเร็จ!'); refresh(); } else toast('กู้คืนไม่สำเร็จ: '+(r.err||''));
    }catch(err){ toast('ไฟล์ JSON ไม่ถูกต้อง'); }
  });

  // Local Web OTA upload
  $('btnOta').addEventListener('click',()=>{
    const f=$('otaFile').files[0];
    if(!f){ toast('เลือกไฟล์ .bin ก่อน'); return; }
    if(!f.name.endsWith('.bin')){ toast('ต้องเป็นไฟล์ .bin เท่านั้น'); return; }
    if(SIM){ toast('OTA ใช้ได้เฉพาะตอนต่อกับบอร์ดจริง'); return; }
    if(!confirm('อัปเดตเฟิร์มแวร์ '+f.name+' ? ห้ามดับไฟระหว่างอัปเดต')) return;
    const box=$('otaBox'), bar=$('otaBar'), txt=$('otaTxt');
    box.hidden=false; $('btnOta').disabled=true;
    const fd=new FormData(); fd.append('firmware', f, f.name);
    const xhr=new XMLHttpRequest();
    xhr.open('POST', '/api/ota', true);
    xhr.upload.onprogress=ev=>{ if(ev.lengthComputable){ const p=Math.round(ev.loaded/ev.total*100); bar.style.width=p+'%'; txt.textContent='กำลังอัปโหลด '+p+'% ('+Math.round(ev.loaded/1024)+' KB)'; } };
    xhr.onload=()=>{
      if(xhr.status===200){ bar.style.width='100%'; txt.textContent='อัปเดตสำเร็จ! บอร์ดกำลังรีสตาร์ท…'; toast('อัปเดตสำเร็จ! กำลังรีสตาร์ท'); }
      else { txt.textContent='อัปเดตไม่สำเร็จ: '+xhr.responseText; $('btnOta').disabled=false; }
    };
    xhr.onerror=()=>{ txt.textContent='การเชื่อมต่อขาดระหว่างอัปโหลด'; $('btnOta').disabled=false; };
    xhr.send(fd);
  });
}

buildAll(); bind();
if(!SIM) post('/api/time',{t:Math.round(Date.now()/1000-new Date().getTimezoneOffset()*60)}).catch(()=>{});
showPage(location.hash.slice(1)||'live');
loop();
})();
</script>
</body></html>)WEBUI";
