#pragma once
#include <pgmspace.h>

const char DASHBOARD_HTML[] PROGMEM = R"rawdash(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>NerdMiner</title>
<style>
/* ── Design tokens ──────────────────────────────────────────────────────────
   Default theme "aurora". Every theme redefines only these tokens. --mt, --tx2
   and the five colours stay above 4.5:1 on --sf over --bg2; --bd2 (control
   outlines) stays above 3:1. --bd and --bd3 are decorative lines. Set --k to
   colour an icon tile, figure or badge. Kept byte-tight: this ships in PROGMEM. */
:root{
  --bg:#05070d;--bg2:#080b12;--bg3:#0d1320;--sf:rgba(15,23,42,.62);--sf2:rgba(34,48,78,.6);
  --bd:rgba(148,163,184,.16);--bd2:#62728e;
  --tx:#f8fafc;--tx2:#a3b1c6;--mt:#8391a8;
  --acc:#22d3ee;--blu:#4d8ff9;--pur:#a07bfa;--grn:#22c55e;--gold:#facc15;--red:#f85a5a;
  --bd3:color-mix(in srgb,var(--acc) 32%,var(--bd));
  --glow:0 0 24px color-mix(in srgb,var(--acc) 18%,transparent);
  --r:14px;--r2:10px;--hdr:72px;--sbw:236px;--sbc:72px;
}
[data-theme="classic"]{
  --bg:#0d0f14;--bg2:#0f1116;--bg3:#151821;--sf:rgba(23,26,35,.88);--sf2:#232735;
  --bd:#262b3a;--bd2:#6b7389;--tx:#e8ecf2;--tx2:#aab4c4;--mt:#8f99ab;
  --acc:#f4d03f;--blu:#60a5fa;--pur:#a78bfa;--grn:#22c55e;--gold:#ff9f43;--red:#fa6b6b;
}
[data-theme="matrix"]{
  --bg:#000600;--bg2:#02120a;--bg3:#041a0e;--sf:rgba(4,30,16,.7);--sf2:#08301b;
  --bd:rgba(0,255,120,.18);--bd2:#38875b;--tx:#d3ffe4;--tx2:#7fd3a2;--mt:#62b385;
  --acc:#00ff85;--blu:#22d3ee;--pur:#7dffb8;--grn:#00ff85;--gold:#c8ff5e;--red:#ff6060;
}
[data-theme="synthwave"]{
  --bg:#0f0524;--bg2:#160831;--bg3:#1f0d45;--sf:rgba(38,14,78,.66);--sf2:#351766;
  --bd:rgba(255,113,206,.2);--bd2:#8f63c4;--tx:#fdf4ff;--tx2:#cdb2ec;--mt:#b093d6;
  --acc:#ff71ce;--blu:#01cdfe;--pur:#c17bff;--grn:#05ffa1;--gold:#fffb96;--red:#ff6b86;
}
[data-theme="nord"]{
  --bg:#20242c;--bg2:#242933;--bg3:#2b313c;--sf:rgba(46,53,66,.75);--sf2:#3b4455;
  --bd:rgba(216,222,233,.15);--bd2:#8c97ac;--tx:#eceff4;--tx2:#c3cad7;--mt:#aeb7c7;
  --acc:#88c0d0;--blu:#9dbbe4;--pur:#d2b1cd;--grn:#a3be8c;--gold:#ebcb8b;--red:#f5adb2;
}

*{box-sizing:border-box;margin:0;padding:0}
body::before{
  content:"";position:fixed;inset:0;pointer-events:none;
  background:radial-gradient(900px 620px at 14% -8%,color-mix(in srgb,var(--pur) 17%,transparent),transparent 62%),
    radial-gradient(800px 560px at 92% 6%,color-mix(in srgb,var(--acc) 14%,transparent),transparent 60%),linear-gradient(180deg,var(--bg2),var(--bg));
}
body{
  background:var(--bg);color:var(--tx);min-height:100vh;
  font:14px/1.5 system-ui,-apple-system,"Segoe UI",Roboto,"Helvetica Neue",Arial,sans-serif;
}
h1{font-size:26px;line-height:1.3;font-weight:700;letter-spacing:-.02em}
h2{font-size:15px;line-height:1.4;font-weight:650}
a{color:var(--acc)}
button,input,select{font:inherit;color:inherit}
:focus-visible{outline:2px solid var(--acc);outline-offset:2px;border-radius:4px}
::-webkit-scrollbar{width:9px;height:9px}
::-webkit-scrollbar-thumb{background:var(--bd2);border-radius:6px}
svg.i{width:18px;height:18px;flex:none;stroke:currentColor;fill:none;stroke-width:1.7;stroke-linecap:round;stroke-linejoin:round}
.sp{flex:1}
.skip{position:fixed;left:8px;top:-60px;z-index:99;padding:10px 14px;border-radius:var(--r2);background:var(--acc);color:var(--bg)}
.skip:focus{top:8px}

/* ── Sidebar ─────────────────────────────────────────────────────────────── */
.sb{
  position:fixed;inset:0 auto 0 0;width:var(--sbw);z-index:40;display:flex;flex-direction:column;
  background:linear-gradient(180deg,var(--bg3),var(--bg2));border-right:1px solid var(--bd);
}
.sb-logo{height:var(--hdr);display:flex;align-items:center;gap:10px;padding:0 18px;font-weight:700;font-size:17px;flex:none;border-bottom:1px solid var(--bd);white-space:nowrap;overflow:hidden}
.mark{width:30px;height:30px;border-radius:9px;flex:none;display:grid;place-items:center;background:linear-gradient(135deg,var(--acc),var(--pur));color:var(--bg);box-shadow:var(--glow)}
.mark svg.i{fill:currentColor;stroke:none}
.sb-nav{flex:1;overflow-y:auto;padding:6px 10px;display:flex;flex-direction:column;gap:3px}
.nav-grp{font-size:11px;font-weight:700;letter-spacing:.12em;text-transform:uppercase;color:var(--mt);padding:14px 10px 5px;white-space:nowrap;overflow:hidden;flex:none}
.nav-item{
  position:relative;display:flex;align-items:center;gap:11px;padding:0 11px;min-height:40px;border-radius:var(--r2);flex:none;
  color:var(--tx2);text-decoration:none;cursor:pointer;white-space:nowrap;overflow:hidden;
  border:1px solid transparent;background:none;width:100%;text-align:left;transition:background .16s,color .16s;
}
.nav-item:hover{background:color-mix(in srgb,var(--acc) 8%,transparent);color:var(--tx)}
.nav-item.active{color:var(--tx);border-color:var(--bd3);background:linear-gradient(90deg,color-mix(in srgb,var(--acc) 17%,transparent),color-mix(in srgb,var(--pur) 9%,transparent))}
.nav-item.active::before{content:"";position:absolute;left:0;top:18%;bottom:18%;width:3px;border-radius:0 3px 3px 0;background:var(--acc);box-shadow:0 0 10px var(--acc)}
.nav-item.active svg.i{color:var(--acc)}
.pip{margin-left:auto;font-size:12px;font-weight:700;padding:0 7px;border-radius:20px;background:color-mix(in srgb,var(--red) 20%,transparent);color:var(--red)}
.pip:empty{display:none}
.hp{display:flex;gap:10px;margin:12px;padding:10px 12px;border:1px solid var(--bd);border-radius:var(--r2);background:var(--sf);flex:none}
.hp-dot{width:9px;height:9px;border-radius:50%;background:var(--mt);color:var(--grn);flex:none;margin-top:6px;animation:pulse 2.2s infinite}
@keyframes pulse{0%{box-shadow:0 0 0 0 color-mix(in srgb,currentColor 55%,transparent)}70%,100%{box-shadow:0 0 0 7px transparent}}
.hp-txt{font-weight:600}
.hp-sub{font-size:12px;line-height:1.4;color:var(--mt)}
@media(min-width:901px){
  body.rail .sb{width:var(--sbc)}
  body.rail .main{margin-left:var(--sbc)}
  body.rail .sb :is(.txt,.lbl,.pip,.hp-t){display:none}
  body.rail .nav-item{padding:0 16px}
  body.rail .nav-grp{color:transparent;height:14px;padding:0}
  body.rail .hp{padding:10px 17px}
  body.rail .sb-logo{padding:0 20px}
  .mob-only{display:none!important}
}

/* ── Shell ───────────────────────────────────────────────────────────────── */
.main{position:relative;z-index:1;margin-left:var(--sbw);min-height:100vh;display:flex;flex-direction:column}
.tb{
  position:sticky;top:0;z-index:30;height:var(--hdr);flex:none;display:flex;align-items:center;gap:10px;
  padding:0 22px;background:color-mix(in srgb,var(--bg2) 84%,transparent);backdrop-filter:blur(14px);border-bottom:1px solid var(--bd);
}
.tb-host{font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.icon-btn{width:36px;height:36px;border-radius:var(--r2);flex:none;display:grid;place-items:center;background:none;border:0;color:var(--tx2);cursor:pointer}
.icon-btn:hover{background:var(--sf2);box-shadow:inset 0 0 0 1px var(--bd);color:var(--tx)}
.badge{
  --k:var(--tx2);display:inline-flex;align-items:center;gap:6px;height:30px;padding:0 12px;border-radius:20px;
  font-size:12px;font-weight:600;white-space:nowrap;color:var(--k);
  border:1px solid color-mix(in srgb,var(--k) 34%,transparent);background:color-mix(in srgb,var(--k) 10%,transparent);
}
.badge svg.i{width:15px;height:15px}
.bdot{width:7px;height:7px;border-radius:50%;background:currentColor;flex:none}
.b-ok{--k:var(--grn)}.b-ok .bdot{animation:pulse 2.2s infinite}.b-vpn{--k:var(--acc)}.b-err{--k:var(--red)}.b-warn{--k:var(--gold)}
.b-ver{font-family:ui-monospace,monospace}

.dd{position:relative}
.dd-menu{
  position:absolute;right:0;top:calc(100% + 8px);min-width:180px;z-index:60;padding:6px;
  background:var(--bg3);border:1px solid var(--bd3);border-radius:var(--r);box-shadow:0 18px 44px rgba(0,0,0,.5);
  visibility:hidden;opacity:0;transition:opacity .12s;
}
.dd.open .dd-menu{visibility:visible;opacity:1}
.dd-i{display:flex;align-items:center;gap:10px;padding:0 10px;min-height:38px;border-radius:var(--r2);color:var(--tx2);cursor:pointer;border:0;background:none;width:100%;text-align:left}
.dd-i:hover{background:color-mix(in srgb,var(--acc) 10%,transparent);color:var(--tx)}
.dd-i .sw{width:14px;height:14px;border-radius:4px;flex:none}
.dd-i .ck{margin-left:auto;color:var(--acc);display:none}
.dd-i.on .ck{display:block}

.ct{padding:22px;flex:1;max-width:1720px;width:100%}
.ph1{display:flex;align-items:baseline;flex-wrap:wrap;gap:2px 14px;margin-bottom:18px}
.ph1 span{color:var(--tx2)}
.view{display:none}.view.on{display:block}
.stale .view .live{opacity:.5}
.ft{display:flex;flex-wrap:wrap;gap:6px 24px;padding:14px 22px;border-top:1px solid var(--bd);color:var(--mt);font-size:12px}
.ft a{color:inherit;margin-left:auto}

/* ── Notices ─────────────────────────────────────────────────────────────── */
.ins-i{display:flex;gap:12px;padding:12px 14px;margin-bottom:12px;border-radius:var(--r2);color:var(--c);
  border:1px solid color-mix(in srgb,var(--c) 32%,transparent);background:linear-gradient(135deg,color-mix(in srgb,var(--c) 15%,transparent),transparent 75%),var(--sf)}
.ins-i svg.i{margin-top:1px}
.nt{flex:1;display:flex;flex-wrap:wrap;gap:10px 16px;align-items:center}.nt>div{flex:1 1 220px}
.ins-t{font-weight:600;color:var(--tx)}
.ins-d{color:var(--tx2);max-width:75ch}

/* ── Cards, rows, figures ────────────────────────────────────────────────── */
.card{
  position:relative;border-radius:var(--r);padding:16px;background:var(--sf);border:1px solid var(--bd);margin-bottom:16px;min-width:0;
  box-shadow:inset 0 1px 0 rgba(255,255,255,.03),0 10px 30px rgba(0,0,0,.28);transition:transform .18s,border-color .18s,box-shadow .18s;
}
.card:hover{border-color:var(--bd3);box-shadow:inset 0 1px 0 rgba(255,255,255,.05),0 16px 40px rgba(0,0,0,.38),var(--glow)}
.kpi:hover,.ab:hover{transform:translateY(-2px)}
.ph{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin-bottom:14px}
.ph h2{display:flex;align-items:center;gap:10px}
/* Coloured icon tile. --k is the colour of the thing it stands for. */
.ic{width:30px;height:30px;border-radius:9px;display:grid;place-items:center;flex:none;color:var(--k);background:color-mix(in srgb,var(--k) 16%,transparent)}
.ic svg.i,.kh svg.i{width:16px;height:16px}
.live-tag{display:inline-flex;align-items:center;gap:6px;font-size:12px;font-weight:700;color:var(--grn)}
.live-tag .bdot{animation:pulse 2s infinite}
.stale .live-tag{display:none}
.cols{display:grid;grid-template-columns:minmax(0,2.2fr) minmax(0,1fr);gap:0 14px}
.c3{grid-template-columns:repeat(3,minmax(0,1fr))}
@media(max-width:1100px){.cols{grid-template-columns:minmax(0,1fr)}}
.sub,.hint{font-size:12px;color:var(--mt);line-height:1.5}
.kpis{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:0 14px}
@media(max-width:1399px){.kpis{grid-template-columns:repeat(3,minmax(0,1fr))}}
.kpis.k3{grid-template-columns:repeat(3,minmax(0,1fr))}
.kpi{overflow:hidden}
.kpi::before{content:"";position:absolute;inset:0 0 auto;height:2px;background:var(--k);box-shadow:0 0 14px var(--k)}
.kh{display:flex;align-items:center;gap:7px;font-size:12px;font-weight:700;letter-spacing:.06em;text-transform:uppercase;color:var(--k);margin-bottom:6px;white-space:nowrap}
.kv{font-size:25px;font-weight:700;letter-spacing:-.02em;line-height:1.3;font-variant-numeric:tabular-nums;white-space:nowrap}
.kpi .sub{color:var(--tx2)}
.strip{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin-top:14px;padding-top:14px;border-top:1px solid var(--bd);text-align:center}
.strip div{color:var(--k,var(--tx2))}
.strip span{display:block;font-size:11px;font-weight:700;letter-spacing:.08em;text-transform:uppercase}
.strip b{font-size:15px;font-variant-numeric:tabular-nums}
.strip div:first-child b{color:var(--tx)}

/* ── Health ring, tiles, donut ───────────────────────────────────────────── */
.hl{display:flex;gap:18px;align-items:center;flex-wrap:wrap}
.ring{position:relative;width:124px;height:124px;flex:none;margin:0 auto}
.ring>div{position:absolute;inset:0;display:grid;place-content:center;text-align:center}
.ring b{font-size:24px;line-height:1.1}
.ring circle{fill:none;stroke-width:3.6;transform:rotate(-90deg);transform-origin:center}
#gArc{stroke-linecap:round;stroke-dasharray:106.8;stroke-dashoffset:106.8;transition:stroke-dashoffset .7s,stroke .3s;filter:drop-shadow(0 0 2px currentColor)}
.tiles{flex:1 1 280px;display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:11px}
.ht{padding:13px 8px;border-radius:var(--r2);text-align:center;background:color-mix(in srgb,var(--bg3) 60%,transparent);border:1px solid var(--bd);transition:border-color .16s}
.ht:hover{border-color:var(--k)}
.ht .ic{margin:0 auto 8px}
.ht b{display:block;font-size:16px;font-variant-numeric:tabular-nums;overflow-wrap:anywhere}
.ht .pt{height:5px;margin:7px 8px 0}
.lg{flex:1 1 180px;display:grid;gap:8px}
.lg div{display:flex;align-items:center;gap:9px}
.lg i{width:10px;height:10px;border-radius:3px;background:var(--k)}
.lg span{color:var(--tx2);overflow-wrap:anywhere;flex:1}

.up,.vg,.pa{color:var(--grn)}.dn,.vr,.pj{color:var(--red)}
.ranges{display:flex;gap:2px;margin-left:auto;padding:3px;border:1px solid var(--bd);border-radius:11px;background:var(--sf)}
.rg{min-width:40px;height:32px;padding:0 10px;border-radius:8px;font-size:13px;font-weight:600;color:var(--tx2);cursor:pointer;border:0;background:none}
.rg:hover{color:var(--tx)}
.rg.active{background:color-mix(in srgb,var(--acc) 16%,transparent);box-shadow:inset 0 0 0 1px color-mix(in srgb,var(--acc) 40%,transparent);color:var(--acc)}
.pp{display:flex;align-items:center;gap:12px;padding-bottom:14px}
.pp .mark{width:42px;height:42px;border-radius:12px;color:var(--tx);box-shadow:none;background:linear-gradient(135deg,color-mix(in srgb,var(--blu) 38%,transparent),color-mix(in srgb,var(--pur) 30%,transparent))}
.pp .mark svg.i{fill:none;stroke:currentColor;width:22px;height:22px}
.pp>div{min-width:0;overflow-wrap:anywhere}
.vb{color:var(--pur)}
.pr{display:flex;justify-content:space-between;gap:16px;padding:8px 0;border-top:1px solid var(--bd)}
.pr-k{color:var(--tx2);flex:none}
.pr-v{font-weight:600;text-align:right;overflow-wrap:anywhere;min-width:0}
.qa{display:grid;grid-template-columns:repeat(auto-fit,minmax(176px,1fr));gap:10px}
.ab{
  --k:var(--acc);display:flex;align-items:center;gap:11px;padding:12px;border-radius:var(--r2);text-align:left;font-weight:600;cursor:pointer;
  background:color-mix(in srgb,var(--bg3) 60%,transparent);border:1px solid var(--bd);transition:transform .16s,border-color .16s,box-shadow .16s;
}
.ab .sub{display:block;font-weight:400}
.ab:hover{border-color:var(--k);box-shadow:0 0 22px color-mix(in srgb,var(--k) 20%,transparent)}
.ab:disabled{opacity:.5;cursor:default;transform:none;box-shadow:none}
:is(.pr,.fe):last-child{padding-bottom:0}
.st tr:last-child td{padding-bottom:0}

/* ── Chart ───────────────────────────────────────────────────────────────── */
.chart-wrap{position:relative;height:260px;margin-top:10px}
.chart-wrap svg{width:100%;height:100%;display:block;overflow:visible}
.tip{
  box-shadow:0 10px 26px rgba(0,0,0,.5);  position:absolute;pointer-events:none;z-index:5;opacity:0;transform:translate(-50%,-125%);
  background:var(--bg3);border:1px solid var(--bd3);border-radius:var(--r2);padding:6px 10px;font-size:12px;white-space:nowrap;
}
.now{filter:drop-shadow(0 0 5px var(--acc))}
.tv{font-weight:650}.tt{color:var(--tx2)}
.pt{height:8px;border-radius:4px;background:var(--bd);overflow:hidden}
.pf{height:100%;width:0;border-radius:4px;background:linear-gradient(90deg,var(--acc),var(--pur));transition:width .25s}

/* ── Activity feed ───────────────────────────────────────────────────────── */
.fe{position:relative;display:flex;gap:12px;padding:8px 0}
.fe::before{content:"";position:absolute;left:15px;top:36px;bottom:-8px;width:1px;background:var(--bd3)}
.fe:last-child::before{display:none}
.fe .ic{border-radius:50%;box-shadow:0 0 0 1px color-mix(in srgb,var(--k) 30%,transparent)}
.fe-b{flex:1;min-width:0;font-weight:600;padding-top:4px;overflow-wrap:anywhere}
.fe-d,.fe-a{font-weight:400;font-size:12px;color:var(--mt)}
.fe-a{white-space:nowrap;padding-top:6px}
.empty{padding:28px 16px;text-align:center;white-space:normal}
.et{font-weight:600}.es{display:block;color:var(--tx2);max-width:48ch;margin:4px auto 0}

/* ── Tables ──────────────────────────────────────────────────────────────── */
.tw{overflow-x:auto}
table.st{width:100%;border-collapse:collapse}
.st th{text-align:left;font-size:11px;font-weight:700;letter-spacing:.08em;text-transform:uppercase;color:var(--mt);padding:0 12px 8px 0;white-space:nowrap}
.st td{padding:9px 12px 9px 0;border-top:1px solid var(--bd);font-variant-numeric:tabular-nums}
.st :is(th,td):last-child{text-align:right;padding-right:0}
.st tbody tr:hover{background:color-mix(in srgb,var(--acc) 6%,transparent)}
:is(.pa,.pj){font-weight:650}
.st td>.sub{display:block}
.fl-link{overflow-wrap:anywhere;color:var(--tx);font-weight:600}
.fl-link:hover{color:var(--acc)}
.lnk-x{background:none;border:0;color:var(--mt);cursor:pointer;width:32px;height:32px;border-radius:var(--r2)}
.lnk-x:hover{color:var(--red);background:var(--sf2)}

/* ── Buttons and forms ───────────────────────────────────────────────────── */
.btn{
  display:inline-flex;align-items:center;justify-content:center;gap:8px;min-height:38px;padding:0 16px;flex:none;
  border-radius:var(--r2);font-weight:600;cursor:pointer;border:1px solid var(--bd2);background:var(--sf);color:var(--tx);text-decoration:none;transition:border-color .16s,box-shadow .16s,background .16s;
}
.btn:hover{background:var(--sf2);border-color:var(--tx2)}
.btn:disabled{opacity:.5;cursor:default}
.btn-p{background:linear-gradient(135deg,var(--acc),var(--blu));border-color:transparent;background-origin:border-box;color:#04070d;font-weight:700}
.btn-p:hover{background:linear-gradient(135deg,var(--acc),var(--blu)) border-box;border-color:transparent;box-shadow:0 0 22px color-mix(in srgb,var(--acc) 45%,transparent)}
.btn-d{color:var(--red);border-color:var(--red)}
.btn-d:hover{border-color:var(--red);background:color-mix(in srgb,var(--red) 14%,transparent)}
.fbar{display:flex;gap:8px;margin-bottom:16px;flex-wrap:wrap}
.fbar .fi{flex:1 1 220px;width:auto}
.fg{margin-bottom:14px}
.fl{display:block;font-size:13px;color:var(--tx2);margin-bottom:5px}
.fi{width:100%;min-height:38px;padding:0 11px;border-radius:var(--r2);background:var(--bg3);border:1px solid var(--bd2)}
.fi:focus{border-color:var(--acc);box-shadow:var(--glow)}
.fi::placeholder{color:var(--mt)}
.fi[aria-invalid]{border-color:var(--red)}
.err{color:var(--red);font-size:13px;margin-top:5px}
input[type=file].fi{padding:7px 10px}
.fr2{display:grid;grid-template-columns:1fr 1fr;gap:0 12px}
.fc{display:flex;align-items:center;gap:10px;margin-bottom:12px}
.fc input{width:18px;height:18px;flex:none;accent-color:var(--acc)}
.sec{border-top:1px solid var(--bd);padding:14px 0}
.sec-t{font-weight:650;margin-bottom:10px}
summary.sec-t{cursor:pointer;margin:0;padding:4px 0}
details[open]>.sec-t{margin-bottom:10px}
code{font-family:ui-monospace,monospace;font-size:.92em}

/* ── Dialogs, toast ──────────────────────────────────────────────────────── */
.mo{
  margin:auto;width:calc(100% - 32px);max-width:580px;max-height:90vh;padding:0;overflow:hidden;
  color:var(--tx);background:linear-gradient(160deg,var(--bg3),var(--bg2));border:1px solid var(--bd3);border-radius:var(--r);box-shadow:0 30px 80px rgba(0,0,0,.6);
}
.mo[open]{display:flex}
.mo::backdrop{background:rgba(2,4,10,.72);backdrop-filter:blur(5px)}
.md{flex:1;min-width:0;display:flex;flex-direction:column;min-height:0}
.md-h{display:flex;align-items:center;padding:12px 12px 12px 20px;border-bottom:1px solid var(--bd);flex:none}
.md-t{flex:1}
.md-b{padding:18px 20px;overflow-y:auto;flex:1}
.md-f{display:flex;justify-content:flex-end;align-items:center;gap:10px;padding:12px 20px;border-top:1px solid var(--bd);flex:none}
.md-f .hint{flex:1}
.op-w{display:none;margin-top:14px}
.pm{color:var(--tx2);margin-top:7px}
.toast{
  position:fixed;inset:auto auto 22px 50%;transform:translateX(-50%);z-index:200;margin:0;width:max-content;max-width:calc(100% - 32px);
  padding:11px 16px;border-radius:var(--r2);--k:var(--grn);background:var(--bg3);color:var(--k);border:1px solid var(--k);box-shadow:0 16px 40px rgba(0,0,0,.5);
  font-weight:600;opacity:0;pointer-events:none;transition:opacity .15s;
}
.toast.show{opacity:1}
.t-err{--k:var(--red)}.t-warn{--k:var(--gold)}

/* ── Mobile ──────────────────────────────────────────────────────────────── */
.scrim{display:none;position:fixed;inset:0;z-index:39;background:rgba(0,0,0,.6)}
@media(max-width:1100px){#poolSel{display:none}.st th{letter-spacing:0;text-transform:none;font-size:12px}.st :is(th,td){padding-right:8px}}
@media(max-width:360px){.tb{gap:2px;padding:0 3px!important}.tb .badge{padding:0 7px;gap:4px}.tb .btn{padding:0 9px}}
@media(max-width:900px){
  .desk-only{display:none!important}
  .sb{transform:translateX(-100%);width:260px;visibility:hidden;transition:transform .2s,visibility .2s}
  .nav-open .sb{transform:none;visibility:visible;transition:transform .2s}
  .nav-open .scrim{display:block}
  .main{margin-left:0}
  .tb{padding:0 8px;--hdr:60px}
  .ct,.ft{padding:16px}
  .btn,.fi,.nav-item,.dd-i,.rg{min-height:44px}
  .icon-btn,.lnk-x{width:44px;height:44px}
  .fi{font-size:16px} /* below 16px iOS zooms the page on focus */
}
@media(max-width:600px){
  .hm{display:none!important}
  .card{padding:16px}
  .ranges{margin:0;width:100%}
  .ab{min-height:60px}
  .rg{flex:1}
  .chart-wrap{height:200px}
  .kpis,.kpis.k3{grid-template-columns:repeat(2,minmax(0,1fr));gap:0 10px}.kpi{padding:14px 12px;margin-bottom:10px}.kpis+*{margin-top:6px}
  .kv{font-size:22px}.kpis.k3>:first-child{grid-column:1/-1}
  .tiles,.qa{grid-template-columns:repeat(2,minmax(0,1fr))}
  .tb{gap:6px}.tb .badge{padding:0 9px}.tb-host{display:none}
  .strip{grid-template-columns:repeat(2,1fr)}
  .st .btn{padding:0 12px}
  .st :is(th,td){padding-right:8px}
}
@media(min-width:601px){.po{display:none!important}}
@media(prefers-reduced-motion:reduce){*,::before{transition:none!important;animation:none!important}.kpi:hover,.ab:hover{transform:none}}
</style>
</head>
<body>
<script>try{var _t=localStorage.getItem('nm_theme');if(_t)document.documentElement.setAttribute('data-theme',_t);if(localStorage.getItem('nm_rail')==='1')document.body.className='rail';}catch(e){}</script>
<svg width="0" height="0" style="position:absolute" aria-hidden="true"><defs>
<symbol id="i-bolt" viewBox="0 0 24 24"><path d="M13 2 4.5 13.5H11l-1 8.5 8.5-11.5H12l1-8.5z"/></symbol>
<symbol id="i-grid" viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="7" rx="1.5"/><rect x="14" y="3" width="7" height="7" rx="1.5"/><rect x="3" y="14" width="7" height="7" rx="1.5"/><rect x="14" y="14" width="7" height="7" rx="1.5"/></symbol>
<symbol id="i-net" viewBox="0 0 24 24"><rect x="9" y="3" width="6" height="5" rx="1.5"/><rect x="2" y="16" width="6" height="5" rx="1.5"/><rect x="16" y="16" width="6" height="5" rx="1.5"/><path d="M12 8v4M5 16v-2h14v2"/></symbol>
<symbol id="i-cpu" viewBox="0 0 24 24"><rect x="6" y="6" width="12" height="12" rx="2"/><rect x="9.5" y="9.5" width="5" height="5" rx="1"/><path d="M9 3v3M15 3v3M9 18v3M15 18v3M3 9h3M3 15h3M18 9h3M18 15h3"/></symbol>
<symbol id="i-server" viewBox="0 0 24 24"><rect x="3" y="4" width="18" height="6" rx="2"/><rect x="3" y="14" width="18" height="6" rx="2"/><path d="M7 7h.01M7 17h.01"/></symbol>
<symbol id="i-coins" viewBox="0 0 24 24"><ellipse cx="9" cy="6" rx="6" ry="3"/><path d="M3 6v5c0 1.7 2.7 3 6 3s6-1.3 6-3V6"/><path d="M3 11v5c0 1.7 2.7 3 6 3 1.2 0 2.3-.2 3.2-.5"/><circle cx="17" cy="16" r="4"/></symbol>
<symbol id="i-bell" viewBox="0 0 24 24"><path d="M6 9a6 6 0 1 1 12 0c0 4 1.5 5.5 2 6H4c.5-.5 2-2 2-6z"/><path d="M10 19a2 2 0 0 0 4 0"/></symbol>
<symbol id="i-term" viewBox="0 0 24 24"><rect x="3" y="4" width="18" height="16" rx="2"/><path d="M7 9l3 3-3 3M13 15h4"/></symbol>
<symbol id="i-cog" viewBox="0 0 24 24"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.6 1.6 0 0 0 .3 1.8l.1.1a2 2 0 1 1-2.8 2.8l-.1-.1a1.6 1.6 0 0 0-2.7 1.1v.3a2 2 0 1 1-4 0v-.2a1.6 1.6 0 0 0-2.8-1.1l-.1.1a2 2 0 1 1-2.8-2.8l.1-.1A1.6 1.6 0 0 0 3.5 15H3a2 2 0 1 1 0-4h.2a1.6 1.6 0 0 0 1.1-2.8l-.1-.1a2 2 0 1 1 2.8-2.8l.1.1a1.6 1.6 0 0 0 2.7-1.1V3a2 2 0 1 1 4 0v.2a1.6 1.6 0 0 0 2.8 1.1l.1-.1a2 2 0 1 1 2.8 2.8l-.1.1a1.6 1.6 0 0 0 1.1 2.7h.3a2 2 0 1 1 0 4h-.2a1.6 1.6 0 0 0-1.2 1z"/></symbol>
<symbol id="i-act" viewBox="0 0 24 24"><path d="M3 12h4l3 8 4-16 3 8h4"/></symbol>
<symbol id="i-check" viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M8.5 12.5l2.5 2.5 4.5-5"/></symbol>
<symbol id="i-x" viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M9 9l6 6M15 9l-6 6"/></symbol>
<symbol id="i-shield" viewBox="0 0 24 24"><path d="M12 3l7 3v5c0 4.5-3 8.5-7 10-4-1.5-7-5.5-7-10V6l7-3z"/><path d="M12 11v3"/><circle cx="12" cy="9" r="1"/></symbol>
<symbol id="i-paint" viewBox="0 0 24 24"><path d="M12 3a9 9 0 1 0 0 18c1 0 1.5-.7 1.5-1.5 0-.4-.2-.8-.4-1-.3-.3-.4-.6-.4-1 0-.8.7-1.5 1.5-1.5H16a5 5 0 0 0 5-5c0-4.4-4-8-9-8z"/><circle cx="7.5" cy="11" r="1"/><circle cx="12" cy="7.5" r="1"/><circle cx="16.5" cy="11" r="1"/></symbol>
<symbol id="i-plug" viewBox="0 0 24 24"><path d="M9 3v6M15 3v6"/><path d="M6 9h12v2a6 6 0 0 1-12 0V9z"/><path d="M12 17v4"/></symbol>
<symbol id="i-menu" viewBox="0 0 24 24"><path d="M4 7h16M4 12h16M4 17h16"/></symbol>
<symbol id="i-panel" viewBox="0 0 24 24"><rect x="3" y="4" width="18" height="16" rx="2"/><path d="M9 4v16"/></symbol>
<symbol id="i-warn" viewBox="0 0 24 24"><path d="M10.3 3.9 2.6 17a2 2 0 0 0 1.7 3h15.4a2 2 0 0 0 1.7-3L13.7 3.9a2 2 0 0 0-3.4 0z"/><path d="M12 9v4M12 17h.01"/></symbol>
<symbol id="i-block" viewBox="0 0 24 24"><path d="M12 2.8 20 7v10l-8 4.2L4 17V7z"/><path d="M4 7l8 4.2L20 7M12 11.2V21"/></symbol>
<symbol id="i-chart" viewBox="0 0 24 24"><path d="M3 3v16.5A1.5 1.5 0 0 0 4.5 21H21"/><path d="M7 15l3.5-4 3 2.5L20 7"/></symbol>
<symbol id="i-gauge" viewBox="0 0 24 24"><path d="M4 17a8 8 0 1 1 16 0"/><path d="M12 17l4-5"/><circle cx="12" cy="17" r="1.5" fill="currentColor" stroke="none"/></symbol>
<symbol id="i-clock" viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/></symbol>
<symbol id="i-therm" viewBox="0 0 24 24"><path d="M10 13V5a2 2 0 1 1 4 0v8a4.5 4.5 0 1 1-4 0z"/><circle cx="12" cy="17" r="1.5" fill="currentColor" stroke="none"/></symbol>
<symbol id="i-mem" viewBox="0 0 24 24"><rect x="4" y="7" width="16" height="10" rx="2"/><path d="M8 7V4M12 7V4M16 7V4M8 20v-3M12 20v-3M16 20v-3"/></symbol>
<symbol id="i-db" viewBox="0 0 24 24"><ellipse cx="12" cy="5.5" rx="8" ry="3"/><path d="M4 5.5v13c0 1.7 3.6 3 8 3s8-1.3 8-3v-13"/><path d="M4 12c0 1.7 3.6 3 8 3s8-1.3 8-3"/></symbol>
<symbol id="i-wifi" viewBox="0 0 24 24"><path d="M2 8.5a16 16 0 0 1 20 0M5 12.5a11 11 0 0 1 14 0M8.5 16.5a6 6 0 0 1 7 0"/><circle cx="12" cy="20" r="1" fill="currentColor" stroke="none"/></symbol>
<symbol id="i-link" viewBox="0 0 24 24"><path d="M10 13a4 4 0 0 0 5.7 0l3-3A4 4 0 0 0 13 4.3l-1.7 1.7"/><path d="M14 11a4 4 0 0 0-5.7 0l-3 3A4 4 0 0 0 11 19.7l1.7-1.7"/></symbol>
<symbol id="i-upload" viewBox="0 0 24 24"><path d="M12 16V4M8 8l4-4 4 4"/><path d="M4 16v2a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-2"/></symbol>
<symbol id="i-refresh" viewBox="0 0 24 24"><path d="M21 12a9 9 0 1 1-2.6-6.4"/><path d="M21 4v5h-5"/></symbol>
<symbol id="i-trash" viewBox="0 0 24 24"><path d="M4 6h16M9 6V4h6v2M6 6l1 14h10l1-14"/><path d="M10 10v6M14 10v6"/></symbol>
</defs></svg>

<a class="skip" href="#main">Skip to content</a>
<aside class="sb" id="sb">
  <div class="sb-logo"><span class="mark"><svg class="i" viewBox="0 0 24 24" aria-hidden="true"><use href="#i-bolt"/></svg></span><span class="txt">NerdMiner</span></div>
  <nav class="sb-nav" id="sbNav" aria-label="Main">
    <div class="nav-grp">Monitor</div>
    <a class="nav-item active" href="#overview" data-v="overview" title="Overview"><svg class="i" viewBox="0 0 24 24"><use href="#i-grid"/></svg><span class="lbl">Overview</span></a>
    <a class="nav-item" href="#fleet" data-v="fleet" title="Fleet"><svg class="i" viewBox="0 0 24 24"><use href="#i-net"/></svg><span class="lbl">Fleet</span></a>
    <a class="nav-item" href="#device" data-v="device" title="This miner"><svg class="i" viewBox="0 0 24 24"><use href="#i-cpu"/></svg><span class="lbl">This miner</span></a>
    <a class="nav-item" href="#pools" data-v="pools" title="Pools"><svg class="i" viewBox="0 0 24 24"><use href="#i-server"/></svg><span class="lbl">Pools</span></a>
    <a class="nav-item" href="#shares" data-v="shares" title="Shares"><svg class="i" viewBox="0 0 24 24"><use href="#i-coins"/></svg><span class="lbl">Shares</span></a>
    <div class="nav-grp">System</div>
    <a class="nav-item" href="#alerts" data-v="alerts" title="Alerts"><svg class="i" viewBox="0 0 24 24"><use href="#i-bell"/></svg><span class="lbl">Alerts</span><span class="pip" id="navAlerts"></span></a>
    <a class="nav-item" href="#logs" data-v="logs" title="Logs"><svg class="i" viewBox="0 0 24 24"><use href="#i-term"/></svg><span class="lbl">Logs</span></a>
    <button class="nav-item" data-act="cfg" title="Settings"><svg class="i" viewBox="0 0 24 24"><use href="#i-cog"/></svg><span class="lbl">Settings</span></button>
  </nav>
  <div class="hp">
    <span class="hp-dot" id="healthDot"></span>
    <div class="hp-t"><div class="hp-txt" id="healthTxt">Connecting</div><div class="hp-sub" id="healthSub">Waiting for the first reading</div></div>
  </div>
</aside>
<div class="scrim" id="scrim"></div>

<div class="main">
  <header class="tb">
    <button class="icon-btn mob-only" id="btnMenu" aria-label="Menu" aria-expanded="false" aria-controls="sb"><svg class="i" viewBox="0 0 24 24"><use href="#i-menu"/></svg></button>
    <button class="icon-btn desk-only" id="btnRail" aria-label="Collapse sidebar" title="Collapse sidebar (\)"><svg class="i" viewBox="0 0 24 24"><use href="#i-panel"/></svg></button>
    <span class="tb-host" id="tbHost">NerdMiner</span>
    <span class="sp"></span>
    <span class="badge" id="connBadge" role="status"><span class="bdot"></span><span id="connTxt">Connecting</span></span>
    <span class="badge" id="vpnBadge" style="display:none"><svg class="i" viewBox="0 0 24 24" aria-hidden="true"><use href="#i-shield"/></svg><span>VPN<span class="hm" id="vpnSt"></span></span></span>
    <button class="btn" id="btnLogin" data-act="login" style="display:none">Log in</button>
    <span class="badge b-ver desk-only" id="verBadge" title="Firmware version"></span>
    <select class="fi" id="poolSel" style="width:auto;max-width:190px" aria-label="Switch pool"><option value="">Switch pool</option></select>
    <div class="dd" id="ddTheme">
      <button class="icon-btn" id="btnTheme" aria-label="Theme" aria-expanded="false" title="Theme"><svg class="i" viewBox="0 0 24 24"><use href="#i-paint"/></svg></button>
      <div class="dd-menu">
        <button class="dd-i" data-theme="aurora"><span class="sw" style="background:linear-gradient(135deg,#22d3ee,#8b5cf6)"></span>Aurora<svg class="i ck" viewBox="0 0 24 24"><use href="#i-check"/></svg></button>
        <button class="dd-i" data-theme="classic"><span class="sw" style="background:linear-gradient(135deg,#f4d03f,#60a5fa)"></span>Classic<svg class="i ck" viewBox="0 0 24 24"><use href="#i-check"/></svg></button>
        <button class="dd-i" data-theme="matrix"><span class="sw" style="background:linear-gradient(135deg,#00ff85,#0a3d20)"></span>Cyber Matrix<svg class="i ck" viewBox="0 0 24 24"><use href="#i-check"/></svg></button>
        <button class="dd-i" data-theme="synthwave"><span class="sw" style="background:linear-gradient(135deg,#ff71ce,#01cdfe)"></span>Synthwave<svg class="i ck" viewBox="0 0 24 24"><use href="#i-check"/></svg></button>
        <button class="dd-i" data-theme="nord"><span class="sw" style="background:linear-gradient(135deg,#88c0d0,#5e81ac)"></span>Nord<svg class="i ck" viewBox="0 0 24 24"><use href="#i-check"/></svg></button>
      </div>
    </div>
  </header>
  <main class="ct" id="main" tabindex="-1">
    <div class="ph1"><h1 id="pgT">Overview</h1><span id="pgS"></span></div>
    <div id="linkNote" role="alert"></div>
    <div class="ins-i" id="pwBanner" style="display:none;--c:var(--gold)">
      <svg class="i" viewBox="0 0 24 24" aria-hidden="true"><use href="#i-shield"/></svg>
      <div class="nt"><div><div class="ins-t">This dashboard has no password</div><div class="ins-d">Anyone on your network can change this miner's wallet and settings.</div></div>
      <button class="btn" data-act="cfgPw">Set a password</button></div>
    </div>

    <!-- ── Overview ──────────────────────────────────────────────────────── -->
    <section class="view on" id="v-overview">
      <div id="issues"></div>
      <div class="kpis live">
        <article class="card kpi"><div class="kh" data-i="act acc">Hashrate</div><div class="kv"><span id="kHash">—</span> <span id="kHashU"></span></div><div class="sub" id="kHashD">&nbsp;</div></article>
        <article class="card kpi"><div class="kh" data-i="check grn">32-bit shares</div><div class="kv" id="kAcc">—</div><div class="sub" id="kAccS"></div></article>
        <article class="card kpi"><div class="kh" data-i="x red">Rejected</div><div class="kv" id="kRej">—</div><div class="sub" id="kRejS"></div></article>
        <article class="card kpi"><div class="kh" data-i="clock blu">Uptime</div><div class="kv" id="kUp">—</div><div class="sub" id="kUpS2"></div></article>
        <article class="card kpi" id="kTempCard"><div class="kh" data-i="therm gold">Temperature</div><div class="kv" id="kTemp">—</div><div class="sub" id="kTempS"></div></article>
        <article class="card kpi"><div class="kh" data-i="mem pur">Free memory</div><div class="kv" id="kHeap">—</div><div class="sub" id="kHeapS"></div></article>
      </div>
      <div class="cols">
        <article class="card live">
          <div class="ph">
            <h2 data-i="chart acc">Hashrate performance</h2><span class="live-tag"><span class="bdot"></span>Live</span>
            <div class="ranges" id="ranges" role="group" aria-label="Chart range">
              <button class="rg" data-r="1h">1h</button>
              <button class="rg" data-r="6h">6h</button>
              <button class="rg active" data-r="24h">24h</button>
              <button class="rg" data-r="7d">7d</button>
              <button class="rg" data-r="30d">30d</button>
            </div>
          </div>
          <div class="chart-wrap" id="chartWrap">
            <svg id="hrSvg" role="img" aria-label="Hashrate over time"></svg>
            <div class="tip" id="tip"><div class="tv" id="tipV"></div><div class="tt" id="tipT"></div></div>
          </div>
          <div class="sub" id="chartSrc" hidden>This firmware keeps no history, so the chart starts when you opened this page.</div>
          <div class="strip">
            <div><span>Average</span><b id="csA">—</b></div>
            <div style="--k:var(--grn)"><span>Highest</span><b id="csHi">—</b></div>
            <div style="--k:var(--red)"><span>Lowest</span><b id="csLo">—</b></div>
            <div style="--k:var(--gold)"><span>Variation</span><b id="csV">—</b></div>
          </div>
        </article>
        <article class="card live">
          <div class="ph"><h2 data-i="server blu">Pool connection</h2><span class="badge b-warn" id="backupBadge" style="display:none">Backup in use</span></div>
          <div class="pp"><span class="mark"><svg class="i" viewBox="0 0 24 24" aria-hidden="true"><use href="#i-server"/></svg></span><div><b id="ppName">—</b><div class="sub" id="ppUrl"></div></div><span class="sp"></span><span class="badge" id="ppSt">—</span></div>
          <div class="pr"><span class="pr-k">Worker name</span><span class="pr-v" id="ppWk">—</span></div>
          <div class="pr"><span class="pr-k">Wallet</span><span class="pr-v" id="ppWa">—</span></div>
          <div class="pr"><span class="pr-k">Best difficulty</span><span class="pr-v vb" id="ppDf">—</span></div>
          <div class="pr"><span class="pr-k">Last share</span><span class="pr-v" id="ppLs">—</span></div>
          <div class="pr"><span class="pr-k">Blocks found</span><span class="pr-v" id="kBlk">—</span></div>
          <div class="fbar" style="margin:14px 0 0"><a class="btn btn-p" href="#pools" style="flex:1">Change pool</a></div>
        </article>
        <article class="card live">
          <div class="ph"><h2 data-i="gauge acc">System health</h2></div>
          <div class="hl">
            <div class="ring" title="Pool, VPN, WiFi, memory and recent shares combined"><svg viewBox="0 0 42 42" aria-hidden="true"><circle cx="21" cy="21" r="17" stroke="var(--bd)"/><circle id="gArc" cx="21" cy="21" r="17"/></svg><div><b id="gNum">—</b><span class="sub">Health score</span></div></div>
            <div class="tiles">
              <div class="ht" data-i="cpu acc"><b id="hChip">—</b><span class="sub" id="hCpu">chip</span></div>
              <div class="ht" data-i="mem pur"><b id="hMem">—</b><span class="sub">Memory used</span><div class="pt"><div class="pf" id="hMemB"></div></div></div>
              <div class="ht" data-i="db gold"><b id="hFlash">—</b><span class="sub">Flash size</span></div>
              <div class="ht" data-i="wifi grn"><b id="hRssiQ">—</b><span class="sub">WiFi <span id="hRssi"></span></span></div>
              <div class="ht" data-i="link blu"><b id="hIp" style="font-size:14px;line-height:24px">—</b><span class="sub">IP address</span></div>
              <div class="ht" data-i="gauge acc"><b id="hLat">—</b><span class="sub">Response time</span></div>
              <div class="ht" data-i="server pur"><b id="hTpl">—</b><span class="sub">Jobs from pool</span></div>
              <div class="ht" data-i="shield grn"><b id="hVpn">—</b><span class="sub">VPN</span></div>
            </div>
          </div>
        </article>
        <article class="card">
          <div class="ph"><h2 data-i="act acc">Activity feed</h2><span class="sp"></span><span class="live-tag"><span class="bdot"></span>Live</span></div>
          <div id="feed"></div>
        </article>
      </div>
      <article class="card"><div class="ph"><h2 data-i="cog acc">Quick actions</h2></div><div class="qa"></div></article>
    </section>

    <!-- ── Fleet ─────────────────────────────────────────────────────────── -->
    <section class="view" id="v-fleet">
      <div class="kpis k3">
        <article class="card kpi"><div class="kh" data-i="cpu grn">Online</div><div class="kv" id="flOnline">—</div><div class="sub" id="flOf"></div></article>
        <article class="card kpi"><div class="kh" data-i="act acc">Total hashrate</div><div class="kv" id="flHash">—</div><div class="sub">all miners together</div></article>
        <article class="card kpi"><div class="kh" data-i="check blu">32-bit shares</div><div class="kv" id="flShares">—</div><div class="sub">all miners together</div></article>
      </div>
      <article class="card" id="poolBarsCard">
        <div class="ph"><h2 data-i="coins gold">Hashrate by pool</h2></div>
        <div class="hl"><div class="ring"><svg viewBox="0 0 42 42" id="donut" aria-hidden="true"></svg><div><b id="dnN"></b><span class="sub" id="dnL"></span></div></div><div class="lg" id="poolBars"></div></div>
      </article>
      <article class="card">
        <div class="ph"><h2 data-i="net acc">Miners</h2></div>
        <div class="fbar">
          <input class="fi" id="fleetInput" type="text" aria-label="IP address or hostname" placeholder="IP or hostname, e.g. 192.168.1.50" autocapitalize="none" autocomplete="off" spellcheck="false">
          <button class="btn" data-act="fleetAdd">Add miner</button>
          <button class="btn btn-p" id="fleetScanBtn" data-act="fleetScan">Scan network</button>
          <button class="btn hm" data-act="fleetRefresh">Refresh</button>
          <button class="btn btn-d" id="fleetRestartBtn" data-act="fleetRestart">Restart all</button>
        </div>
        <div class="tw"><table class="st">
          <thead><tr><th>Miner</th><th class="hm">IP address</th><th>Status</th><th>Hashrate</th><th class="hm">32-bit shares</th><th class="hm">Best difficulty</th><th class="hm">Uptime</th><th class="hm">Version</th><th><span class="hm">Remove</span></th></tr></thead>
          <tbody id="fleetBody"></tbody>
        </table></div>
      </article>
      <p class="hint">Your browser reads each miner directly, so every miner must be on this network. To update firmware, open that miner's own dashboard. Each board needs its own file.</p>
    </section>

    <!-- ── This miner ────────────────────────────────────────────────────── -->
    <section class="view" id="v-device">
      <div class="cols c3 live" id="devRows"></div>
      <article class="card"><div class="ph"><h2 data-i="cog acc">Actions</h2></div><div class="qa"></div></article>
    </section>

    <!-- ── Pools ─────────────────────────────────────────────────────────── -->
    <section class="view" id="v-pools">
      <article class="card">
        <div class="ph"><h2 data-i="server blu">Known pools</h2></div>
        <table class="st">
          <thead><tr><th>Pool</th><th class="hm">Address</th><th class="hm">Port</th><th class="hm">Worker stats</th><th>Status</th></tr></thead>
          <tbody id="poolBody"></tbody>
        </table>
      </article>
      <p class="hint">Switching saves the new pool and restarts the miner. To use a pool that isn't listed, enter it in Settings.</p>
    </section>

    <!-- ── Shares ────────────────────────────────────────────────────────── -->
    <section class="view" id="v-shares">
      <article class="card">
        <div class="ph"><h2 data-i="coins pur">Recent shares</h2></div>
        <table class="st">
          <thead><tr><th>Time</th><th>Result</th><th>Best difficulty so far</th></tr></thead>
          <tbody id="sTbody"></tbody>
        </table>
      </article>
    </section>

    <!-- ── Alerts ────────────────────────────────────────────────────────── -->
    <section class="view" id="v-alerts">
      <article class="card live"><div class="ph"><h2 data-i="bell gold">Right now</h2></div><div id="insList"></div></article>
      <article class="card"><div class="ph"><h2 data-i="clock blu">Earlier</h2></div><div id="alertList"></div></article>
    </section>

    <!-- ── Logs ──────────────────────────────────────────────────────────── -->
    <section class="view" id="v-logs">
      <article class="card"><div class="ph"><h2 data-i="term acc">This page</h2></div><div id="logList"></div></article>
      <p class="hint">What this page has done since you opened it. It is cleared when you reload.</p>
    </section>
  </main>

  <footer class="ft">
    <span id="ftL">Waiting for the first reading</span>
    <a href="https://buymeacoffee.com/sx8yfh9zrbs" target="_blank" rel="noopener">Buy me a coffee</a>
  </footer>
</div>

<div class="toast" id="toast" role="status" popover="manual"></div>

<!-- ── Confirm dialog ────────────────────────────────────────────────────── -->
<dialog class="mo" id="moAsk" aria-labelledby="askT" style="max-width:440px">
  <div class="md">
    <div class="md-b"><h2 id="askT"></h2><p id="askM" style="color:var(--tx2);margin-top:8px"></p></div>
    <div class="md-f"><button class="btn" data-close="moAsk">Cancel</button><button class="btn" id="askY"></button></div>
  </div>
</dialog>

<!-- ── Config modal ──────────────────────────────────────────────────────── -->
<dialog class="mo" id="moCfg" aria-labelledby="cfgTitle">
  <div class="md">
    <div class="md-h"><h2 class="md-t" id="cfgTitle">Settings</h2><button class="icon-btn" data-close="moCfg" aria-label="Close">&#x2715;</button></div>
    <div class="md-b">
      <div class="fg"><label class="fl" for="cWallet">Bitcoin wallet address</label><input class="fi" id="cWallet" autofocus type="text" placeholder="bc1q… or 1… or 3…" autocapitalize="none" autocomplete="off" spellcheck="false"><div class="hint">Add .name at the end to name this miner on the pool, e.g. bc1q….desk</div></div>
      <div class="fr2">
        <div class="fg"><label class="fl" for="cUrl">Pool address</label><input class="fi" id="cUrl" type="text" inputmode="url" placeholder="public-pool.io" autocapitalize="none" autocomplete="off" spellcheck="false"></div>
        <div class="fg"><label class="fl" for="cPort">Pool port</label><input class="fi" id="cPort" type="number" min="1" max="65535" placeholder="21496"></div>
      </div>
      <div class="fr2">
        <div class="fg"><label class="fl" for="cBUrl">Backup pool (optional)</label><input class="fi" id="cBUrl" type="text" maxlength="80" inputmode="url" placeholder="pool.nerdminers.org" autocapitalize="none" autocomplete="off" spellcheck="false"></div>
        <div class="fg"><label class="fl" for="cBPort">Backup port</label><input class="fi" id="cBPort" type="number" min="1" max="65535" placeholder="3333"></div>
      </div>
      <p class="hint" style="margin:-6px 0 14px">Used while the main pool is down, with the same wallet and pool password.</p>
      <div class="fr2">
        <div class="fg"><label class="fl" for="cPass">Pool password</label><input class="fi" id="cPass" type="text" placeholder="x" autocapitalize="none" autocomplete="off"></div>
        <div class="fg"><label class="fl" for="cTz">Timezone (hours from UTC)</label><input class="fi" id="cTz" type="number" min="-12" max="14" placeholder="0"></div>
      </div>
      <div class="fc"><input type="checkbox" id="cSave"><label for="cSave">Keep mining statistics after a restart</label></div>

      <details class="sec" id="pwSec">
        <summary class="sec-t">Dashboard password <span id="cPwState" class="hint"></span></summary>
        <p class="hint" style="margin-bottom:12px">Needed to change, restart, reset or update this miner. Anyone can still see its statistics. Use the same password on all your miners to restart them together from Fleet.</p>
        <div class="fg"><label class="fl" for="cPw">New password</label><input class="fi" id="cPw" type="password" maxlength="64" autocomplete="new-password"><div class="hint">8 to 64 letters, digits or symbols. It applies right away, without saving. If you forget it, reset the miner with its button or erase it over USB.</div></div>
        <div class="fbar" style="margin:0">
          <button class="btn" type="button" data-act="pwSet">Set password</button>
          <button class="btn" type="button" id="btnPwDel" data-act="pwRemove" style="display:none">Remove password</button>
          <button class="btn" type="button" id="btnLogout" data-act="logout" style="display:none">Log out this browser</button>
        </div>
      </details>

      <details class="sec">
        <summary class="sec-t">Alert messages</summary>
        <p class="hint" style="margin-bottom:12px">The miner sends a message when it finds a block, loses its pool or VPN, or comes online. It doesn't check the receiving site's certificate.</p>
        <div class="fg"><label class="fl" for="cAlSvc">Send to</label>
          <select class="fi" id="cAlSvc"><option value="discord">Discord</option><option value="ntfy">ntfy</option><option value="json">Slack or other (JSON)</option></select></div>
        <div class="fg"><label class="fl" for="cAlUrl">Webhook URL (leave empty to turn off)</label><input class="fi" id="cAlUrl" type="url" placeholder="https://ntfy.sh/your-topic" autocapitalize="none" autocomplete="off" spellcheck="false"></div>
        <button class="btn" type="button" data-act="alertTest">Send test message</button>
      </details>

      <details id="wgSection" class="sec" style="display:none">
        <summary class="sec-t">WireGuard VPN</summary>
        <div class="fc"><input type="checkbox" id="cWgEn"><label for="cWgEn">Send pool traffic through the VPN and allow remote access to this dashboard</label></div>
        <div class="fr2">
          <div class="fg"><label class="fl" for="cWgIp">This miner's tunnel IP</label><input class="fi" id="cWgIp" type="text" placeholder="10.6.0.2"></div>
          <div class="fg"><label class="fl" for="cWgPort">Server port</label><input class="fi" id="cWgPort" type="number" min="1" max="65535" placeholder="51820"></div>
        </div>
        <div class="fg"><label class="fl" for="cWgEp">Server address</label><input class="fi" id="cWgEp" type="text" placeholder="vpn.example.com" autocapitalize="none" spellcheck="false"></div>
        <div class="fg"><label class="fl" for="cWgPub">Server public key</label><input class="fi" id="cWgPub" type="text" autocapitalize="none" autocomplete="off" spellcheck="false"></div>
        <div class="fg"><label class="fl" for="cWgPriv">This miner's private key <span id="cWgPkState"></span></label><input class="fi" id="cWgPriv" type="password" autocomplete="off"></div>
        <div class="fg"><label class="fl" for="cWgPsk">Preshared key <span id="cWgPskState"></span></label><input class="fi" id="cWgPsk" type="password" autocomplete="off"></div>
        <div class="fc"><input type="checkbox" id="cWgPskClear"><label for="cWgPskClear">Remove the saved preshared key</label></div>
        <p class="hint">Copy these from your server's peer config. If it has a <code>PresharedKey</code> line, paste that too, or the VPN will fail to connect. Saved keys never leave the miner. Leave a key empty to keep the saved one.</p>
      </details>

      <details class="sec">
        <summary class="sec-t">Theme in this browser</summary>
        <div class="fg"><label class="fl" for="cThemeSel">Theme</label>
          <select class="fi" id="cThemeSel">
            <option value="aurora">Aurora</option><option value="classic">Classic</option><option value="matrix">Cyber Matrix</option><option value="synthwave">Synthwave</option><option value="nord">Nord</option>
          </select></div>
      </details>
    </div>
    <div class="md-f">
      <span id="cMsg" class="hint" role="status"></span>
      <button class="btn" data-close="moCfg">Cancel</button>
      <button class="btn btn-p" id="cSaveBtn" data-act="save">Save and restart</button>
    </div>
  </div>
</dialog>

<!-- ── Login modal ───────────────────────────────────────────────────────── -->
<dialog class="mo" id="moLogin" aria-labelledby="loginTitle" style="max-width:420px">
  <form class="md" id="loginForm">
    <div class="md-h"><h2 class="md-t" id="loginTitle">Log in to this miner</h2><button class="icon-btn" type="button" data-close="moLogin" aria-label="Close">&#x2715;</button></div>
    <div class="md-b">
      <div class="fg"><label class="fl" for="lPw">Dashboard password</label><input class="fi" id="lPw" type="password" autocomplete="current-password" autofocus></div>
      <div class="hint" id="lMsg" role="alert"></div>
    </div>
    <div class="md-f"><button class="btn" type="button" data-close="moLogin">Cancel</button><button class="btn btn-p" type="submit" id="lBtn">Log in</button></div>
  </form>
</dialog>

<!-- ── OTA modal ─────────────────────────────────────────────────────────── -->
<dialog class="mo" id="moOta" aria-labelledby="otaTitle" style="max-width:500px">
  <div class="md">
    <div class="md-h"><h2 class="md-t" id="otaTitle">Update firmware</h2><button class="icon-btn" data-close="moOta" aria-label="Close">&#x2715;</button></div>
    <div class="md-b">
      <p style="margin-bottom:14px">Choose the <b>firmware.bin</b> built for <b id="otaB">this board</b>. Don't use a file for another board or one ending in <code>_factory.bin</code>.</p>
      <div class="fg"><label class="fl" for="otaFile">Firmware file (installed now: <span id="otaV">—</span>)</label><input class="fi" type="file" id="otaFile" accept=".bin"></div>
      <div class="op-w" id="otaW"><div class="pt"><div class="pf" id="otaFill"></div></div><div class="pm" id="otaMsg" role="status"></div></div>
    </div>
    <div class="md-f"><button class="btn" data-close="moOta">Cancel</button><button class="btn btn-p" id="otaGo" data-act="otaStart">Install and restart</button></div>
  </div>
</dialog>
<script>
(function(){
'use strict';
var POLL=3000, MAX_HR=180;

// ── State ───────────────────────────────────────────────────────────────────
var hrBuf=[];
var accepted=0, rejected=0;   // seen by this page (event ring + live), not since boot
var downSince=0, restartAt=0, polling=false;
var shareLog=[], lastShare=null, tz=0, saveStats=false;
var lastTs=null, lastEvT=0;
var alertLog=[], sysLog=[], prevConn=null, latency=null;
var currentView='overview', activePool='', lastWallet='', range='24h';
var histCache={}, hasDeviceHistory=null, hasTemp=false;
var fleet=[], fleetData={}, fleetBusy=false, selfIp=null, lastStatus=null;
var selfAdded=false, scanning=false, fleetLoaded=false, fleetPendingSelf=null;
var FLEET_MAX=32, otaBusy=false, lastSys=null;

var POOLS_FALLBACK=[
  {name:'public-pool.io',host:'public-pool.io',port:21496},
  {name:'nerdminers.org',host:'pool.nerdminers.org',port:3333},
  {name:'sethforprivacy.com',host:'pool.sethforprivacy.com',port:3333},
  {name:'solomining.de',host:'pool.solomining.de',port:3333},
  {name:'pyblock.xyz',host:'pool.pyblock.xyz',port:3333}
];
var VIEWS={overview:'Overview',fleet:'Fleet',device:'This miner',pools:'Pools',shares:'Shares',alerts:'Alerts',logs:'Logs'};
var RANGE_LBL={'1h':'hour','6h':'6 hours','24h':'24 hours','7d':'7 days','30d':'30 days'};
var VIEW_SUB={overview:'Live view of this miner',fleet:'All miners on your network',device:'Hardware, network and maintenance',pools:'Choose where this miner works',shares:'Answers from the pool',alerts:'What needs your attention',logs:'What this page has done'};
var OLD_VIEWS={workers:'device',stats:'overview'};   // bookmarks from earlier versions

// ── Utils ───────────────────────────────────────────────────────────────────
// Icon tile in one of the theme colours: ic('cpu','acc')
function svg(n){return '<svg class="i" viewBox="0 0 24 24" aria-hidden="true"><use href="#i-'+n+'"/></svg>';}
function ic(n,c){return '<span class="ic" style="--k:var(--'+c+')">'+svg(n)+'</span>';}
function el(id){return document.getElementById(id);}
function set(id,v){var e=el(id);if(e)e.textContent=v;}
function esc(s){return String(s).replace(/[&<>"']/g,function(c){
  return {'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c];});}
function fmtH(k){
  if(k>=1000)return (k/1000).toFixed(2)+' MH/s';
  if(k>=1)return k.toFixed(1)+' KH/s';
  return Math.round(k*1000)+' H/s';
}
function fmtHn(k){return k>=1000?(k/1000).toFixed(2):k.toFixed(1);}
function fmtHu(k){return k>=1000?'MH/s':'KH/s';}
function fmtB(b){
  if(b>=1048576)return (b/1048576).toFixed(1)+' MB';
  if(b>=1024)return Math.round(b/1024)+' KB';
  return b+' B';
}
function fmtN(n){return n?Number(n).toLocaleString():'0';}
function fmtUp(s){
  var d=Math.floor(s/86400),h=Math.floor((s%86400)/3600),m=Math.floor((s%3600)/60);
  if(d>0)return d+'d '+h+'h';
  if(h>0)return h+'h '+m+'m';
  return m+'m '+(s%60)+'s';
}
function fmtD(v){
  var n=parseFloat(v)||0;
  if(!n)return '0';
  if(n>=1e6)return (n/1e6).toFixed(2)+'M';
  if(n>=1e3)return (n/1e3).toFixed(2)+'K';
  if(n>=1)return n.toFixed(2);
  return n<1e-4?'under 0.0001':String(+n.toFixed(4));
}
function trunc(s,n){if(!s||s.length<=n)return s||'—';return s.slice(0,6)+'…'+s.slice(-6);}
function when(ts){
  var d=new Date(ts*1000),t=d.toLocaleTimeString([],{hour:'numeric',minute:'2-digit'});
  return d.toDateString()===new Date().toDateString()?t:d.toLocaleDateString([],{month:'short',day:'numeric'})+', '+t;
}
function nowT(){return new Date().toLocaleTimeString();}
function ago(ts){
  var s=Math.max(0,Math.round(Date.now()/1000-ts));
  if(s<60)return s+'s ago';
  if(s<3600)return Math.floor(s/60)+'m ago';
  if(s<86400)return Math.floor(s/3600)+'h ago';
  return Math.floor(s/86400)+'d ago';
}
function cvar(n){return getComputedStyle(document.documentElement).getPropertyValue(n).trim();}
var tTmr;
function toast(msg,type){
  var t=el('toast');
  t.textContent=msg;
  // Popover = top layer, so a toast is never hidden behind an open dialog.
  try{t.hidePopover();t.showPopover();}catch(e){}
  t.className='toast t-'+(type||'ok')+' show';
  clearTimeout(tTmr);
  tTmr=setTimeout(function(){t.classList.remove('show');},type==='err'?7000:4000);
}

// In-page confirm. Resolves true only when the named action button is pressed.
function ask(title,msg,yes,danger){
  return new Promise(function(done){
    var d=el('moAsk'),b=el('askY');
    set('askT',title);set('askM',msg);set('askY',yes);
    b.className='btn '+(danger?'btn-d':'btn-p');
    d.returnValue='';
    b.onclick=function(){d.close('yes');};
    d.onclose=function(){done(d.returnValue==='yes');};
    d.showModal();
  });
}

// ── Auth + fetch ────────────────────────────────────────────────────────────
var apiToken='';
try{apiToken=localStorage.getItem('nm_token')||'';}catch(e){}
// Filled from /api/status: is a password needed, and does ours work?
var auth={required:false,ok:true};
function authHdrs(h){h=h||{};if(apiToken)h['X-API-Token']=apiToken;return h;}
function setToken(t){
  t=(t||'').trim();
  if(t===apiToken)return;
  apiToken=t;
  try{t?localStorage.setItem('nm_token',t):localStorage.removeItem('nm_token');}catch(e){}
}
function on401(){
  // Stop sending a password that no longer works: the miner slows down
  // repeated wrong guesses, which would also block the next login.
  apiToken='';
  openLogin();
}
function openLogin(){
  var m=el('moLogin');
  if(m.open)return;
  closeM('moCfg');closeM('moOta');menu(false);
  clearBad(el('lPw'));el('lPw').value='';set('lMsg','This browser stays logged in until you log out.');
  m.showModal();
}
function login(e){
  e.preventDefault();
  var pw=el('lPw').value.trim(),btn=el('lBtn');
  if(!pw)return bad('lPw','Enter the password');
  btn.disabled=true;
  fetch('/api/config',{headers:{'X-API-Token':pw}}).then(function(r){
    if(r.ok){setToken(pw);location.reload();return;}
    bad('lPw',r.status===401?'Wrong password. Try again.':
      r.status===429?'Too many wrong tries. Wait a few seconds, then try again.':'The miner could not log you in (error '+r.status+').');
  }).catch(function(){bad('lPw','The miner did not answer. Try again.');})
    .then(function(){btn.disabled=false;});
}
function applyAuth(d){
  auth={required:!!d.auth_required,ok:d.authed!==false};
  if(auth.required&&!auth.ok)apiToken='';
  el('btnLogin').style.display=auth.required&&!auth.ok?'':'none';
  el('pwBanner').style.display=d.auth_required===false?'':'none';
}
// True (and asks for the password) when this browser may only look.
function locked(){
  if(auth.required&&!auth.ok){openLogin();return true;}
  return false;
}
async function postPassword(pw){
  var r=await api('/api/password',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({password:pw})});
  var d=await r.json();
  if(!d.success)throw new Error(d.error||('HTTP '+r.status));
}
function showPwState(isSet){
  set('cPwState',isSet?'On':'Not set');
  el('btnPwDel').style.display=isSet?'':'none';
  el('btnLogout').style.display=apiToken?'':'none';
}
async function pwSet(){
  var pw=el('cPw').value;
  if(!/^[\x21-\x7e]([\x20-\x7e]{6,62})[\x21-\x7e]$/.test(pw)){bad('cPw','Use 8 to 64 letters, digits or symbols, with no space at the start or end');return;}
  try{await postPassword(pw);setToken(pw);el('cPw').value='';toast('Password set','ok');showPwState(true);fetchStatus();}
  catch(e){bad('cPw','The password was not changed: '+e.message);}
}
async function pwRemove(){
  if(!await ask('Remove the password?','Anyone on your network will be able to change this miner.','Remove password',true))return;
  try{await postPassword('');setToken('');toast('Password removed','warn');showPwState(false);fetchStatus();}
  catch(e){toast('The password was not removed: '+e.message,'err');}
}
function logout(){setToken('');location.reload();}
function api(url,opts){
  opts=opts||{};opts.headers=authHdrs(opts.headers);
  return fetch(url,opts).then(function(r){if(r.status===401)on401();return r;});
}
function fetchT(url,ms,opts){
  var ctrl=('AbortController' in window)?new AbortController():null;
  var o=opts||{};
  // The password goes to this miner, and to others only when a request says so:
  // a LAN scan must not hand it to every device on the network.
  var own=url.charAt(0)==='/';
  if(own||o.sendAuth)o.headers=authHdrs(o.headers);
  if(ctrl)o.signal=ctrl.signal;
  var tmr=ctrl?setTimeout(function(){ctrl.abort();},ms):null;
  var done=function(){if(tmr)clearTimeout(tmr);};
  return fetch(url,o).then(function(r){done();if(r.status===401&&own&&!o.quiet)on401();return r;},function(e){done();throw e;});
}

// ── Theme ───────────────────────────────────────────────────────────────────
var THEMES=['aurora','classic','matrix','synthwave','nord'];
function currentTheme(){return document.documentElement.getAttribute('data-theme')||'aurora';}
function setTheme(t){
  if(THEMES.indexOf(t)<0)t='aurora';
  if(t==='aurora')document.documentElement.removeAttribute('data-theme');
  else document.documentElement.setAttribute('data-theme',t);
  try{localStorage.setItem('nm_theme',t==='aurora'?'':t);}catch(e){}
  document.querySelectorAll('.dd-i[data-theme]').forEach(function(b){
    b.classList.toggle('on',b.dataset.theme===t);
  });
  var s=el('cThemeSel');if(s)s.value=t;
  renderCharts();
}

// ── Navigation ──────────────────────────────────────────────────────────────
function nav(v){
  v=OLD_VIEWS[v]||v;
  if(!VIEWS[v])v='overview';
  currentView=v;
  document.querySelectorAll('a.nav-item').forEach(function(n){
    var on=n.dataset.v===v;
    n.classList.toggle('active',on);
    if(on)n.setAttribute('aria-current','page');else n.removeAttribute('aria-current');
  });
  document.querySelectorAll('.view').forEach(function(s){s.classList.toggle('on',s.id==='v-'+v);});
  set('pgT',VIEWS[v]);set('pgS',VIEW_SUB[v]);
  document.title=(v==='overview'?'':VIEWS[v]+' - ')+'NerdMiner';
  menu(false);
  window.scrollTo(0,0);
  renderCharts();
  if(v==='fleet'){renderFleet();fleetRefresh();}
  if(v==='pools')renderPools();
  if(v==='device')renderDevice();
}

// ── Chart engine ────────────────────────────────────────────────────────────
// Series come from GET /api/history when the firmware provides it (the proposed
// ring buffer); otherwise we fall back to what this tab has accumulated since
// it opened, and the badge says "client" so nobody mistakes it for real history.
function seriesFor(r){
  if(histCache[r]&&histCache[r].khs&&histCache[r].khs.length>1)return histCache[r];
  return {khs:hrBuf.slice(-MAX_HR),step:POLL/1000,client:true};
}
function loadHistory(r){
  if(hasDeviceHistory===false)return Promise.resolve();
  return fetchT('/api/history?range='+encodeURIComponent(r),3000)
    .then(function(x){if(!x.ok)throw 0;return x.json();})
    .then(function(j){
      if(!j||!Array.isArray(j.khs))throw 0;
      hasDeviceHistory=true;histCache[r]=j;renderCharts();
    })
    .catch(function(){if(hasDeviceHistory===null)hasDeviceHistory=false;});
}

function niceMax(v){
  if(v<=0)return 1;
  var e=Math.pow(10,Math.floor(Math.log10(v))),m=v/e;
  return (m<=1?1:m<=2?2:m<=4?4:m<=6?6:m<=8?8:10)*e;
}

// Draw an area+line chart into `svgId`. Returns the point geometry for tooltips.
var chartGeom={};
function drawChart(svgId,wrapId,data,ids){
  var svg=el(svgId),wrap=el(wrapId);
  if(!svg||!wrap)return;
  var W=wrap.clientWidth||620,H=wrap.clientHeight||240;
  svg.setAttribute('viewBox','0 0 '+W+' '+H);
  var padL=40,padB=24,padT=10;
  var cW=Math.max(10,W-padL-5),cH=Math.max(10,H-padB-padT);
  var acc=cvar('--acc'),pur=cvar('--pur'),bd=cvar('--bd'),mt=cvar('--mt');

  if(!data||data.length<2){
    svg.innerHTML='<text x="'+(W/2)+'" y="'+(H/2)+'" text-anchor="middle" fill="'+mt+
      '" font-size="13">Collecting the first readings</text>';
    chartGeom[svgId]=null;
    ['A','Hi','Lo','V'].forEach(function(k){var e=el(ids[k]);if(e)e.textContent='—';});
    return;
  }
  var hi=Math.max.apply(null,data),lo=Math.min.apply(null,data);
  var top=niceMax(hi*1.08)||1;
  var x=function(i){return padL+(i/(data.length-1))*cW;};
  var y=function(v){return padT+cH-(v/top)*cH;};

  var g='<defs><linearGradient id="cg" x2="0" y2="1"><stop stop-color="'+acc+'" stop-opacity=".42"/><stop offset="1" stop-color="'+acc+'" stop-opacity="0"/></linearGradient>'+
    '<linearGradient id="sg" gradientUnits="userSpaceOnUse" x1="'+padL+'" x2="'+W+'"><stop stop-color="'+pur+'"/><stop offset="1" stop-color="'+acc+'"/></linearGradient></defs>';
  // horizontal grid + y labels
  for(var i=0;i<=4;i++){
    var gy=(padT+cH*i/4).toFixed(1), gv=top*(1-i/4);
    g+='<line x1="'+padL+'" x2="'+W+'" y1="'+gy+'" y2="'+gy+'" stroke="'+bd+
       '" stroke-width="1" stroke-dasharray="3 5"/>';
    g+='<text x="'+(padL-8)+'" y="'+(+gy+4)+'" text-anchor="end" fill="'+mt+
       '" font-size="12">'+(gv>=1000?(gv/1000).toFixed(1)+'M':+gv.toFixed(1))+'</text>';
  }
  // smooth path (Catmull-Rom -> cubic bezier)
  var p='M'+x(0).toFixed(1)+','+y(data[0]).toFixed(1);
  for(var j=0;j<data.length-1;j++){
    var p0=data[Math.max(0,j-1)],p1=data[j],p2=data[j+1],p3=data[Math.min(data.length-1,j+2)];
    var c1x=x(j)+(x(j+1)-x(j))/6, c1y=y(p1)+(y(p2)-y(p0))/6;
    var c2x=x(j+1)-(x(j+1)-x(j))/6, c2y=y(p2)-(y(p3)-y(p1))/6;
    p+='C'+c1x.toFixed(1)+','+c1y.toFixed(1)+' '+c2x.toFixed(1)+','+c2y.toFixed(1)+' '+
       x(j+1).toFixed(1)+','+y(p2).toFixed(1);
  }
  var base=padT+cH;
  g+='<path d="'+p+'L'+x(data.length-1).toFixed(1)+','+base+'L'+padL+','+base+'Z" fill="url(#cg)"/>';
  g+='<path d="'+p+'" fill="none" stroke="url(#sg)" stroke-width="2.2" stroke-linejoin="round" stroke-linecap="round"/>';
  g+='<circle class="now" cx="'+(x(data.length-1)-1).toFixed(1)+'" cy="'+y(data[data.length-1]).toFixed(1)+'" r="4.5" fill="'+acc+'"/>';
  g+='<line id="'+svgId+'-hair" x1="0" x2="0" y1="'+padT+'" y2="'+base+'" stroke="'+acc+
     '" stroke-width="1" stroke-dasharray="3 3" opacity="0"/>';
  g+='<circle id="'+svgId+'-hd" r="4" fill="'+acc+'" stroke="'+cvar('--bg3')+'" stroke-width="2" opacity="0"/>';

  // x labels
  var s=seriesFor(range), step=s.step||300, n=data.length;
  for(var k=0;k<=4;k++){
    var idx=Math.round((n-1)*k/4);
    var secsAgo=(n-1-idx)*step;
    var lbl=secsAgo===0?'now':(secsAgo>=86400?Math.round(secsAgo/86400)+' d':
      secsAgo>=3600?Math.round(secsAgo/3600)+' h':Math.round(secsAgo/60)+' min');
    g+='<text x="'+x(idx).toFixed(1)+'" y="'+(H-6)+'" text-anchor="'+(k===4?'end':k?'middle':'start')+'" fill="'+mt+
       '" font-size="12">'+lbl+'</text>';
  }
  svg.innerHTML=g;
  chartGeom[svgId]={data:data,x:x,y:y,padL:padL,cW:cW,step:step,n:n};

  var avg=data.reduce(function(a,b){return a+b;},0)/n;
  set(ids.A,fmtH(avg));set(ids.Hi,fmtH(hi));set(ids.Lo,fmtH(lo));
  set(ids.V,'±'+(avg?((hi-lo)/2/avg*100).toFixed(1):'0')+'%');
  svg.setAttribute('aria-label','Hashrate over the last '+RANGE_LBL[range]+'. Average '+fmtH(avg)+
    ', highest '+fmtH(hi)+', lowest '+fmtH(lo)+'.');
}

function bindTip(svgId,wrapId,tipId,tvId,ttId){
  var wrap=el(wrapId);if(!wrap)return;
  function move(ev){
    var G=chartGeom[svgId];if(!G)return;
    var r=wrap.getBoundingClientRect();
    var cx=(ev.touches?ev.touches[0].clientX:ev.clientX)-r.left;
    var i=Math.round((cx-G.padL)/G.cW*(G.n-1));
    if(i<0||i>=G.n){hide();return;}
    var tip=el(tipId),hair=el(svgId+'-hair'),hd=el(svgId+'-hd');
    var px=G.x(i),py=G.y(G.data[i]);
    if(hair){hair.setAttribute('x1',px);hair.setAttribute('x2',px);hair.setAttribute('opacity','.55');}
    if(hd){hd.setAttribute('cx',px);hd.setAttribute('cy',py);hd.setAttribute('opacity','1');}
    var secsAgo=(G.n-1-i)*G.step;
    el(tvId).textContent=fmtH(G.data[i]);
    el(ttId).textContent=secsAgo<1?'now':(secsAgo<3600?Math.round(secsAgo/60)+' min ago':
      secsAgo<86400?(secsAgo/3600).toFixed(1)+' h ago':(secsAgo/86400).toFixed(1)+' d ago');
    tip.style.left=px+'px';tip.style.top=py+'px';tip.style.opacity='1';
  }
  function hide(){
    var tip=el(tipId),hair=el(svgId+'-hair'),hd=el(svgId+'-hd');
    if(tip)tip.style.opacity='0';
    if(hair)hair.setAttribute('opacity','0');
    if(hd)hd.setAttribute('opacity','0');
  }
  wrap.addEventListener('mousemove',move);
  wrap.addEventListener('mouseleave',hide);
  wrap.addEventListener('touchmove',move,{passive:true});
  wrap.addEventListener('touchend',hide);
}

function renderCharts(){
  if(currentView!=='overview')return;
  var s=seriesFor(range);
  el('chartSrc').hidden=!(s.client&&hasDeviceHistory===false);
  drawChart('hrSvg','chartWrap',s.khs,{A:'csA',Hi:'csHi',Lo:'csLo',V:'csV'});
}

// ── Current issues (rule-based, derived from live telemetry only) ───────────
function insights(){
  var d=lastStatus,out=[];
  if(!d)return out;
  function add(sev,t,x){out.push({sev:sev,t:t,d:x});}
  var tot=accepted+rejected,rejP=tot?rejected/tot*100:0,rssi=d.wifi_rssi||0;

  if(!(d.pool_connected&&d.pool_subscribed))
    add('red','Not connected to the pool','The miner keeps trying '+(d.pool_url||'the pool')+'. If this lasts more than a few minutes, test the connection or change pool.');
  else if(d.pool_backup)
    add('gold','Mining on the backup pool','The main pool is down. The miner goes back to it once it answers again.');
  if(hasTemp&&d.temp_c>=75)
    add('red','The chip is too hot: '+d.temp_c.toFixed(0)+' °C','Give the miner more airflow or move it away from other heat sources.');
  else if(hasTemp&&d.temp_c>=65)
    add('gold','The chip is warm: '+d.temp_c.toFixed(0)+' °C','Still within limits. Keep an eye on it if the case is closed.');
  if(rejP>5&&tot>=20)
    add('red',Math.round(rejP)+'% of recent shares were rejected','Usually the work reaches the pool too late. Try a pool closer to you.');
  if(d.total_heap&&d.free_heap/d.total_heap<.15)
    add('gold','Memory is low: '+fmtB(d.free_heap)+' free','This page may stop responding before mining does. Restarting the miner frees memory.');
  if(rssi&&rssi<-75)
    add('gold','Weak WiFi signal: '+rssi+' dBm','Weak WiFi causes dropped connections and late shares. Move the miner closer to your router.');
  if(d.wg_enabled&&d.wg_state==='failed')
    add('red','The VPN could not connect','Mining continues without it. Check the server port, the keys, and that your server lists this miner as a peer.');
  else if(d.wg_enabled&&d.wg_state==='connecting')
    add('gold','The VPN is connecting','If this stays, the miner may not have the correct time yet. It needs internet access to set its clock.');
  if(hrBuf.length>12){
    var r=hrBuf.slice(-12),avg=r.reduce(function(a,b){return a+b;},0)/r.length;
    var sw=avg?(Math.max.apply(null,r)-Math.min.apply(null,r))/avg:0;
    if(sw>.25)add('gold','Hashrate is unsteady','It moved by '+Math.round(sw*100)+'% in the last minute. Weak WiFi or heat are common causes.');
  }
  return out;
}
function issueRow(i){
  return '<div class="ins-i" style="--c:var(--'+i.sev+')">'+svg(i.sev==='grn'?'check':'warn')+'<div><div class="ins-t">'+esc(i.t)+'</div><div class="ins-d">'+esc(i.d)+'</div></div></div>';
}
var lastIssues=null;
function renderInsights(){
  var list=insights(),h=list.map(issueRow).join('');
  var top=list.filter(function(i){return i.sev==='red';})[0]||list[0];
  health(top?top.sev:'grn',!top?'Healthy':top.sev==='red'?'Needs attention':'Worth a look',top?top.t:'Mining normally');
  if(h===lastIssues)return;   // unchanged: leave the DOM (and any text selection) alone
  lastIssues=h;
  el('issues').innerHTML=h;
  el('insList').innerHTML=h||issueRow({sev:'grn',t:'Nothing needs attention',d:'The pool is connected, and memory and WiFi look good.'});
}
function health(sev,txt,sub){
  el('healthDot').style.background=el('healthDot').style.color='var(--'+sev+')';
  set('healthTxt',txt);set('healthSub',sub);
}

// ── Activity feed ───────────────────────────────────────────────────────────
var EV={
  share_accepted:{i:'check',c:'grn',t:'Share accepted'},
  share_rejected:{i:'x',c:'red',t:'Share rejected'},
  pool_disconnect:{i:'warn',c:'gold',t:'Pool disconnected'},
  pool_backup:{i:'warn',c:'gold',t:'Switched to the backup pool'},
  pool_main:{i:'plug',c:'grn',t:'Back on the main pool'},
  pool_connected:{i:'plug',c:'grn',t:'Pool connected'},
  block:{i:'block',c:'gold',t:'Block found'},
  info:{i:'act',c:'acc',t:'Event'}
};
var LOG_CAP=100;
function feedRow(e){
  var m=EV[e.kind]||EV.info;
  return '<div class="fe">'+ic(m.i,m.c)+
    '<div class="fe-b">'+esc(m.t)+(e.sub?'<div class="fe-d">'+esc(e.sub)+'</div>':'')+'</div>'+
    '<div class="fe-a">'+esc(ago(e.ts))+'</div></div>';
}
function emptyState(title,sub){
  return '<div class="empty"><span class="et">'+esc(title)+'</span><span class="es">'+esc(sub)+'</span></div>';
}
function renderFeed(){
  el('feed').innerHTML=alertLog.length?alertLog.slice(0,6).map(feedRow).join('')
    :emptyState('No activity yet','Shares and pool changes appear here as they happen.');
}
function pushEvent(kind,sub){addEvent(kind,sub,Date.now()/1000);renderFeed();renderAlerts();}
function addEvent(kind,sub,ts){
  alertLog.unshift({kind:kind,sub:sub||'',ts:ts});
  if(alertLog.length>LOG_CAP)alertLog.pop();
}
// Accepted shares are routine and have their own page, so they stay out of here.
function renderAlerts(){
  var l=alertLog.filter(function(a){return a.kind!=='share_accepted';});
  var bad=l.filter(function(a){return a.kind!=='pool_connected'&&a.kind!=='pool_main'&&a.kind!=='block';}).length;
  set('navAlerts',bad||'');
  el('alertList').innerHTML=l.length?l.map(feedRow).join('')
    :emptyState('No earlier alerts','Rejected shares and lost pool connections are listed here.');
}
function pushLog(msg,type){
  sysLog.unshift({t:nowT(),msg:msg,type:type||'inf'});
  if(sysLog.length>60)sysLog.pop();
  renderLogs();
}
function renderLogs(){
  var c=el('logList');if(!c)return;
  var col={ok:'grn',err:'red',warn:'gold',inf:'acc'};
  c.innerHTML=sysLog.map(function(l){
    return '<div class="fe">'+ic('term',col[l.type]||'acc')+
      '<div class="fe-b">'+esc(l.msg)+'</div><div class="fe-a">'+esc(l.t)+'</div></div>';
  }).join('');
}
// `best` is the miner's best difficulty at that moment: the firmware does not
// report the difficulty of each share.
function addShare(result,best,ts){
  if(result){
    if(result==='accepted'){accepted++;lastShare=ts;}else rejected++;
    shareLog.unshift({ts:ts,r:result,d:fmtD(best)});
    if(shareLog.length>50)shareLog.pop();
  }
  el('sTbody').innerHTML=shareLog.length?shareLog.map(function(s){
    return '<tr><td>'+esc(when(s.ts))+'</td><td class="'+(s.r==='accepted'?'pa':'pj')+'">'+
      (s.r==='accepted'?'Accepted':'Rejected')+'</td><td class="vb">'+esc(s.d)+'</td></tr>';
  }).join(''):'<tr><td colspan="3">'+emptyState('No shares yet','A share appears here when the pool answers it.')+'</td></tr>';
}

// ── Pool distribution (real, from fleet peers) ──────────────────────────────
function renderPoolBars(){
  var by={},tot=0;
  fleet.forEach(function(h){
    var r=fleetData[h];
    if(!r||!r.ok||!r.d)return;
    var k=r.d.pool_url||'No pool set',v=r.d.hashrate_khs||0;
    by[k]=(by[k]||0)+v;tot+=v;
  });
  var keys=Object.keys(by).sort(function(a,b){return by[b]-by[a];}),off=0,g='',cols=['acc','pur','gold','blu','grn'];
  el('poolBarsCard').style.display=keys.length?'':'none';
  el('poolBars').innerHTML=keys.map(function(k,i){
    var f=tot?by[k]/tot:0,c='var(--'+cols[i%5]+')',L=106.8,n=Math.max(0,f*L-(keys.length>1?1:0));
    g+='<circle cx="21" cy="21" r="17" style="stroke:'+c+'" stroke-dasharray="'+n+' '+(L-n)+'" stroke-dashoffset="'+(-off)+'"/>';
    off+=f*L;
    return '<div style="--k:'+c+'"><i></i><span>'+esc(k)+'</span><b>'+Math.round(f*100)+'%</b><span class="sub" style="flex:none;min-width:80px;text-align:right">'+fmtH(by[k])+'</span></div>';
  }).join('');
  el('donut').innerHTML=g;set('dnN',keys.length);set('dnL',keys.length===1?'pool':'pools');
}
function renderPools(){
  var list=knownPools.slice(),i=activePool.lastIndexOf(':');
  function key(p){return p.host+':'+p.port;}
  if(i>0&&!list.some(function(p){return key(p)===activePool;}))
    list.unshift({name:activePool.slice(0,i),host:activePool.slice(0,i),port:activePool.slice(i+1)});
  el('poolBody').innerHTML=list.map(function(p){
    return '<tr><td><b>'+esc(p.name||p.host)+'</b><span class="sub po">'+esc(key(p))+'</span></td>'+
      '<td class="hm">'+esc(p.host)+'</td><td class="hm">'+esc(p.port)+'</td><td class="hm">'+(p.has_api?'Yes':'No')+'</td>'+
      '<td>'+(key(p)===activePool?'<span class="pa">In use</span>'
        :'<button class="btn" aria-label="Switch to '+esc(p.name||p.host)+'" data-pool="'+esc(key(p))+'">Switch</button>')+'</td></tr>';
  }).join('');
}
function renderDevice(){
  if(!lastStatus)return;
  var d=lastStatus,s=lastSys||{},used=d.total_heap?Math.round((1-d.free_heap/d.total_heap)*100)+'% of '+fmtB(d.total_heap):'—';
  function card(t,i,c,rows){
    return '<article class="card"><div class="ph"><h2>'+ic(i,c)+t+'</h2></div>'+rows.map(function(r){
      return '<div class="pr"><span class="pr-k">'+r[0]+'</span><span class="pr-v">'+esc(r[1]||'—')+'</span></div>';}).join('')+'</article>';
  }
  el('devRows').innerHTML=card('Hardware','cpu','acc',[
      ['Board',d.board||d.chip],
      ['Chip',(s.chip_model||d.chip||'')+(s.cpu_freq_mhz?', '+s.cpu_freq_mhz+' MHz':'')],
      ['Flash size',s.flash_size&&fmtB(s.flash_size)],
      ['Memory used',used]].concat(hasTemp?[['Chip temperature',d.temp_c.toFixed(1)+' °C']]:[],[
      ['Firmware',d.firmware]]))+
    card('Network','wifi','grn',[
      ['Name',d.hostname],['IP address',d.ip],['WiFi network',d.wifi_ssid],
      ['Signal',(d.wifi_rssi||0)+' dBm, '+rssiQual(d.wifi_rssi||-100)[0].toLowerCase()],
      ['VPN',d.wg_enabled?({up:'Connected',connecting:'Connecting',failed:'Failed'}[d.wg_state]||d.wg_state):'Off'],
      ['Response time',latency==null?'':latency+' ms']])+
    card('Mining','act','pur',[
      ['Hashes tried',fmtN(d.total_mhashes)+' million'],['Jobs from pool',fmtN(d.templates)],
      ['32-bit shares',fmtN(d.shares)],['Best difficulty',fmtD(d.best_diff)],
      ['Blocks found',fmtN(d.valids)],['Uptime',fmtUp(d.uptime||0)]]);
}
// 0 to 100: pool 45, VPN 10, WiFi, memory and recent shares 15 each.
function healthScore(d){
  var r=d.wifi_rssi||-100,m=d.total_heap?d.free_heap/d.total_heap:0,n=accepted+rejected,p=n?rejected/n:0;
  return (d.pool_connected&&d.pool_subscribed?45:0)+(!d.wg_enabled||d.wg_state==='up'?10:d.wg_state==='connecting'?5:0)+
    (r>=-67?15:r>=-75?10:3)+(m>=.35?15:m>=.25?11:m>=.15?7:2)+(n<5||p<=.02?15:p<=.05?12:p<=.1?8:0);
}
function rssiQual(r){
  if(r>=-55)return ['Excellent'];
  if(r>=-67)return ['Good'];
  if(r>=-75)return ['Fair'];
  return ['Weak'];
}

// ── Apply status ────────────────────────────────────────────────────────────
function applyStatus(d){
  applyAuth(d);
  el('backupBadge').style.display=d.pool_backup?'':'none';
  var khs=d.hashrate_khs||0;
  linkUp();
  hrBuf.push(khs);if(hrBuf.length>MAX_HR)hrBuf.shift();
  hasTemp=(typeof d.temp_c==='number');
  el('kTempCard').style.display=hasTemp?'':'none';

  set('kHash',fmtHn(khs));set('kHashU',fmtHu(khs));
  set('kUp',fmtUp(d.uptime||0));set('kUpS2','since '+when(Date.now()/1000-(d.uptime||0)));
  set('kAcc',fmtN(d.shares));set('kBlk',fmtN(d.valids));
  if(hasTemp){set('kTemp',d.temp_c.toFixed(1)+' °C');set('kTempS',d.temp_c>=75?'too hot':d.temp_c>=65?'warm':'normal for this chip');}
  var fh=d.free_heap||0,th=d.total_heap||1,hp=healthScore(d),hc='var(--'+(hp>=80?'grn':hp>=55?'gold':'red')+')';
  set('kHeap',fmtB(fh));set('kHeapS',Math.round(fh/th*100)+'% of '+fmtB(th));
  set('hMem',Math.round(100-fh/th*100)+'%');el('hMemB').style.width=100-fh/th*100+'%';
  set('gNum',hp+'%');el('gNum').style.color=hc;
  var ga=el('gArc').style;ga.stroke=ga.color=hc;ga.strokeDashoffset=106.8*(1-hp/100);
  set('hTpl',fmtN(d.templates));set('hIp',d.ip||'—');set('hLat',latency==null?'—':latency+' ms');

  // events — the read-and-clear latches. Lossy by construction: another open
  // tab that polls first consumes them. /api/events fixes this when present.
  if(!hasEvents){
    if(d.ev_share_accepted){addShare('accepted',d.best_diff,Date.now()/1000);pushEvent('share_accepted');}
    if(d.ev_share_rejected){addShare('rejected',d.best_diff,Date.now()/1000);pushEvent('share_rejected');}
    if(d.ev_pool_disconnect){pushEvent('pool_disconnect',d.pool_url);pushLog('Pool connection lost','warn');}
  }

  var tot=accepted+rejected;
  set('kRej',rejected);set('kRejS',tot?'of the last '+tot+' shares':'no recent shares');
  set('kAccS',tot?(accepted/tot*100).toFixed(rejected?1:0)+'% accepted lately':'difficulty 1 or higher');
  set('verBadge',d.firmware||'unknown');
  set('otaV',d.firmware||'unknown');set('otaB',d.board||d.chip||'this board');
  document.querySelectorAll('.ab[data-act=ota]').forEach(function(b){
    b.disabled=d.ota===false;
    if(d.ota===false)b.querySelector('.sub').textContent='Only over USB on this board';
  });

  var ok=d.pool_connected&&d.pool_subscribed;
  conn(ok?'ok':'err',ok?'Mining':'No pool');
  if(prevConn!==null&&prevConn!==ok&&ok){pushEvent('pool_connected',d.pool_url);pushLog('Pool connected','ok');}
  prevConn=ok;
  set('tbHost',d.hostname||'NerdMiner');

  var vb=el('vpnBadge');
  if(vb){
    if(d.wg_enabled){
      var st=d.wg_state||(d.wg_connected?'up':'connecting');
      var tt={up:'connected',connecting:'connecting',failed:'failed'};
      vb.style.display='';
      vb.className='badge '+(st==='up'?'b-vpn':st==='connecting'?'b-warn':'b-err');
      set('vpnSt',' '+(tt[st]||st));
    }else vb.style.display='none';
    set('hVpn',d.wg_enabled?{up:'On',connecting:'Connecting',failed:'Failed'}[st]||st:'Off');
  }

  set('ppName',d.pool_url||'No pool set');set('ppUrl',(d.pool_url||'—')+(d.pool_port?':'+d.pool_port:''));
  el('ppSt').className='badge b-'+(ok?'ok':'err');set('ppSt',ok?'Connected':'Disconnected');
  set('ppLs',lastShare?ago(lastShare):'none seen yet');set('ppDf',fmtD(d.best_diff));
  // Stratum user is "<wallet>.<worker>".
  var w=String(d.wallet||''),dot=w.lastIndexOf('.');
  set('ppWk',dot>0?w.slice(dot+1):w?'not set':'log in to see');
  set('ppWa',w?trunc(dot>0?w.slice(0,dot):w,12):'log in to see');

  var sv=(d.pool_url||'')+':'+(d.pool_port||'');
  if(sv!==activePool){activePool=sv;renderPools();}
  var opt=el('poolSel').querySelector('option[value="'+sv+'"]');
  if(opt)el('poolSel').value=sv;

  set('hRssiQ',rssiQual(d.wifi_rssi||-100)[0]);set('hRssi',(d.wifi_rssi||0)+' dBm');

  lastWallet=d.wallet||lastWallet;
  selfIp=d.ip||selfIp;
  lastStatus=d;
  renderInsights();
  if(currentView==='device')renderDevice();
  trend();
  renderCharts();

  if(d.ip&&d.ip!=='0.0.0.0'&&!selfAdded){
    selfAdded=true;
    if(!fleetLoaded)fleetPendingSelf=d.ip;
    else if(fleet.indexOf(d.ip)<0){fleet.push(d.ip);fleetCache();if(auth.ok)fleetMutate([d.ip],[]);}
  }
  lastTs=new Date();updateFooter();
}

// Compare with the 1h ring's oldest point, or say nothing.
function trend(){
  var h=histCache['1h'],k=h&&h.khs,a=k&&k.length>10&&k.slice(0,5).reduce(function(x,y){return x+y;},0)/5;
  if(!a||!lastStatus)return;
  var p=((lastStatus.hashrate_khs||0)-a)/a*100,m=Math.round(k.length*h.step/60);
  m=m>55?'hour':m+' minutes';
  set('kHashD',Math.abs(p)<2?'Steady over the last '+m:(p>0?'Up ':'Down ')+Math.abs(p).toFixed(0)+'% in the last '+m);
}
function applySystem(d){
  lastSys=d;
  set('hChip',d.chip_model||d.chip||'—');set('hCpu',d.cpu_freq_mhz?d.cpu_freq_mhz+' MHz':'chip');set('hFlash',d.flash_size?fmtB(d.flash_size):'—');
  if(currentView==='device')renderDevice();}
function updateFooter(){
  if(!lastTs)return;
  set('ftL','Updated '+ago(lastTs.getTime()/1000));
  if(downSince)linkNote();
}

// ── Connection to the miner itself ──────────────────────────────────────────
function conn(c,t){el('connBadge').className='badge b-'+c;set('connTxt',t);}
function linkUp(){
  if(!downSince&&!restartAt)return;
  if(restartAt&&!downSince&&Date.now()-restartAt<15000)return;   // has not gone down yet
  if(restartAt)toast('The miner is back online');
  downSince=restartAt=0;
  document.body.classList.remove('stale');
  linkNote();
}
function linkDown(){
  if(!downSince)downSince=Date.now();
  document.body.classList.add('stale');
  conn(restartAt?'warn':'err',restartAt?'Restarting':'Offline');
  health(restartAt?'gold':'red',restartAt?'Restarting':'Offline','Showing the last reading');
  linkNote();
}
function restarting(){restartAt=Date.now();linkNote();}
var noteTxt='';
function linkNote(){
  var n=null;
  if(restartAt&&Date.now()-restartAt<90000)n={sev:'gold',t:'The miner is restarting',d:'This page reconnects by itself, usually within a minute.'};
  else if(downSince)n={sev:'red',t:'Can\'t reach the miner',d:(lastTs?'The numbers below are from '+when(lastTs.getTime()/1000)+'. ':'')+
    'Check that it has power and is on the same WiFi network. This page keeps trying.'};
  var h=n?issueRow(n):'';
  if(h!==noteTxt){noteTxt=h;el('linkNote').innerHTML=h;}
}

// ── Polling ─────────────────────────────────────────────────────────────────
var hasEvents=false;
function fetchStatus(){
  if(polling)return Promise.resolve();
  polling=true;
  var t0=performance.now();
  return fetchT('/api/status',8000,{quiet:true}).then(function(r){
    if(!r.ok)throw new Error(r.status);
    latency=Math.round(performance.now()-t0);
    return r.json();
  }).then(applyStatus).catch(linkDown).then(function(){polling=false;});
}
function fetchSystem(){
  return api('/api/system').then(function(r){if(!r.ok)throw 0;return r.json();}).then(applySystem).catch(function(){});
}
// Proposed /api/events: an append-only ring, so no browser can consume another's
// events. Falls back silently to the read-and-clear latches when absent.
function fetchEvents(){
  return fetchT('/api/events?since='+lastEvT,2500).then(function(r){if(!r.ok)throw 0;return r.json();})
    .then(function(list){
      if(!Array.isArray(list))throw 0;
      hasEvents=true;
      list.forEach(function(e){
        lastEvT=Math.max(lastEvT,e.t);
        if(e.kind==='share_accepted')addShare('accepted',e.diff,e.t);
        if(e.kind==='share_rejected')addShare('rejected',e.diff,e.t);
        addEvent(e.kind,'',e.t);
      });
      if(list.length)renderAlerts();
      renderFeed();
    }).catch(function(){});
}
// ── Fleet ───────────────────────────────────────────────────────────────────
var knownPools=POOLS_FALLBACK.slice();
function fleetValid(h){return typeof h==='string'&&/^[A-Za-z0-9.\-]+(:\d{1,5})?$/.test(h);}
function fleetCache(){try{localStorage.setItem('nm_fleet',JSON.stringify(fleet));}catch(e){}}

var fleetQueue=Promise.resolve();
function fleetMutate(adds,removes){
  fleetQueue=fleetQueue.then(function(){
    return api('/api/fleet',{method:'POST',headers:{'Content-Type':'application/json'},
        body:JSON.stringify({add:adds||[],remove:removes||[]})})
      .then(function(r){if(!r.ok)throw new Error('HTTP '+r.status);return r.json();})
      .then(function(d){
        if(d&&Array.isArray(d.hosts)){fleet=d.hosts;fleetCache();renderFleet();}
        if(d&&d.truncated)toast('The list holds '+FLEET_MAX+' miners, so some were not saved','warn');
      })
      .catch(function(e){
        toast('Could not save the list on the miner. The change is kept in this browser only.','err');
        pushLog('Fleet sync failed: '+e.message,'warn');
      });
  });
  return fleetQueue;
}
function fleetLoad(){
  var local=[];
  try{local=JSON.parse(localStorage.getItem('nm_fleet')||'[]');}catch(e){local=[];}
  if(!Array.isArray(local))local=[];
  local=local.filter(fleetValid).slice(0,FLEET_MAX);
  fleet=local.slice();
  if(fleet.length)renderFleet();
  fetchT('/api/fleet',4000,{quiet:true})
    .then(function(r){if(!r.ok)throw 0;return r.json();})
    .then(function(arr){
      if(Array.isArray(arr)){fleet=arr;fleetCache();}
      else if(arr===null&&local.length&&auth.ok)return fleetMutate(local,[]);
    })
    .catch(function(){})
    .then(fleetSyncDone,fleetSyncDone);
}
function fleetSyncDone(){
  fleetLoaded=true;
  if(fleetPendingSelf&&fleet.indexOf(fleetPendingSelf)<0){
    fleet.push(fleetPendingSelf);fleetCache();if(auth.ok)fleetMutate([fleetPendingSelf],[]);
  }
  fleetPendingSelf=null;
  renderFleet();
  if(currentView==='fleet')fleetRefresh();
}
function renderFleet(){
  var body=el('fleetBody');if(!body)return;
  if(!fleet.length){
    body.innerHTML='<tr><td colspan="9">'+emptyState('No miners yet',
      'Scan your network, or add a miner by its IP address.')+'</td></tr>';
    set('flOnline','0');set('flOf','');set('flHash',fmtH(0));set('flShares','0');
    renderPoolBars();
    return;
  }
  var online=0,totHash=0,totShares=0;
  var selfBuild=String((lastStatus&&lastStatus.build)||'');
  body.innerHTML=fleet.map(function(host){
    var res=fleetData[host];
    var d=res&&res.ok&&res.d;
    var name=(d&&d.hostname)||host;
    var rm='<td><button class="lnk-x" aria-label="Remove '+esc(name)+'" title="Remove" data-host="'+esc(host)+'">✕</button></td>';
    if(d){
      online++;
      var khs=d.hashrate_khs||0;totHash+=khs;totShares+=(d.shares||0);
      var ok=d.pool_connected&&d.pool_subscribed;
      var b=String(d.build||''),old=selfBuild&&b&&b!==selfBuild;
      return '<tr><td><a href="http://'+esc(host)+'/" target="_blank" rel="noopener" class="fl-link">'+esc(name)+'</a>'+
        '<span class="sub'+(res.self?'':' po')+'">'+(res.self?'This miner':esc(d.ip||host))+'</span></td>'+
        '<td class="hm">'+esc(d.ip||host)+'</td>'+
        '<td class="'+(ok?'pa':'pj')+'">'+(ok?'Mining':'No pool')+'</td>'+
        '<td>'+fmtH(khs)+'</td><td class="hm">'+fmtN(d.shares)+'</td><td class="hm vb">'+fmtD(d.best_diff)+'</td>'+
        '<td class="hm">'+fmtUp(d.uptime||0)+'</td>'+
        '<td class="hm">'+esc(d.firmware||b||'—')+(old?'<span class="sub">differs from this miner</span>':'')+'</td>'+rm+'</tr>';
    }
    return '<tr><td>'+esc(host)+'</td><td class="hm">'+esc(host)+'</td><td'+(res?' class="pj">Offline':'>Checking')+'</td>'+
      '<td>—</td><td class="hm">—</td><td class="hm">—</td><td class="hm">—</td><td class="hm">—</td>'+rm+'</tr>';
  }).join('');

  set('flOnline',String(online));set('flOf','of '+fleet.length+(fleet.length===1?' miner':' miners'));set('flHash',fmtH(totHash));set('flShares',fmtN(totShares));
  renderPoolBars();
}
function fleetRemove(host){
  if(locked())return;
  delete fleetData[host];
  fleet=fleet.filter(function(h){return h!==host;});
  fleetCache();renderFleet();fleetMutate([],[host]);
}
function fleetAdd(host){
  if(locked())return;
  host=(host||'').trim().replace(/^https?:\/\//,'').replace(/\/.*$/,'');
  if(!host){toast('Enter an IP address or hostname first','err');return;}
  if(!fleetValid(host)){toast('That is not an IP address or hostname. Try something like 192.168.1.50','err');return;}
  if(fleet.indexOf(host)>=0){toast('That miner is already in the list','warn');el('fleetInput').value='';return;}
  if(fleet.length>=FLEET_MAX){toast('The list is full ('+FLEET_MAX+' miners). Remove one first.','err');return;}
  fleet.push(host);fleetCache();renderFleet();fleetRefresh();fleetMutate([host],[]);
}
function fleetPoll(host){
  if(selfIp&&host===selfIp&&lastStatus)return Promise.resolve({host:host,ok:true,d:lastStatus,self:true});
  return fetchT('http://'+host+'/api/status',2500)
    .then(function(r){if(!r.ok)throw 0;return r.json();})
    .then(function(d){return {host:host,ok:true,d:d,self:(host===selfIp)};})
    .catch(function(){return {host:host,ok:false,d:null};});
}
function fleetRefresh(){
  if(!fleet.length){renderFleet();return;}
  if(fleetBusy||otaBusy)return;
  fleetBusy=true;
  Promise.all(fleet.map(fleetPoll)).then(function(results){
    results.forEach(function(res){fleetData[res.host]=res;});
    fleetBusy=false;renderFleet();
  }).catch(function(){fleetBusy=false;});
}
function deriveSubnet(){
  var ip=(lastStatus&&lastStatus.ip)||selfIp||'';
  if(!/^\d+\.\d+\.\d+\.\d+$/.test(ip))return null;
  return ip.split('.').slice(0,3).join('.');
}
function scanProbe(ip){
  return fetchT('http://'+ip+'/api/status',1200)
    .then(function(r){if(!r.ok)throw 0;return r.json();})
    .then(function(d){return (d&&typeof d.hashrate_khs!=='undefined'&&typeof d.pool_subscribed!=='undefined')?ip:null;})
    .catch(function(){return null;});
}
async function fleetScan(){
  if(scanning||otaBusy||locked())return;
  scanning=true;
  var btn=el('fleetScanBtn');if(btn){btn.disabled=true;btn.textContent='Scanning…';}
  var found=0,newHosts=[];
  function consider(h){
    if(!fleetValid(h))return;
    found++;
    if(fleet.indexOf(h)<0&&newHosts.indexOf(h)<0&&fleet.length+newHosts.length<FLEET_MAX)newHosts.push(h);
  }
  var viaMdns=false;
  try{
    var r=await api('/api/discover');
    if(r.ok){
      var d=await r.json();
      if(Array.isArray(d)&&d.length){
        viaMdns=true;
        d.forEach(function(m){if(m&&m.ip)consider(m.ip+(m.port&&m.port!==80?':'+m.port:''));});
      }
    }
  }catch(e){}
  if(!viaMdns){
    var subnet=deriveSubnet();
    if(!subnet){
      toast('Could not work out your network address. Add a miner by IP instead.','err');
      scanning=false;if(btn){btn.disabled=false;btn.textContent='Scan network';}
      return;
    }
    toast('Checking every address on your network. This can take a minute.','warn');
    var ips=[];for(var i=1;i<=254;i++)ips.push(subnet+'.'+i);
    var CONC=24;
    for(var s=0;s<ips.length;s+=CONC){
      var res=await Promise.all(ips.slice(s,s+CONC).map(scanProbe));
      res.forEach(function(ip){if(ip)consider(ip);});
      if(btn)btn.textContent='Scanning… '+Math.min(ips.length,s+CONC)+'/254';
    }
  }
  var added=newHosts.length;
  if(added){fleet=fleet.concat(newHosts);fleetCache();fleetMutate(newHosts,[]);}
  if(btn){btn.disabled=false;btn.textContent='Scan network';}
  scanning=false;
  toast(added?'Added '+added+' miner'+(added===1?'':'s'):found?'No new miners found':'No other miners found. Check they are on this WiFi network.',found?'ok':'warn');
  pushLog((viaMdns?'mDNS discovery':'LAN scan')+': '+found+' miner(s) found','ok');
  renderFleet();fleetRefresh();
}
function isSelfHost(h){
  h=String(h||'').toLowerCase();
  if(!h)return false;
  if(selfIp&&selfIp!=='0.0.0.0'&&(h===selfIp||h===selfIp+':80'))return true;
  var hn=String((lastStatus&&lastStatus.hostname)||'').toLowerCase();
  return !!hn&&(h===hn||h===hn+'.local'||h===hn+'.local:80');
}
async function fleetRestartAll(){
  if(otaBusy||scanning||locked())return;
  if(!fleet.length){toast('No miners in fleet','warn');return;}
  if(!await ask('Restart '+(fleet.length===1?'1 miner':'all '+fleet.length+' miners')+'?','They stop mining for a few seconds while they restart.','Restart all',true))return;
  var btn=el('fleetRestartBtn');if(btn)btn.disabled=true;
  var self=fleet.filter(isSelfHost)[0]||null;
  var others=fleet.filter(function(h){return !isSelfHost(h);});
  var ok=0,fail=0;
  await Promise.all(others.map(function(h){
    return fetchT('http://'+h+'/api/restart',4000,{method:'POST',sendAuth:true})
      .then(function(r){if(r.ok)ok++;else fail++;}).catch(function(){fail++;});
  }));
  var msg=others.length?'Restarted '+ok+' of '+others.length+' other miner'+(others.length===1?'':'s'):'Restarting this miner';
  pushLog('Fleet restart: '+msg,fail?'warn':'ok');
  if(self){try{await api('/api/restart',{method:'POST'});restarting();}catch(e){}}
  toast(msg,fail?'warn':'ok');
  if(btn)btn.disabled=false;
}

// ── OTA ─────────────────────────────────────────────────────────────────────
function otaErr(m){bad('otaFile',m);}
function fwValid(f){
  if(!/\.bin$/i.test(f.name)){otaErr('Choose a file that ends in .bin');return false;}
  if(f.size<102400){otaErr('That file is too small to be NerdMiner firmware');return false;}
  if(/factory/i.test(f.name)){otaErr('That is a factory image. Choose the file named firmware.bin instead.');return false;}
  return true;
}
function otaUpload(url,file,onProg){
  return new Promise(function(resolve){
    var xhr=new XMLHttpRequest();
    xhr.open('POST',url);
    if(apiToken)xhr.setRequestHeader('X-API-Token',apiToken);
    xhr.timeout=180000;
    if(xhr.upload)xhr.upload.onprogress=function(e){
      if(e.lengthComputable)onProg(Math.round(e.loaded/e.total*100),e.loaded,e.total);
    };
    xhr.onload=function(){
      if(xhr.status===401)on401();
      var d=null;try{d=JSON.parse(xhr.responseText);}catch(e){}
      if(xhr.status===200&&d&&d.success)resolve({ok:true});
      else resolve({ok:false,err:String((d&&d.error)||('HTTP '+xhr.status))});
    };
    xhr.onerror=function(){resolve({ok:false,err:'unreachable'});};
    xhr.ontimeout=function(){resolve({ok:false,err:'timed out'});};
    var fd=new FormData();
    fd.append('firmware',file,file.name||'firmware.bin');
    xhr.send(fd);
  });
}
async function startOta(){
  var fi=el('otaFile');
  if(!fi.files.length){otaErr('Choose a file first');return;}
  var file=fi.files[0];
  if(!fwValid(file))return;
  var w=el('otaW'),fill=el('otaFill'),msg=el('otaMsg');
  w.style.display='block';fill.style.width='0';
  otaBusy=true;el('otaGo').disabled=true;
  try{
    var res=await otaUpload('/api/ota',file,function(p,loaded,total){
      fill.style.width=p+'%';
      msg.textContent=p<100?'Uploading, '+p+'%. Keep the miner powered on.':'Installing. Keep the miner powered on.';
    });
    if(res.ok){otaBusy=false;closeM('moOta');restarting();toast('Firmware installed');}
    else{msg.textContent='';w.style.display='none';otaErr('The update failed: '+res.err+'. The miner still has its old firmware.');}
  }finally{otaBusy=false;el('otaGo').disabled=false;}
}

// ── Config ──────────────────────────────────────────────────────────────────
async function loadPools(){
  try{var r=await api('/api/pools');if(r.ok){var j=await r.json();if(Array.isArray(j)&&j.length)knownPools=j;}}catch(e){}
  var sel=el('poolSel');if(!sel)return;
  sel.innerHTML='<option value="">Switch pool</option>'+knownPools.map(function(p){
    return '<option value="'+esc(p.host+':'+p.port)+'">'+esc(p.name||p.host)+'</option>';
  }).join('');
  if(activePool)sel.value=activePool;
  renderPools();
}
async function switchPool(v){
  if(!v)return;
  if(locked()){el('poolSel').value=activePool||'';return;}
  var i=v.lastIndexOf(':'),host=v.slice(0,i),port=parseInt(v.slice(i+1))||3333;
  if(!await ask('Switch to '+host+'?','The new pool is saved and the miner restarts.','Switch and restart')){
    el('poolSel').value=activePool||'';return;
  }
  try{
    var cfgR=await api('/api/config');
    if(!cfgR.ok)throw new Error('settings could not be read (HTTP '+cfgR.status+')');
    var cfg=await cfgR.json();
    var wallet=((cfg.wallet||lastWallet||'')+'').trim();
    if(!wallet){toast('Set your wallet address in Settings first','err');el('poolSel').value=activePool||'';return;}
    var body={wallet:wallet,pool_url:host,pool_port:port,pool_pass:cfg.pool_pass||'x',
      timezone:(cfg.timezone!=null?cfg.timezone:tz),save_stats:!!cfg.save_stats};
    var r=await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});
    var d=await r.json();
    if(d.success){restarting();pushLog('Pool switched to '+host+':'+port,'ok');}
    else{toast('Could not switch pool: '+(d.error||'no reason given'),'err');el('poolSel').value=activePool||'';}
  }catch(e){toast('Could not reach the miner. The pool was not changed.','err');el('poolSel').value=activePool||'';}
}
// Mark a field as wrong: message under it, section opened, focus moved there.
function bad(id,msg){
  var f=el(id),box=f.closest('details'),e=document.createElement('div');
  if(box)box.open=true;
  clearBad(f);
  e.className='err';e.id=id+'E';e.textContent=msg;
  f.after(e);
  f.setAttribute('aria-invalid','true');f.setAttribute('aria-describedby',e.id);
  f.focus();
}
function clearBad(f){
  var e=f.id&&el(f.id+'E');
  if(e){e.remove();f.removeAttribute('aria-invalid');f.removeAttribute('aria-describedby');}
}
async function loadCfg(){
  el('cThemeSel').value=currentTheme();
  try{
    var r=await fetchT('/api/config',6000,{quiet:true});if(!r.ok)throw 0;
    var d=await r.json();
    el('cWallet').value=d.wallet||'';el('cUrl').value=d.pool_url||'';
    el('cPort').value=d.pool_port||'';el('cPass').value=d.pool_pass||'';
    el('cTz').value=d.timezone||0;el('cSave').checked=!!d.save_stats;
    el('cBUrl').value=d.backup_pool_url||'';el('cBPort').value=d.backup_pool_port||'';
    showPwState(d.has_password);
    tz=d.timezone||0;saveStats=!!d.save_stats;
    el('cAlUrl').value=d.alert_url||'';
    if(d.alert_service)el('cAlSvc').value=d.alert_service;
    if('wg_enabled' in d){
      el('wgSection').style.display='block';
      el('cWgEn').checked=!!d.wg_enabled;
      el('cWgIp').value=d.wg_local_ip||'';
      el('cWgEp').value=d.wg_endpoint||'';
      el('cWgPort').value=d.wg_port||51820;
      el('cWgPub').value=d.wg_peer_public_key||'';
      el('cWgPriv').value='';el('cWgPsk').value='';el('cWgPskClear').checked=false;
      set('cWgPkState',d.wg_has_privkey?'(saved)':'(not set)');
      set('cWgPskState',d.wg_has_psk?'(saved)':'(optional)');
    }else el('wgSection').style.display='none';
    set('cMsg','');el('cSaveBtn').disabled=false;
  }catch(e){set('cMsg','Could not load the settings. Close this and try again.');}
}
async function saveCfg(){
  var body={wallet:el('cWallet').value.trim(),pool_url:el('cUrl').value.trim(),
    pool_port:parseInt(el('cPort').value)||21496,pool_pass:el('cPass').value.trim(),
    timezone:parseInt(el('cTz').value)||0,save_stats:el('cSave').checked,
    backup_pool_url:el('cBUrl').value.trim(),backup_pool_port:parseInt(el('cBPort').value)||3333,
    alert_url:el('cAlUrl').value.trim(),alert_service:el('cAlSvc').value};
  if(!body.wallet)return bad('cWallet','Enter your Bitcoin wallet address');
  if(body.wallet.length<26)return bad('cWallet','That address is too short. Check that you copied all of it.');
  if(body.backup_pool_port<1||body.backup_pool_port>65535)return bad('cBPort','Use a port from 1 to 65535');
  if(!body.pool_url)return bad('cUrl','Enter a pool address');
  if(body.pool_port<1||body.pool_port>65535)return bad('cPort','Use a port from 1 to 65535');
  if(el('wgSection').style.display!=='none'){
    var wgEn=el('cWgEn').checked;
    var wgIp=el('cWgIp').value.trim(),wgEp=el('cWgEp').value.trim();
    var wgPub=el('cWgPub').value.trim(),wgPriv=el('cWgPriv').value.trim();
    var wgPsk=el('cWgPsk').value.trim(),wgPskClear=el('cWgPskClear').checked;
    if(wgEn&&!/^\d+\.\d+\.\d+\.\d+$/.test(wgIp))return bad('cWgIp','Enter an IP address such as 10.6.0.2');
    if(wgEn&&!wgEp)return bad('cWgEp','Enter the VPN server address');
    if(wgEn&&!wgPub)return bad('cWgPub',"Enter the server's public key");
    if(wgPsk&&wgPsk.length!==44)return bad('cWgPsk','A preshared key has 44 characters. This one has '+wgPsk.length+'.');
    if(wgPsk&&wgPskClear)return bad('cWgPsk','Leave this empty to remove the saved key, or untick Remove to replace it');
    body.wg_enabled=wgEn;body.wg_local_ip=wgIp;body.wg_endpoint=wgEp;
    body.wg_port=parseInt(el('cWgPort').value)||51820;
    body.wg_peer_public_key=wgPub;
    if(wgPriv)body.wg_private_key=wgPriv;
    if(wgPsk)body.wg_preshared_key=wgPsk;
    if(wgPskClear)body.wg_clear_psk=true;
  }
  set('cMsg','Saving');el('cSaveBtn').disabled=true;
  try{
    var r=await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});
    var d=await r.json();
    if(d.success){closeM('moCfg');toast('Settings saved');restarting();return;}
    set('cMsg','Not saved: '+(d.error||'the miner gave no reason'));
  }catch(e){set('cMsg','Could not reach the miner. Nothing was saved.');}
  el('cSaveBtn').disabled=false;
}
async function alertTest(){
  var url=el('cAlUrl').value.trim();
  if(!url)return bad('cAlUrl','Enter a webhook URL first');
  toast('Sending a test message');
  try{
    var r=await api('/api/alert/test',{method:'POST',headers:{'Content-Type':'application/json'},
      body:JSON.stringify({url:url,service:el('cAlSvc').value})});
    var d=await r.json();
    toast(d.success?'Test message sent':'The test message failed: '+(d.error||('HTTP '+r.status)),d.success?'ok':'err');
  }catch(e){toast('Could not reach the miner. No test was sent.','err');}
}
async function testPool(){
  if(locked())return;
  toast('Testing the pool connection');
  try{var r=await api('/api/pool/test');var d=await r.json();
    toast(d.success?'The pool answered':'The pool did not answer. Check the address and port, or change pool.',d.success?'ok':'err');}
  catch(e){toast('Could not reach the miner','err');}
}
async function restartDevice(){
  if(locked())return;
  if(!await ask('Restart the miner?','It stops mining for a few seconds.','Restart miner'))return;
  try{await api('/api/restart',{method:'POST'});restarting();}catch(e){toast('Could not reach the miner. It was not restarted.','err');}
}
async function factoryReset(){
  if(locked())return;
  if(!await ask('Erase everything and start over?','This erases every setting, including WiFi and the password, plus the miner list and statistics. You will have to set the miner up again. You can\'t undo this.','Erase and reset',true))return;
  try{await api('/api/reset',{method:'POST'});restarting();}catch(e){toast('Could not reach the miner. Nothing was erased.','err');}
}
// Config backup: fetch /api/config and save it. Secrets are already write-only
// server-side (only wg_has_* booleans come back), so nothing sensitive lands on disk.
async function backupCfg(){
  if(locked())return;
  try{
    var r=await api('/api/config');
    if(!r.ok)throw new Error('HTTP '+r.status);
    var j=await r.json();
    var name='nerdminer-'+((lastStatus&&lastStatus.hostname)||'config')+'.json';
    var blob=new Blob([JSON.stringify(j,null,2)],{type:'application/json'});
    var a=document.createElement('a');
    a.href=URL.createObjectURL(blob);a.download=name;a.click();
    setTimeout(function(){URL.revokeObjectURL(a.href);},4000);
    toast('Backup downloaded');
    pushLog('Config backed up to '+name,'ok');
  }catch(e){toast('The backup failed. Check that the miner is online.','err');}
}
function openCfg(){
  if(locked())return;
  document.querySelectorAll('#moCfg .fi').forEach(clearBad);
  // Stays disabled until the current settings arrive, so blanks can't overwrite them.
  el('cSaveBtn').disabled=true;set('cMsg','Loading');
  menu(false);el('moCfg').showModal();loadCfg();
}
function openOta(){
  if(locked())return;
  if(lastStatus&&lastStatus.ota===false){toast('This board can only be updated over USB','err');return;}
  clearBad(el('otaFile'));el('moOta').showModal();
}
function closeM(id){if(!(id==='moOta'&&otaBusy))el(id).close();}

// ── Wiring ──────────────────────────────────────────────────────────────────
var ACT={cfg:openCfg,cfgPw:function(){openCfg();if(el('moCfg').open){el('pwSec').open=true;el('cPw').focus();}},login:openLogin,logout:logout,
  pwSet:pwSet,pwRemove:pwRemove,ota:openOta,test:testPool,restart:restartDevice,reset:factoryReset,
  backup:backupCfg,save:saveCfg,alertTest:alertTest,otaStart:startOta,
  fleetAdd:function(){fleetAdd(el('fleetInput').value);el('fleetInput').value='';},
  fleetScan:fleetScan,fleetRefresh:fleetRefresh,fleetRestart:fleetRestartAll};

document.addEventListener('click',function(e){
  var t=e.target.closest?e.target.closest('a.nav-item,[data-act],[data-close],[data-theme],[data-host],[data-pool]'):null;
  if(!t)return;
  if(t.dataset.act&&ACT[t.dataset.act]){ACT[t.dataset.act]();closeDd();return;}
  if(t.dataset.theme){setTheme(t.dataset.theme);closeDd();return;}
  if(t.dataset.close){closeM(t.dataset.close);return;}
  if(t.dataset.host){fleetRemove(t.dataset.host);return;}
  if(t.dataset.pool){switchPool(t.dataset.pool);return;}
  if(t.dataset.v)menu(false);   // the link itself changes the hash, which navigates
});
document.addEventListener('keydown',function(e){
  if(e.key==='Escape'){
    if(el('ddTheme').classList.contains('open')){closeDd();el('btnTheme').focus();}
    if(document.body.classList.contains('nav-open')){menu(false);el('btnMenu').focus();}
  }
  if(e.key==='\\'&&!/^(INPUT|SELECT)$/.test(document.activeElement.tagName))toggleRail();
});
el('fleetInput').addEventListener('keydown',function(e){if(e.key==='Enter')ACT.fleetAdd();});
el('poolSel').addEventListener('change',function(){switchPool(this.value);});
el('cThemeSel').addEventListener('change',function(){setTheme(this.value);});
el('loginForm').addEventListener('submit',login);
document.addEventListener('input',function(e){clearBad(e.target);});
el('moOta').addEventListener('cancel',function(e){if(otaBusy)e.preventDefault();});
document.querySelectorAll('.mo').forEach(function(m){
  m.addEventListener('mousedown',function(e){if(e.target===m)closeM(m.id);});
});
document.querySelectorAll('.rg').forEach(function(b){
  b.addEventListener('click',function(){
    document.querySelectorAll('.rg').forEach(function(x){x.classList.toggle('active',x===b);x.setAttribute('aria-pressed',x===b);});
    range=b.dataset.r;
    if(hasDeviceHistory!==false&&!histCache[range])loadHistory(range);
    renderCharts();
  });
});
function dd(on){el('ddTheme').classList.toggle('open',on);el('btnTheme').setAttribute('aria-expanded',on);}
function closeDd(){dd(false);}
function menu(on){
  document.body.classList.toggle('nav-open',on);
  el('btnMenu').setAttribute('aria-expanded',on);
  if(on)el('sbNav').querySelector('a').focus();
}
el('btnTheme').addEventListener('click',function(e){e.stopPropagation();dd(!el('ddTheme').classList.contains('open'));});
document.addEventListener('click',function(e){if(!el('ddTheme').contains(e.target))closeDd();});
function toggleRail(){
  document.body.classList.toggle('rail');
  try{localStorage.setItem('nm_rail',document.body.classList.contains('rail')?'1':'0');}catch(e){}
  setTimeout(renderCharts,240);
}
el('btnRail').addEventListener('click',toggleRail);
el('btnMenu').addEventListener('click',function(){menu(!document.body.classList.contains('nav-open'));});
el('scrim').addEventListener('click',function(){menu(false);});

var rTmr;
window.addEventListener('resize',function(){clearTimeout(rTmr);rTmr=setTimeout(renderCharts,110);});

bindTip('hrSvg','chartWrap','tip','tipV','tipT');

window.addEventListener('hashchange',function(){if(location.hash!=='#main')nav(location.hash.slice(1));});

// ── Static icons and the action tiles, which appear on two pages ────────────
document.querySelectorAll('[data-i]').forEach(function(e){
  var a=e.dataset.i.split(' ');
  if(e.className==='kh'){e.parentNode.style.setProperty('--k','var(--'+a[1]+')');e.insertAdjacentHTML('afterbegin',svg(a[0]));}
  else e.insertAdjacentHTML('afterbegin',ic(a[0],a[1]));
});
document.querySelectorAll('.qa').forEach(function(q){
  q.innerHTML=[['cfg','cog','acc','Settings','Pool, wallet, alerts, VPN'],['ota','upload','pur','Update firmware','Upload a .bin file'],
    ['test','plug','grn','Test pool','Check the connection'],['backup','db','gold','Back up settings','JSON file, without VPN keys'],
    ['restart','refresh','blu','Restart miner','Stops for a few seconds'],['reset','trash','red','Factory reset','Erases everything, WiFi too']].map(function(a){
    return '<button class="ab" data-act="'+a[0]+'" style="--k:var(--'+a[2]+')">'+ic(a[1],a[2])+'<span>'+a[3]+'<span class="sub">'+a[4]+'</span></span></button>';}).join('');
});

// ── Boot ────────────────────────────────────────────────────────────────────
setTheme(currentTheme());
nav(location.hash.slice(1));
renderFeed();renderAlerts();addShare();
pushLog('Page opened');
fleetLoad();

// Probe /api/events BEFORE the first status poll, so we never double-count a
// share through both the event ring and the read-and-clear latches.
fetchEvents().then(function(){
  fetchStatus();
  setInterval(fetchStatus,POLL);
  if(hasEvents)setInterval(fetchEvents,POLL);
});
fetchSystem();loadCfg();loadPools();
loadHistory(range);loadHistory('1h');
setInterval(fetchSystem,30000);
setInterval(updateFooter,1000);
setInterval(function(){if(currentView==='fleet')fleetRefresh();},5000);
setInterval(function(){if(hasDeviceHistory){loadHistory(range);if(range!=='1h')loadHistory('1h');}},60000);

})();
</script>
</body>
</html>)rawdash";
