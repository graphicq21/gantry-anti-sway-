// ไฟล์นี้สร้างอัตโนมัติจาก web/index.html ด้วย tools/make_web_header.py
// อยากแก้หน้าเว็บ: แก้ web/index.html แล้วรันสคริปต์ใหม่ (อย่าแก้ไฟล์นี้ตรง ๆ)
#pragma once
#include <pgmspace.h>
const char INDEX_HTML[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="th">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Gantry Anti-Sway Lab</title>
<style>
:root{--bg:#f3f4f1;--card:#fff;--ink:#1d2328;--mute:#68727b;--line:#dfe3e0;--acc:#1e5b8c;--acc2:#e8891c;--ok:#2f8a4e;--warn:#c98a00;--bad:#c23b32;--grid:#eceeea;--soft:#f7f8f6}
@media (prefers-color-scheme:dark){:root{--bg:#121619;--card:#1b2126;--ink:#e6e9ec;--mute:#8d98a2;--line:#2c343b;--acc:#5aa3dc;--acc2:#f0a04b;--ok:#55b874;--warn:#e0b040;--bad:#e46a60;--grid:#252c32;--soft:#20272d}}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:14px/1.45 system-ui,-apple-system,"Segoe UI","Noto Sans Thai",Tahoma,sans-serif}
header{position:sticky;top:0;z-index:5;background:var(--card);border-bottom:1px solid var(--line);padding:10px 16px;display:flex;flex-wrap:wrap;gap:8px 16px;align-items:center}
header h1{font-size:16px;margin:0;letter-spacing:.2px}
header h1 small{color:var(--mute);font-weight:400}
.pills{display:flex;flex-wrap:wrap;gap:6px;margin-left:auto}
.pill{border:1px solid var(--line);border-radius:999px;padding:2px 10px;font-size:12px;color:var(--mute);white-space:nowrap}
.pill b{font-weight:600}.pill.ok{color:var(--ok);border-color:var(--ok)}.pill.bad{color:var(--bad);border-color:var(--bad)}.pill.warn{color:var(--warn);border-color:var(--warn)}
main{max-width:1280px;margin:0 auto;padding:14px 16px 90px;display:grid;gap:14px;grid-template-columns:minmax(0,1.6fr) minmax(0,1fr)}
@media (max-width:900px){main{grid-template-columns:minmax(0,1fr)}}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:14px}
.card h2{font-size:14px;margin:0 0 10px;display:flex;align-items:center;gap:8px}
.card h2 .sp{flex:1}
.full{grid-column:1/-1}
.tiles{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:8px;margin-bottom:10px}
@media (max-width:560px){.tiles{grid-template-columns:repeat(3,minmax(0,1fr))}}
.tile{background:var(--soft);border-radius:8px;padding:8px 10px;min-width:0}
.tile .k{font-size:11px;color:var(--mute)}.tile .v{font-size:20px;font-weight:600;font-variant-numeric:tabular-nums;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.tile .v small{font-size:12px;font-weight:400;color:var(--mute)}
canvas{width:100%;display:block}
.cv1{height:220px}.cv2{height:130px}.cv3{height:240px}
.warnbar{display:none;margin:0 0 10px;padding:8px 10px;border-radius:8px;background:color-mix(in srgb,var(--warn) 15%,transparent);color:var(--ink);font-size:13px}
.row{display:flex;flex-wrap:wrap;gap:6px;align-items:center}
.row+.row{margin-top:8px}
button{font:inherit;border:1px solid var(--line);background:var(--soft);color:var(--ink);border-radius:8px;padding:7px 12px;cursor:pointer}
button:hover{border-color:var(--acc)}button:active{transform:translateY(1px)}
button.pri{background:var(--acc);border-color:var(--acc);color:#fff;font-weight:600}
button.go{background:var(--ok);border-color:var(--ok);color:#fff;font-weight:600;padding:10px 16px}
button.seg{flex:1}button.seg.on{background:var(--acc);border-color:var(--acc);color:#fff}
button.danger{color:var(--bad)}
button:disabled{opacity:.45;cursor:not-allowed}
.grid2{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px 10px}
.grid3{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px 10px}
label{display:flex;flex-direction:column;gap:3px;font-size:12px;color:var(--mute);min-width:0}
input,select{font:inherit;color:var(--ink);background:var(--soft);border:1px solid var(--line);border-radius:7px;padding:6px 8px;width:100%;min-width:0}
input:focus,select:focus{outline:2px solid color-mix(in srgb,var(--acc) 40%,transparent);border-color:var(--acc)}
.hint{font-size:12px;color:var(--mute);margin:8px 0 0}
.seglbl{font-size:12px;color:var(--mute);margin:0 0 4px}
.tabs{display:flex;gap:4px}.tabs button{padding:3px 10px;font-size:12px}
.tabs button.on{background:var(--acc);color:#fff;border-color:var(--acc)}
.tablewrap{overflow-x:auto;-webkit-overflow-scrolling:touch}
table{border-collapse:collapse;width:100%;font-size:12.5px;font-variant-numeric:tabular-nums}
th,td{padding:6px 8px;border-bottom:1px solid var(--line);text-align:right;white-space:nowrap}
th{color:var(--mute);font-weight:500;position:sticky;top:0;background:var(--card)}
th:first-child,td:first-child,td.l,th.l{text-align:left}
tr.closed td.md{color:var(--acc)}tr.open td.md{color:var(--acc2)}
td.good{color:var(--ok);font-weight:600}
.tag{display:inline-block;font-size:11px;padding:0 6px;border-radius:5px;background:var(--soft);color:var(--mute)}
.log{max-height:180px;overflow:auto;font:12px/1.5 ui-monospace,Consolas,monospace;background:var(--soft);border-radius:8px;padding:8px}
.log div{white-space:pre-wrap}.log .l1{color:var(--warn)}.log .l2{color:var(--bad)}
.log .src{color:var(--mute)}
details summary{cursor:pointer;font-weight:600}
#stopFab{position:fixed;right:16px;bottom:16px;z-index:9;background:var(--bad);border:0;color:#fff;font-weight:700;font-size:18px;border-radius:999px;padding:16px 26px;box-shadow:0 6px 18px rgba(0,0,0,.25)}
#toast{position:fixed;left:50%;bottom:90px;transform:translateX(-50%);z-index:10;display:flex;flex-direction:column;gap:6px;align-items:center;pointer-events:none;width:calc(100% - 32px);max-width:520px}
#toast div{background:var(--ink);color:var(--card);padding:8px 14px;border-radius:8px;font-size:13px;box-shadow:0 4px 12px rgba(0,0,0,.2)}
.legend{display:flex;gap:12px;font-size:12px;color:var(--mute);flex-wrap:wrap}
.legend i{display:inline-block;width:14px;height:3px;border-radius:2px;vertical-align:middle;margin-right:4px}
.demo{background:var(--acc2);color:#fff;border-radius:6px;padding:1px 8px;font-size:12px}
.alert{display:none;margin:0 0 10px;padding:10px 12px;border-radius:8px;background:var(--bad);color:#fff;font-weight:600;align-items:center;gap:10px;flex-wrap:wrap}
.alert button{background:#fff;color:var(--bad);border-color:#fff;font-weight:700}
button.home{background:var(--acc);border-color:var(--acc);color:#fff;font-weight:600}
.sw{display:inline-flex;align-items:center;gap:5px;font-size:12px;color:var(--mute);margin-right:12px}
.sw i{width:10px;height:10px;border-radius:50%;background:var(--line);display:inline-block}
.sw.on i{background:var(--bad);box-shadow:0 0 0 3px color-mix(in srgb,var(--bad) 25%,transparent)}.sw.on{color:var(--bad);font-weight:600}
label.chk{flex-direction:row;align-items:center;gap:6px;font-size:13px;color:var(--ink);cursor:pointer}
label.chk input{width:auto;margin:0}
.hint b.bad{color:var(--bad)}.hint b.ok{color:var(--ok)}
</style>
</head>
<body>
<header>
  <h1>Gantry Anti-Sway Lab <small>ESP32 × MPU6050 × TB6600</small></h1>
  <span id="demoTag" class="demo" style="display:none">DEMO จำลอง</span>
  <div class="pills">
    <span class="pill" id="pWeb">เว็บ …</span>
    <span class="pill" id="pB1">Board1 …</span>
    <span class="pill" id="pLink">สัญญาณ –</span>
    <span class="pill" id="pCl">Wi-Fi –</span>
  </div>
</header>

<main>
  <!-- ================= LIVE ================= -->
  <section class="card">
    <h2>ข้อมูลสด <span class="sp"></span>
      <span class="tabs"><button id="vLive" class="on">สด</button><button id="vRun">รอบล่าสุด</button></span>
    </h2>
    <div class="warnbar" id="warnbar"></div>
    <div class="tiles">
      <div class="tile"><div class="k">มุมแกว่ง θ</div><div class="v" id="tTh">–</div></div>
      <div class="tile"><div class="k">แอมพลิจูด</div><div class="v" id="tAmp">–</div></div>
      <div class="tile"><div class="k">ตำแหน่ง x</div><div class="v" id="tX">–</div></div>
      <div class="tile"><div class="k">ความเร็ว v</div><div class="v" id="tV">–</div></div>
      <div class="tile"><div class="k">สถานะ</div><div class="v" id="tSt" style="font-size:15px">–</div></div>
    </div>
    <div class="legend"><span><i style="background:var(--acc)"></i>θ (°)</span><span><i style="background:var(--acc2)"></i>แอมพลิจูด (°)</span><span id="lgThr"></span></div>
    <canvas id="cvTh" class="cv1"></canvas>
    <div class="legend" style="margin-top:6px"><span><i style="background:var(--ok)"></i>ตำแหน่ง x (mm)</span><span><i style="background:var(--mute)"></i>เป้าหมาย</span></div>
    <canvas id="cvX" class="cv2"></canvas>
    <div class="row" style="margin-top:8px"><button id="btnRunCsv">⬇ CSV กราฟรอบล่าสุด</button><span class="hint" id="runInfo" style="margin:0"></span></div>
  </section>

  <!-- ================= CONTROL + TEST ================= -->
  <div style="display:grid;gap:14px;align-content:start;min-width:0">
    <section class="card">
      <h2>ควบคุมรถ <span class="sp"></span><span class="tag" id="limOff" title="ตั้งได้ที่ ตั้งค่าระบบ → Limit switch">Limit switch: ยังไม่ใช้</span><span class="sw" id="swHome"><i></i>HOME</span><span class="sw" id="swEnd" style="margin-right:0"><i></i>END</span></h2>
      <div class="alert" id="limAlert"><span id="limTxt">ชนลิมิต!</span><button id="btnHomeAlert">🏠 Back to origin</button></div>
      <div class="row"><button class="home" id="btnHomeMain" style="flex:1">🏠 Back to origin</button></div>
      <div class="row">
        <button data-jog="-50">−50</button><button data-jog="-10">−10</button><button data-jog="-1">−1</button>
        <button data-jog="1">+1</button><button data-jog="10">+10</button><button data-jog="50">+50</button>
        <span class="hint" style="margin:0">mm</span>
      </div>
      <div class="row">
        <label style="flex:1">ความเร็ว jog (mm/s)<input id="jogSp" type="number" value="60" min="1" max="500"></label>
      </div>
      <div class="row">
        <button id="btnHome">↩ ไป 0 mm</button>
        <button id="btnCalib">🎯 คาลิเบรตไจโร</button>
        <button id="btnZero" title="ตั้งตำแหน่งตอนนี้เป็น 0 mm">📍 Set Zero เอง</button>
      </div>
      <p class="hint" id="ctlHint"></p>
    </section>

    <section class="card">
      <h2>ตั้งการทดลอง</h2>
      <div class="seglbl">กรณีทดลอง</div>
      <div class="row">
        <button class="seg" id="mOpen" data-mode="0">ปิดระบบชดเชย<br><small>Open-loop</small></button>
        <button class="seg" id="mClosed" data-mode="1">เปิดระบบชดเชย<br><small>Closed-loop · MPU6050</small></button>
      </div>
      <div class="grid3" style="margin-top:10px">
        <label>มวลลูกตุ้ม<select id="fMass"><option value="100">100 g</option><option value="200">200 g</option><option value="500">500 g</option></select></label>
        <label>ความยาวเชือก<select id="fRope"><option value="150">15 cm</option><option value="200" selected>20 cm</option><option value="250">25 cm</option></select></label>
        <label>ครั้งที่<input id="fTrial" type="number" value="1" min="1" max="999"></label>
        <label>ระยะ (mm)<input id="fDist" type="number" value="250" step="10"></label>
        <label>v สูงสุด (mm/s)<input id="fVmax" type="number" value="80" step="10"></label>
        <label>a (mm/s²)<input id="fAmax" type="number" value="800" step="100"></label>
        <label>เกณฑ์นิ่ง (°)<input id="fThr" type="number" value="1" step="0.1"></label>
        <label>นิ่งต่อเนื่อง (s)<input id="fHold" type="number" value="1" step="0.5"></label>
        <label>เวลาสูงสุด (s)<input id="fTout" type="number" value="40" step="5"></label>
      </div>
      <div class="row" style="margin-top:10px;gap:6px 16px">
        <label class="chk"><input type="checkbox" id="fToEnd" checked>วิ่งไปสุดท้ายราง</label>
        <label class="chk"><input type="checkbox" id="fRet" checked>กลับหัวรางให้เองก่อนเริ่ม</label>
      </div>
      <p class="hint" id="spdHint"></p>
      <div class="row" style="margin-top:12px">
        <button class="go" id="btnRun" style="flex:1">▶ เริ่มทดลอง</button>
        <button id="btnBack" title="วิ่งกลับ 0 mm">↩ กลับหัวราง</button>
      </div>
      <p class="hint" id="runHint">กดเริ่ม → รถกลับหัวรางเอง (เร่ง/เบรกตามคาบแกว่ง ลูกตุ้มไม่แกว่ง) → รอลูกตุ้มนิ่ง → วิ่งไปท้ายราง · ปิดระบบชดเชย = วิ่งเฉย ๆ, เปิดระบบชดเชย = วิ่งไปพร้อมดึงลูกตุ้มให้หยุดแกว่ง</p>
    </section>
  </div>

  <!-- ================= SUMMARY ================= -->
  <section class="card full">
    <h2>สรุปเปรียบเทียบ 2 กรณี <span class="sp"></span><span class="tag">ค่าเฉลี่ยจากผลที่ "นิ่งแล้ว/หมดเวลา"</span></h2>
    <div class="tablewrap"><table id="tblSum"></table></div>
    <p class="hint">θmax ขณะเคลื่อนที่ = มุมสูงสุดตอนรถวิ่งตามโปรไฟล์ · เวลาเข้าสู่สมดุล = นับจากรถถึงเป้า จนแกว่ง &lt; เกณฑ์ต่อเนื่อง · "~" = ประมาณจากอัตราการลดลง (ยังไม่นิ่งตอนหมดเวลา)</p>
  </section>

  <!-- ================= RESULTS ================= -->
  <section class="card full">
    <h2>ผลการทดลองทั้งหมด <span class="tag" id="nRes">0</span><span class="sp"></span>
      <a id="lnkCsv" href="/results.csv"><button>⬇ CSV ผลทั้งหมด</button></a>
      <button class="danger" id="btnClear">ล้างทั้งหมด</button>
    </h2>
    <div class="tablewrap" style="max-height:360px;overflow:auto"><table id="tblRes"></table></div>
    <div id="cmpBox" style="display:none;margin-top:12px">
      <div class="legend" id="cmpLegend"></div>
      <canvas id="cvCmp" class="cv3"></canvas>
    </div>
    <p class="hint">ติ๊ก "เทียบ" เพื่อวางกราฟ θ หลายรอบซ้อนกัน (ใช้ได้กับรอบที่เปิดหน้านี้ค้างไว้ตอนทดลอง) — เอาไปใส่สไลด์ได้เลย</p>
  </section>

  <!-- ================= SETTINGS ================= -->
  <section class="card">
    <details id="setBox">
      <summary>ตั้งค่าระบบ (มอเตอร์/บอลสกรู, ราง, Limit switch, แกนไจโร, gain)</summary>
      <div class="seglbl" style="margin-top:10px">มอเตอร์ + บอลสกรู</div>
      <div class="grid3">
        <label>พัลส์/รอบ (DIP TB6600)<select id="cPpr"><option value="200">200 (full step)</option><option value="400">400 (1/2)</option><option value="800">800 (1/4)</option><option value="1600">1600 (1/8)</option><option value="3200">3200 (1/16)</option><option value="6400">6400 (1/32)</option></select></label>
        <label>บอลสกรู lead (mm/รอบ)<input id="cLead" type="number" step="0.5" min="0.5"></label>
        <label>steps/mm (คำนวณให้)<input id="cSpm" type="number" step="0.01"></label>
        <label>รอบมอเตอร์สูงสุด (rpm)<input id="cRpm" type="number" step="50" min="30"></label>
        <label>a สูงสุดรวม (mm/s²)<input id="cAlim" type="number" step="100"></label>
        <label>v สูงสุดรวม (mm/s)<input id="cVlim" type="number" step="10"></label>
      </div>
      <p class="hint" id="motHint"></p>
      <div class="seglbl" style="margin-top:10px">ราง + Limit switch</div>
      <div class="grid3">
        <label>Limit switch<select id="cLim"><option value="0">ยังไม่ติด (ปิด)</option><option value="1">ติดแล้ว (เปิด)</option></select></label>
        <label>หัวราง: ขอบต่ำสุด (mm)<input id="cSmin" type="number"></label>
        <label>ท้ายราง: ขอบสูงสุด (mm)<input id="cSmax" type="number"></label>
        <label>เผื่อเบรกท้ายราง (mm)<input id="cEmar" type="number" step="5" min="0"></label>
      </div>
      <p class="hint">หัวราง ต้องติดลบ (เช่น -5) เพราะ Back to origin จอดรถที่ 0 mm และทุกการทดลองเริ่มที่ 0 · ท้ายราง = ระยะจากจุด 0 ไปถึงจุดไกลสุดที่รถไปได้โดยไม่ชน · "วิ่งไปสุดท้ายราง" จะหยุดก่อนขอบตามระยะเผื่อ (closed-loop อาจเลยเป้า ~10–20 mm)</p>
      <div class="seglbl" style="margin-top:10px">ไจโร + ตัวชดเชย</div>
      <div class="grid3">
        <label>แกนไจโร<select id="cAxis"><option value="0">X</option><option value="1">Y</option><option value="2">Z</option></select></label>
        <label>กลับเครื่องหมายมุม<select id="cGinv"><option value="0">ไม่</option><option value="1">กลับ</option></select></label>
        <label>กลับทิศมอเตอร์<select id="cDinv"><option value="0">ไม่</option><option value="1">กลับ</option></select></label>
        <label>ปลายเชือก→จุด CoM (mm)<input id="cCom" type="number"></label>
        <label>ζ1 หน่วงการแกว่ง<input id="cZ1" type="number" step="0.05"></label>
        <label>ω2 คุมตำแหน่ง (rad/s)<input id="cWc" type="number" step="0.5"></label>
        <label>ζ2 หน่วงตำแหน่ง<input id="cZ2" type="number" step="0.1"></label>
      </div>
      <div class="row" style="margin-top:10px">
        <button class="pri" id="btnSaveCfg">บันทึก + ส่งให้ Board1</button>
        <button id="btnResetCfg">ค่าเริ่มต้น</button>
        <span class="tag" id="cfgState">–</span>
      </div>
      <div class="tablewrap" style="margin-top:10px"><table id="tblGain"></table></div>
      <p class="hint">Gain คำนวณอัตโนมัติด้วย pole placement จากความยาวเชือก: a = a<sub>ref</sub> + K1(x<sub>ref</sub>−x) + K2(v<sub>ref</sub>−v) + K3·θ + K4·θ̇</p>
    </details>
  </section>

  <!-- ================= LOG ================= -->
  <section class="card">
    <h2>ข้อความจากระบบ</h2>
    <div class="log" id="log"></div>
  </section>
</main>

<button id="stopFab">■ STOP</button>
<div id="toast"></div>

<script>
'use strict';
const $ = s => document.querySelector(s);
const DEMO = location.protocol === 'file:' || /[?&]demo/.test(location.search);
const STN = ['ว่าง','กำลังขยับ','คาลิเบรต…','รอลูกตุ้มนิ่ง…','ทดลอง: เคลื่อนที่','ทดลอง: รอนิ่ง','กำลังเบรก','กำลังกลับ HOME…','กลับหัวราง…'];
const PIN_SDA = 21, PIN_SCL = 22;
const ENDN = ['นิ่งแล้ว','หมดเวลา','กด STOP','ชนขอบ','เซนเซอร์','ไม่นิ่งก่อนเริ่ม','ชนลิมิตสวิตช์'];
const F_MPU=1, F_CAL=2, F_ZERO=4, F_SOFT=8, F_LHOME=64, F_LEND=128, F2_HOMED=1, F2_LH=2, F2_LE=4;
const css = n => getComputedStyle(document.documentElement).getPropertyValue(n).trim();
const fmt = (v, d=1) => (v === null || v === undefined || !isFinite(v)) ? '–' : Number(v).toFixed(d);
const store = { get(k, d){ try { const v = localStorage.getItem('gal_'+k); return v === null ? d : JSON.parse(v); } catch(e){ return d; } },
                set(k, v){ try { localStorage.setItem('gal_'+k, JSON.stringify(v)); } catch(e){} } };

let lastIdx = 0, lastLog = 0, boot = null, rv = -1, fails = 0, lastState = null;
let live = [];                       // ข้อมูลสด 20 วิล่าสุด
const runs = new Map();              // runId → {id, mode, mass, rope, trial, dist, pts:[]}
let curRun = null, view = 'live', results = [], cfg = null, cmpSel = new Set(store.get('cmp', []));
let pendingParams = null, mode = store.get('mode', 0), drawQueued = false, curX = 0, zeroOk = false;
if (store.get('ver', 0) < 3){ ['fVmax', 'fAmax'].forEach(k => { try { localStorage.removeItem('gal_' + k); } catch(e){} }); store.set('ver', 3); }  // ค่าเก่าเร็วเกินมอเตอร์
const limOn = () => !!(cfg && +cfg.lim);

// ------------------------------------------------------------ API
async function api(path, body){
  if (DEMO) return Demo.handle(path, body);
  const opt = body ? { method:'POST', body:new URLSearchParams(body) } : { cache:'no-store' };
  const ctl = new AbortController(); const to = setTimeout(() => ctl.abort(), 2500);
  try { const r = await fetch(path, { ...opt, signal: ctl.signal }); return await r.json(); }
  finally { clearTimeout(to); }
}
function toast(msg, ms=2600){ const d = document.createElement('div'); d.textContent = msg; $('#toast').appendChild(d); setTimeout(() => d.remove(), ms); }
async function cmd(c, p={}){
  try { const j = await api('/api/cmd', { c, ...p }); if (!j.ok) toast('⚠ ' + (j.err || 'ส่งไม่สำเร็จ')); return j.ok; }
  catch(e){ toast('⚠ ส่งคำสั่งไม่ได้ (Wi-Fi หลุด?)'); return false; }
}

// ------------------------------------------------------------ polling (ไม่มีวันซ้อนกัน + ถอยเวลาเมื่อหลุด)
async function poll(){
  for(;;){
    const t0 = performance.now();
    try {
      const j = await api(`/api/state?since=${lastIdx}&log=${lastLog}&ts=${Math.floor(Date.now()/1000)}`);
      onState(j); fails = 0; setPill('#pWeb', 'ok', 'เว็บ <b>เชื่อมต่อ</b>');
    } catch(e){
      fails++; setPill('#pWeb', 'bad', `เว็บ <b>หลุด</b> (ลองใหม่ ${fails})`);
    }
    const wait = fails ? Math.min(2000, 250*fails) : 120;
    await new Promise(r => setTimeout(r, Math.max(20, wait - (performance.now() - t0))));
  }
}
function setPill(sel, cls, html){ const e = $(sel); e.className = 'pill ' + (cls||''); e.innerHTML = html; }
function escH(s){ return String(s).replace(/[&<>"]/g, c => ({ '&':'&amp;', '<':'&lt;', '>':'&gt;', '"':'&quot;' })[c]); }

function onState(j){
  if (boot !== j.boot){ if (boot !== null){ live = []; toast('Board2 รีสตาร์ท'); } boot = j.boot; lastIdx = 0; lastLog = 0; }
  if (j.gap) live.push(null);
  for (const s of j.s){
    const p = { idx:s[0], t:s[1]/1000, run:s[2], rt:s[3], x:s[4], v:s[5], th:s[6], om:s[7], amp:s[8], a:s[9], st:s[10], mode:s[11], fl:s[12] };
    live.push(p);
    if (p.run > 0){
      if (!curRun || curRun.id !== p.run){
        const pp = pendingParams || {};
        curRun = { id:p.run, mode:p.mode, mass:+pp.mass||0, rope:+pp.rope||0, trial:+pp.trial||0, dist:+pp.dist||0, tgt:pp.tgt, thr:+pp.thr||1, pts:[] };
        runs.set(p.run, curRun);
        if (runs.size > 30) runs.delete(runs.keys().next().value);
        setView('run');
      }
      if (p.st === 4 || p.st === 5){ if (!curRun.pts.length) curRun.x0 = p.x; curRun.pts.push(p); }
    }
  }
  if (j.s.length) lastIdx = j.last;
  const cut = (live.length && live[live.length-1]) ? live[live.length-1].t - 20 : 0;
  while (live.length && (!live[0] || live[0].t < cut)) live.shift();

  // เช็ก IP กันระหว่างบอร์ด: Board1 ต้องส่งหา IP เดียวกับ IP จริงของ Board2
  const ipBad = j.b1 && j.b1peer && j.ip && j.b1peer !== j.ip;
  setPill('#pB1', !j.b1 ? 'bad' : ipBad ? 'warn' : 'ok',
    (j.b1 ? 'Board1 <b>ออนไลน์</b>' : 'Board1 <b>ออฟไลน์</b>') + (j.b1ip ? ` · ${escH(j.b1ip)}` : '')
    + (ipBad ? ` · ส่งหา ${escH(j.b1peer)} ไม่ตรง!` : '') + (j.b1rb ? ` · รีบูต ${j.b1rb} ครั้ง` : ''));
  const lossCls = !j.b1 ? '' : j.loss > 5 ? 'bad' : j.loss > 1 ? 'warn' : 'ok';
  setPill('#pLink', lossCls, `หาย ${fmt(j.loss,1)}%` + (j.rssi ? ` · B1 ${j.rssi} dBm` : '') + (j.b1drop ? ` · หลุด ${j.b1drop}` : '') + (j.q ? ` · คิว ${j.q}` : ''));
  setPill('#pCl', '', (j.net === 0 ? `เราเตอร์ ${escH(j.ssid || '')}` : `${escH(j.ssid || 'Wi-Fi')} · ${j.cl} เครื่อง`) + (j.ip ? ` · B2 ${escH(j.ip)}` : ''));
  $('#pCl').title = j.net === 0 ? 'ทั้ง 2 บอร์ดต่อเราเตอร์ตัวเดียวกัน' : 'Board2 ปล่อย Wi-Fi เอง (โหมดสำรอง)';

  const tm = j.tm;
  if (tm){
    const p = { th:tm[6], amp:tm[8], x:tm[4], v:tm[5], st:tm[10], fl:tm[12], i2c:tm[13], lmax:tm[14], run:tm[2], f2:tm[15] || 0 };
    const lim = limOn();
    curX = p.x; zeroOk = !!(p.fl & F_ZERO);
    $('#swHome').classList.toggle('on', !!(p.fl & F_LHOME));
    $('#swEnd').classList.toggle('on', !!(p.fl & F_LEND));
    const latch = lim ? p.f2 & (F2_LH | F2_LE) : 0;
    $('#limAlert').style.display = latch && p.st !== 7 ? 'flex' : 'none';
    $('#limTxt').textContent = (p.f2 & F2_LE) ? '⛔ ชนลิมิตท้าย (END) — รถหยุดแล้ว' : '⛔ ชนลิมิต HOME — รถหยุดแล้ว';
    $('#btnHomeMain').disabled = p.st !== 0 || !j.b1 || (!lim && !zeroOk);
    updateRunHints();
    $('#tTh').innerHTML = `${fmt(p.th,2)}<small>°</small>`;
    $('#tAmp').innerHTML = `${fmt(p.amp,2)}<small>°</small>`;
    $('#tX').innerHTML = `${fmt(p.x,1)}<small> mm</small>`;
    $('#tV').innerHTML = `${fmt(p.v,0)}<small> mm/s</small>`;
    $('#tSt').textContent = j.b1 ? (STN[p.st] || p.st) : 'ออฟไลน์';
    const w = [];
    if (!(p.fl & F_MPU)) w.push(`MPU6050 ไม่ตอบ — เช็กสาย SDA→GPIO${PIN_SDA}, SCL→GPIO${PIN_SCL}, VCC 3.3V`);
    else if (!(p.fl & F_CAL)) w.push('ไจโรยังไม่คาลิเบรต — ให้ลูกตุ้มนิ่งแล้วกด "คาลิเบรตไจโร"');
    if (!zeroOk && !latch && p.st !== 7 && p.st !== 1) w.push(lim ? 'ยังไม่รู้ตำแหน่งรถ — กด "🏠 Back to origin" ก่อนทดลอง'
      : 'ยังไม่ตั้งจุดศูนย์ — jog รถไปหัวราง แล้วกด "📍 Set Zero เอง" (ยังไม่ได้ใช้ Limit switch)');
    if (!j.cfgOk && j.b1) w.push('กำลังส่งค่าตั้งให้ Board1…');
    if (j.fs === 0) w.push('LittleFS ใช้ไม่ได้ ผลจะหายเมื่อปิดเครื่อง — โหลด CSV เก็บไว้');
    $('#warnbar').style.display = w.length ? 'block' : 'none';
    $('#warnbar').innerHTML = w.map(x => '⚠ ' + x).join('<br>');
    const busy = p.st !== 0;
    $('#btnRun').disabled = busy || !j.b1;
    if (lastState !== null && lastState >= 3 && lastState <= 5 && p.st < 3) { /* run finished */ }
    lastState = p.st;
    $('#runInfo').textContent = curRun ? `รอบ #${curRun.id} · ${curRun.mode ? 'เปิดระบบชดเชย' : 'ปิดระบบชดเชย'} · ${curRun.pts.length} จุด` : '';
  }
  $('#cfgState').textContent = j.cfgOk ? 'Board1 ใช้ค่านี้แล้ว ✓' : 'ยังไม่ซิงก์';
  for (const l of j.logs){
    lastLog = l[0];
    const d = document.createElement('div'); d.className = 'l' + l[1];
    const tm2 = new Date().toLocaleTimeString('th-TH', { hour12:false });
    d.innerHTML = `<span class="src">${tm2} [${l[2] ? 'B1' : 'B2'}]</span> `; d.appendChild(document.createTextNode(l[3]));
    const box = $('#log'); box.appendChild(d); while (box.children.length > 150) box.firstChild.remove(); box.scrollTop = box.scrollHeight;
    if (l[1] >= 1) toast((l[1] === 2 ? '⛔ ' : '⚠ ') + l[3], 3500);
  }
  if (j.rv !== rv){ rv = j.rv; loadResults(); }
  queueDraw();
}

// ------------------------------------------------------------ charts
function queueDraw(){ if (!drawQueued){ drawQueued = true; requestAnimationFrame(() => { drawQueued = false; drawAll(); }); } }
function prep(cv){
  const dpr = window.devicePixelRatio || 1, w = cv.clientWidth, h = cv.clientHeight;
  if (cv.width !== Math.round(w*dpr) || cv.height !== Math.round(h*dpr)){ cv.width = Math.round(w*dpr); cv.height = Math.round(h*dpr); }
  const g = cv.getContext('2d'); g.setTransform(dpr,0,0,dpr,0,0); g.clearRect(0,0,w,h); return { g, w, h };
}
function nice(span){ if (!(span > 0)) return 1; const p = Math.pow(10, Math.floor(Math.log10(span))), m = span / p; return (m < 1.5 ? 1 : m < 3.5 ? 2 : m < 7.5 ? 5 : 10) * p; }
function chart(cv, o){
  const { g, w, h } = prep(cv);
  const L = 44, R = 10, T = 8, B = 22, pw = w - L - R, ph = h - T - B;
  let { x0, x1, y0, y1 } = o;
  if (!(x1 > x0)) x1 = x0 + 1;
  if (!(y1 > y0)){ y0 -= 1; y1 += 1; }
  const X = v => L + (v - x0) / (x1 - x0) * pw, Y = v => T + (1 - (v - y0) / (y1 - y0)) * ph;
  g.font = '11px system-ui,sans-serif'; g.fillStyle = css('--mute'); g.strokeStyle = css('--grid'); g.lineWidth = 1;
  const ys = nice((y1 - y0) / 4);
  for (let v = Math.ceil(y0 / ys) * ys; v <= y1 + 1e-9; v += ys){
    g.beginPath(); g.moveTo(L, Y(v)); g.lineTo(w - R, Y(v)); g.stroke();
    g.textAlign = 'right'; g.textBaseline = 'middle'; g.fillText(+v.toFixed(3), L - 6, Y(v));
  }
  const xs = nice((x1 - x0) / 6);
  for (let v = Math.ceil(x0 / xs) * xs; v <= x1 + 1e-9; v += xs){
    g.beginPath(); g.moveTo(X(v), T); g.lineTo(X(v), T + ph); g.stroke();
    g.textAlign = 'center'; g.textBaseline = 'top'; g.fillText(+v.toFixed(2) + (o.xu || ''), X(v), T + ph + 5);
  }
  if (y0 < 0 && y1 > 0){ g.strokeStyle = css('--mute'); g.globalAlpha = .5; g.beginPath(); g.moveTo(L, Y(0)); g.lineTo(w - R, Y(0)); g.stroke(); g.globalAlpha = 1; }
  for (const b of (o.bands || [])){ g.fillStyle = b.c; g.globalAlpha = .12; g.fillRect(L, Y(b.hi), pw, Y(b.lo) - Y(b.hi)); g.globalAlpha = 1; }
  for (const vl of (o.vlines || [])){ if (vl.x < x0 || vl.x > x1) continue; g.strokeStyle = vl.c; g.setLineDash([4,4]); g.beginPath(); g.moveTo(X(vl.x), T); g.lineTo(X(vl.x), T + ph); g.stroke(); g.setLineDash([]); g.fillStyle = vl.c; g.textAlign = 'left'; g.textBaseline = 'top'; g.fillText(vl.t || '', X(vl.x) + 4, T + 2); }
  g.save(); g.beginPath(); g.rect(L, T, pw, ph); g.clip();
  for (const s of o.series){
    g.strokeStyle = s.c; g.lineWidth = s.w || 1.8; g.setLineDash(s.dash || []); g.beginPath();
    let pen = false;
    for (const p of s.pts){ if (!p){ pen = false; continue; } const px = X(p[0]), py = Y(p[1]); if (pen) g.lineTo(px, py); else { g.moveTo(px, py); pen = true; } }
    g.stroke(); g.setLineDash([]);
  }
  g.restore();
}
function range(pts, k, minSpan){
  let lo = Infinity, hi = -Infinity;
  for (const p of pts){ if (!p) continue; const v = p[k]; if (v < lo) lo = v; if (v > hi) hi = v; }
  if (!isFinite(lo)){ lo = -minSpan/2; hi = minSpan/2; }
  if (hi - lo < minSpan){ const c = (hi + lo) / 2; lo = c - minSpan/2; hi = c + minSpan/2; }
  const pad = (hi - lo) * 0.08; return [lo - pad, hi + pad];
}
function drawAll(){
  const thrCol = css('--ok');
  if (view === 'run' && curRun && curRun.pts.length){
    const P = curRun.pts, tEnd = Math.max(P[P.length-1].rt, 2);
    const m = Math.max(2, ...P.map(p => Math.abs(p.th))) * 1.1;
    const prof = P.find(p => p.st === 5);
    chart($('#cvTh'), { x0:0, x1:tEnd, y0:-m, y1:m, xu:'s', bands:[{ lo:-curRun.thr, hi:curRun.thr, c:thrCol }],
      vlines: prof ? [{ x:prof.rt, c:css('--mute'), t:'ถึงเป้า' }] : [],
      series:[ { pts:P.map(p => [p.rt, p.amp]), c:css('--acc2'), w:1.4, dash:[5,3] }, { pts:P.map(p => [p.rt, p.th]), c:css('--acc') } ] });
    const tgt = isFinite(curRun.tgt) ? curRun.tgt : curRun.x0 + curRun.dist;
    let [a, b] = range(P, 'x', 20); if (isFinite(tgt)){ a = Math.min(a, tgt - 5); b = Math.max(b, tgt + 5); }
    chart($('#cvX'), { x0:0, x1:tEnd, y0:a, y1:b, xu:'s', series:[ { pts:isFinite(tgt) ? [[0, tgt], [tEnd, tgt]] : [], c:css('--mute'), w:1, dash:[4,4] }, { pts:P.map(p => [p.rt, p.x]), c:css('--ok') } ] });
    $('#lgThr').innerHTML = `<i style="background:${thrCol};opacity:.4"></i>เกณฑ์นิ่ง ±${curRun.thr}°`;
  } else {
    const P = live; const last = P.length && P[P.length-1] ? P[P.length-1].t : 0;
    const x0 = last - 15;
    const vis = P.filter(p => !p || p.t >= x0);
    const m = Math.max(2, ...vis.filter(Boolean).map(p => Math.abs(p.th))) * 1.1;
    chart($('#cvTh'), { x0:-15, x1:0, y0:-m, y1:m, xu:'s',
      series:[ { pts:vis.map(p => p && [p.t - last, p.amp]), c:css('--acc2'), w:1.4, dash:[5,3] }, { pts:vis.map(p => p && [p.t - last, p.th]), c:css('--acc') } ] });
    const [a, b] = range(vis.filter(Boolean), 'x', 20);
    chart($('#cvX'), { x0:-15, x1:0, y0:a, y1:b, xu:'s', series:[ { pts:vis.map(p => p && [p.t - last, p.x]), c:css('--ok') } ] });
    $('#lgThr').textContent = '';
  }
  drawCmp();
}
function setView(v){ view = v; $('#vLive').classList.toggle('on', v === 'live'); $('#vRun').classList.toggle('on', v === 'run'); queueDraw(); }

// ------------------------------------------------------------ results
async function loadResults(){
  try { results = await api('/api/results'); } catch(e){ return; }
  renderResults(); renderSummary(); suggestTrial();
}
function settleTxt(r){ return r.set === 1 ? fmt(r.st, 2) : r.set === 2 ? '~' + fmt(r.st, 1) : '–'; }
function renderResults(){
  $('#nRes').textContent = results.length;
  const head = `<tr><th class="l">#</th><th class="l">เวลา</th><th class="l">กรณี</th><th>มวล g</th><th>เชือก cm</th><th>ครั้ง</th><th>ระยะ mm</th><th>θmax ขณะเคลื่อนที่ °</th><th>θmax หลังถึงเป้า °</th><th>เข้าสู่สมดุล s</th><th>รถเลยเป้า mm</th><th class="l">จบเพราะ</th><th>เทียบ</th><th></th></tr>`;
  const rows = results.slice().reverse().map(r => {
    const t = r.ep ? new Date(r.ep * 1000).toLocaleString('th-TH', { hour12:false, day:'2-digit', month:'short', hour:'2-digit', minute:'2-digit' }) : '–';
    const has = runs.has(r.run) && runs.get(r.run).pts.length;
    return `<tr class="${r.mode ? 'closed' : 'open'}"><td>${r.i + 1}</td><td class="l">${t}</td><td class="l md">${r.mode ? 'เปิดชดเชย' : 'ปิดชดเชย'}</td><td>${r.m}</td><td>${r.r/10}</td><td>${r.tr}</td><td>${fmt(r.d,0)}</td><td>${fmt(r.mm,2)}</td><td>${fmt(r.ma,2)}</td><td>${settleTxt(r)}</td><td>${fmt(r.ov,1)}</td><td class="l">${ENDN[r.end] || r.end}${r.sl ? ' <span class="tag">แตะขอบ</span>' : ''}</td><td>${has ? `<input type="checkbox" data-cmp="${r.run}" ${cmpSel.has(r.run) ? 'checked' : ''} style="width:auto">` : ''}</td><td><button class="danger" data-del="${r.i}" style="padding:2px 8px">ลบ</button></td></tr>`;
  }).join('');
  $('#tblRes').innerHTML = head + (rows || `<tr><td colspan="14" class="l" style="color:var(--mute)">ยังไม่มีผล — ลองกด "เริ่มทดลอง" ดูเลย</td></tr>`);
}
function avg(a){ return a.length ? a.reduce((s, v) => s + v, 0) / a.length : NaN; }
function renderSummary(){
  const ok = results.filter(r => r.end === 0 || r.end === 1);
  const keys = [...new Set(ok.map(r => r.m + '|' + r.r))].sort((a, b) => { const [m1, r1] = a.split('|').map(Number), [m2, r2] = b.split('|').map(Number); return m1 - m2 || r1 - r2; });
  const head = `<tr><th class="l">มวล</th><th class="l">เชือก</th><th>n ปิด/เปิด</th><th>θmax เคลื่อนที่ ปิด</th><th>θmax เคลื่อนที่ เปิด</th><th>ลดลง</th><th>θmax หลังถึงเป้า ปิด</th><th>เปิด</th><th>เวลานิ่ง ปิด s</th><th>เวลานิ่ง เปิด s</th><th>เร็วขึ้น</th></tr>`;
  const rows = keys.map(k => {
    const [m, r] = k.split('|').map(Number);
    const o = ok.filter(x => x.m === m && x.r === r && x.mode === 0), c = ok.filter(x => x.m === m && x.r === r && x.mode === 1);
    const om = avg(o.map(x => x.mm)), cm = avg(c.map(x => x.mm)), oa = avg(o.map(x => x.ma)), ca = avg(c.map(x => x.ma));
    const os = avg(o.filter(x => x.set).map(x => x.st)), cs = avg(c.filter(x => x.set).map(x => x.st));
    const oEst = o.some(x => x.set === 2 || !x.set), cEst = c.some(x => x.set === 2 || !x.set);
    const dTh = om - cm, dPct = dTh / om * 100, dT = os - cs;
    return `<tr><td class="l">${m} g</td><td class="l">${r/10} cm</td><td>${o.length}/${c.length}</td><td>${fmt(om,2)}°</td><td>${fmt(cm,2)}°</td><td class="${dTh > 0 ? 'good' : ''}">${isFinite(dTh) ? fmt(dTh,2) + '° (' + fmt(dPct,0) + '%)' : '–'}</td><td>${fmt(oa,2)}°</td><td>${fmt(ca,2)}°</td><td>${oEst && isFinite(os) ? '~' : ''}${fmt(os,2)}</td><td>${cEst && isFinite(cs) ? '~' : ''}${fmt(cs,2)}</td><td class="${dT > 0 ? 'good' : ''}">${isFinite(dT) ? (oEst || cEst ? '~' : '') + fmt(dT,2) + ' s' : '–'}</td></tr>`;
  }).join('');
  $('#tblSum').innerHTML = head + (rows || `<tr><td colspan="11" class="l" style="color:var(--mute)">ทดลองทั้ง 2 กรณีด้วยมวล+เชือกเดียวกัน แล้วตารางนี้จะคำนวณให้เอง</td></tr>`);
}
function suggestTrial(){
  const m = +$('#fMass').value, r = +$('#fRope').value;
  const n = results.filter(x => x.m === m && x.r === r && x.mode === mode && (x.end === 0 || x.end === 1)).length;
  $('#fTrial').value = n + 1;
}
function drawCmp(){
  const sel = [...cmpSel].filter(id => runs.has(id) && runs.get(id).pts.length);
  $('#cmpBox').style.display = sel.length ? 'block' : 'none';
  if (!sel.length) return;
  // สีตามกรณี: ปิดชดเชย = ส้ม, เปิดชดเชย = น้ำเงิน; รอบที่ 2+ ของกรณีเดียวกันใช้เส้นประ
  const dashes = [[], [6,4], [2,3], [10,3,2,3]], cnt = [0, 0];
  let tEnd = 2, m = 2;
  const sty = sel.map(id => { const R = runs.get(id), k = R.mode ? 1 : 0; return { c:css(k ? '--acc' : '--acc2'), dash:dashes[cnt[k]++ % 4] }; });
  const series = sel.map((id, i) => { const R = runs.get(id); for (const p of R.pts){ tEnd = Math.max(tEnd, p.rt); m = Math.max(m, Math.abs(p.th)); } return { pts:R.pts.map(p => [p.rt, p.th]), c:sty[i].c, dash:sty[i].dash }; });
  $('#cmpLegend').innerHTML = sel.map((id, i) => { const R = runs.get(id); return `<span><i style="background:${sty[i].c}${sty[i].dash.length ? ';opacity:.6' : ''}"></i>#${id} ${R.mode ? 'เปิดชดเชย' : 'ปิดชดเชย'} ${R.mass}g ${R.rope/10}cm</span>`; }).join('');
  chart($('#cvCmp'), { x0:0, x1:Math.min(tEnd, 30), y0:-m*1.1, y1:m*1.1, xu:'s', series });
}

// ------------------------------------------------------------ CSV (กราฟรอบล่าสุด)
function download(name, text){
  const a = document.createElement('a'); a.href = URL.createObjectURL(new Blob(['﻿' + text], { type:'text/csv' })); a.download = name;
  document.body.appendChild(a); a.click(); setTimeout(() => { URL.revokeObjectURL(a.href); a.remove(); }, 500);
}
$('#btnRunCsv').onclick = () => {
  if (!curRun || !curRun.pts.length) return toast('ยังไม่มีข้อมูลรอบล่าสุด');
  const R = curRun;
  const rows = ['t_s,x_mm,v_mms,theta_deg,omega_dps,amp_deg,a_mms2,state'].concat(R.pts.map(p => [p.rt.toFixed(3), p.x.toFixed(2), p.v.toFixed(1), p.th.toFixed(3), p.om.toFixed(2), p.amp.toFixed(3), p.a.toFixed(0), p.st].join(',')));
  download(`run${R.id}_${R.mode ? 'closed' : 'open'}_${R.mass}g_${R.rope/10}cm_t${R.trial}.csv`, rows.join('\r\n'));
};

// ------------------------------------------------------------ config
const CF = { spm:'#cSpm', smin:'#cSmin', smax:'#cSmax', axis:'#cAxis', ginv:'#cGinv', dinv:'#cDinv', com:'#cCom', z1:'#cZ1', wc:'#cWc', z2:'#cZ2', alim:'#cAlim', vlim:'#cVlim',
             ppr:'#cPpr', rpm:'#cRpm', emar:'#cEmar', lim:'#cLim' };
function fillCfg(c){
  cfg = c; for (const k in CF) if (c[k] !== undefined) $(CF[k]).value = c[k];
  $('#cLead').value = +(c.ppr / c.spm).toFixed(3);
  renderGains(); renderMotor(); applyLimUi(); updateRunHints();
}
// ความเร็วรถสูงสุดที่ใช้ได้ = min(v สูงสุดรวม, รอบสูงสุด, พัลส์สูงสุด 20 kHz) — สูตรเดียวกับ Board1
function vCapOf(c){ const spm = +c.spm || 1; return Math.min(+c.vlim, (+c.rpm)/60*(+c.ppr)/spm, 19999/spm); }
const rpmOf = (v, c) => v * (+c.spm) / (+c.ppr) * 60;
function formCfg(){ const o = {}; for (const k in CF) o[k] = $(CF[k]).value; return o; }
function renderMotor(){
  const c = formCfg(), vc = vCapOf(c), lead = +c.ppr / +c.spm;
  $('#motHint').innerHTML = `${fmt(+c.spm,2)} steps/mm · บอลสกรูหมุน 1 รอบ = ${fmt(lead,2)} mm · รถวิ่งได้เร็วสุด <b>${fmt(vc,0)} mm/s</b> (มอเตอร์ ${fmt(rpmOf(vc, c),0)} rpm, พัลส์ ${fmt(vc * c.spm / 1000,1)} kHz)`;
}
function applyLimUi(){
  const lim = limOn();
  $('#limOff').style.display = lim ? 'none' : 'inline-block';
  $('#swHome').style.display = $('#swEnd').style.display = lim ? '' : 'none';
  $('#btnHomeMain').textContent = lim ? '🏠 Back to origin (วิ่งหาสวิตช์ HOME + ตั้งศูนย์)' : '🏠 Back to origin (กลับ 0 mm)';
  $('#ctlHint').textContent = lim ? 'เปิดเครื่องทุกครั้ง → กด Back to origin ก่อน · ชน HOME/END ระหว่างวิ่ง รถจะหยุดทันที แล้วกด Back to origin เพื่อกลับมาเริ่มใหม่'
    : 'ยังไม่ใช้ Limit switch: เปิดเครื่องแล้ว jog รถไปหัวราง → กด 📍 Set Zero เอง 1 ครั้ง · จากนั้น Back to origin = วิ่งกลับ 0 mm (ติดสวิตช์แล้วไปเปิดที่ ตั้งค่าระบบ → Limit switch)';
}
// เป้าหมายการทดลอง (สูตรเดียวกับ Board1) → โชว์ระยะจริง + เตือนถ้าเร็วเกินมอเตอร์
function runPlan(){
  if (!cfg) return null;
  const ret = $('#fRet').checked, toEnd = $('#fToEnd').checked;
  const start = ret ? 0 : curX, tgt = toEnd ? +cfg.smax - +cfg.emar : start + (+$('#fDist').value || 0);
  return { start, tgt, dist:tgt - start, ret, toEnd };
}
function updateRunHints(){
  $('#fDist').disabled = $('#fToEnd').checked;
  if (!cfg) return;
  const P = runPlan(), vc = vCapOf(cfg), v = +$('#fVmax').value, rpm = rpmOf(Math.min(v, vc), cfg);
  if ($('#fToEnd').checked && document.activeElement !== $('#fDist')) $('#fDist').value = Math.round(P.dist);
  const over = v > vc + 0.5;
  $('#spdHint').innerHTML = `วิ่ง ${fmt(P.start,0)} → ${fmt(P.tgt,0)} mm (ระยะ ${fmt(P.dist,0)} mm) · มอเตอร์ ${fmt(rpm,0)} rpm` +
    (over ? ` · <b class="bad">v เกินที่มอเตอร์ไหว จะถูกจำกัดที่ ${fmt(vc,0)} mm/s</b>` : ` · <b class="ok">ไม่เกิน ${cfg.rpm} rpm ✓</b>`);
}
['#fToEnd', '#fRet', '#fDist', '#fVmax'].forEach(s => $(s).addEventListener('input', updateRunHints));
['#cPpr', '#cLead'].forEach(s => $(s).addEventListener('input', () => { const ld = +$('#cLead').value; if (ld > 0) $('#cSpm').value = +($('#cPpr').value / ld).toFixed(3); renderMotor(); }));
$('#cSpm').addEventListener('input', () => { const s = +$('#cSpm').value; if (s > 0) $('#cLead').value = +($('#cPpr').value / s).toFixed(3); renderMotor(); });
['#cRpm', '#cVlim'].forEach(s => $(s).addEventListener('input', renderMotor));
async function loadCfg(){ try { fillCfg(await api('/api/config')); } catch(e){ setTimeout(loadCfg, 2000); } }
function gains(L, z1, w2, z2){ const w1 = Math.sqrt(9.81 / L); w2 = Math.min(w2, 0.8 * w1); return { w1, T:2 * Math.PI / w1, k1:w2*w2, k2:2*z1*w2*w2/w1 + 2*z2*w2, k3:4*L*z1*z2*w1*w2, k4:2*L*z1*(w1*w1 - w2*w2)/w1 }; }
function renderGains(){
  const com = +$('#cCom').value || 0, z1 = +$('#cZ1').value, wc = +$('#cWc').value, z2 = +$('#cZ2').value;
  const rows = [150, 200, 250].map(r => { const L = (r + com) / 1000, g = gains(L, z1, wc, z2);
    return `<tr><td class="l">${r/10} cm</td><td>${fmt(L,3)}</td><td>${fmt(g.T,3)}</td><td>${fmt(g.w1,2)}</td><td>${fmt(g.k1,2)}</td><td>${fmt(g.k2,2)}</td><td>${fmt(g.k3,2)}</td><td>${fmt(g.k4,3)}</td></tr>`; }).join('');
  $('#tblGain').innerHTML = `<tr><th class="l">เชือก</th><th>L จริง m</th><th>คาบแกว่ง s</th><th>ω1 rad/s</th><th>K1</th><th>K2</th><th>K3</th><th>K4</th></tr>` + rows;
}
['#cCom', '#cZ1', '#cWc', '#cZ2'].forEach(s => $(s).addEventListener('input', renderGains));
$('#btnSaveCfg').onclick = async () => {
  const body = {}; for (const k in CF) body[k] = $(CF[k]).value;
  try { fillCfg(await api('/api/config', body)); toast('บันทึกค่าตั้งแล้ว'); } catch(e){ toast('⚠ บันทึกไม่สำเร็จ'); }
};
$('#btnResetCfg').onclick = async () => { if (!confirm('คืนค่าตั้งทั้งหมดเป็นค่าเริ่มต้น?')) return; try { fillCfg(await api('/api/config', { reset:1 })); } catch(e){} };

// ------------------------------------------------------------ controls
document.querySelectorAll('[data-jog]').forEach(b => b.onclick = () => cmd('jog', { d:b.dataset.jog, sp:$('#jogSp').value }));
$('#btnZero').onclick = () => { if (confirm(limOn() ? 'ตั้งตำแหน่งตอนนี้เป็น 0 mm เอง (ไม่ใช้สวิตช์ HOME)?' : 'รถอยู่ที่หัวรางแล้วใช่ไหม? ตั้งตำแหน่งตอนนี้เป็น 0 mm')) cmd('zero'); };
$('#btnHomeMain').onclick = $('#btnHomeAlert').onclick = () => { cmd('home'); toast(limOn() ? '🏠 กำลังวิ่งหาสวิตช์ HOME…' : '🏠 กำลังกลับ 0 mm…'); };
$('#btnHome').onclick = () => cmd('goto', { p:0, sp:$('#jogSp').value });
$('#btnCalib').onclick = () => cmd('calib');
$('#stopFab').onclick = () => cmd('stop');
document.addEventListener('keydown', e => { if (e.key === 'Escape' || (e.key === ' ' && e.target === document.body)){ e.preventDefault(); cmd('stop'); } });
$('#vLive').onclick = () => setView('live');
$('#vRun').onclick = () => setView('run');
function setMode(m){ mode = m; store.set('mode', m); $('#mOpen').classList.toggle('on', m === 0); $('#mClosed').classList.toggle('on', m === 1); suggestTrial(); }
$('#mOpen').onclick = () => setMode(0);
$('#mClosed').onclick = () => setMode(1);
const FORM = ['fMass', 'fRope', 'fDist', 'fVmax', 'fAmax', 'fThr', 'fHold', 'fTout'];
FORM.forEach(id => { const v = store.get(id, null); if (v !== null) $('#' + id).value = v; $('#' + id).addEventListener('change', () => { store.set(id, $('#' + id).value); if (id === 'fMass' || id === 'fRope') suggestTrial(); }); });
['fToEnd', 'fRet'].forEach(id => { const v = store.get(id, null); if (v !== null) $('#' + id).checked = !!v; $('#' + id).addEventListener('change', () => store.set(id, $('#' + id).checked)); });
$('#btnRun').onclick = async () => {
  const P = runPlan();
  const p = { mode, mass:$('#fMass').value, rope:$('#fRope').value, trial:$('#fTrial').value, dist:$('#fDist').value, vmax:$('#fVmax').value, amax:$('#fAmax').value, thr:$('#fThr').value, hold:$('#fHold').value, tout:$('#fTout').value,
              ret:$('#fRet').checked ? 1 : 0, toend:$('#fToEnd').checked ? 1 : 0 };
  pendingParams = { ...p, tgt:P ? P.tgt : undefined };
  if (await cmd('run', p)) toast(`เริ่มทดลอง: ${mode ? 'เปิดระบบชดเชย' : 'ปิดระบบชดเชย'} · ${p.mass} g · ${p.rope/10} cm` + (P ? ` · ไป ${fmt(P.tgt,0)} mm` : ''));
};
$('#btnBack').onclick = () => cmd('goto', { p:0, sp:$('#jogSp').value });
$('#btnClear').onclick = async () => { if (!confirm('ลบผลการทดลองทั้งหมด? (โหลด CSV เก็บไว้ก่อนนะ) ลบแล้วกู้ไม่ได้')) return; await api('/api/results/clear', { x:1 }); };
$('#tblRes').addEventListener('click', async e => {
  const d = e.target.closest('[data-del]');
  if (d){ if (!confirm(`ลบผลรายการ #${+d.dataset.del + 1}?`)) return; await api('/api/results/del', { i:d.dataset.del }); return; }
});
$('#tblRes').addEventListener('change', e => {
  const c = e.target.closest('[data-cmp]'); if (!c) return;
  const id = +c.dataset.cmp; if (c.checked) cmpSel.add(id); else cmpSel.delete(id);
  store.set('cmp', [...cmpSel]); queueDraw();
});
$('#lnkCsv').addEventListener('click', e => {
  if (!DEMO) return; e.preventDefault();
  const rows = ['no,mode,mass_g,rope_mm,trial,dist_mm,max_swing_moving_deg,max_swing_after_deg,settle_s,settle_type,end_reason'].concat(results.map(r => [r.i + 1, r.mode ? 'closed' : 'open', r.m, r.r, r.tr, r.d, r.mm.toFixed(3), r.ma.toFixed(3), r.st.toFixed(3), ['none','measured','estimated'][r.set], r.end].join(',')));
  download('gantry_results_demo.csv', rows.join('\r\n'));
});
window.addEventListener('resize', queueDraw);
if (window.matchMedia) matchMedia('(prefers-color-scheme: dark)').addEventListener('change', queueDraw);

// ======================================================================
//  DEMO: จำลอง Board1+Board2 ในเบราว์เซอร์ (เปิดไฟล์นี้ตรง ๆ หรือใส่ ?demo)
//  ใช้สมการ/ลอจิกเดียวกับเฟิร์มแวร์ ไว้ซ้อมใช้หน้าเว็บก่อนมีของจริง
// ======================================================================
const Demo = (() => {
  const G = 9.81, DT = 1/500;
  const CDEF = { spm:40, smin:-5, smax:300, com:20, z1:.5, wc:4, z2:1, alim:3000, vlim:450, axis:0, ginv:0, dinv:0, lim:0, ppr:400, rpm:600, emar:20 };
  const isRun = s => (s >= 3 && s <= 5) || s === 8;
  const D = { boot: 12345, b1s: 777, ring: [], idx: 1, logs: [], logId: 1, res: [], rv: 1, cfg: { ...CDEF, synced:1 }, ret: null, tgt: 0,
    off: 60, lh: false, le: false, homed: false, latch: 0, hp: 0,   // สวิตช์ HOME อยู่ที่ตำแหน่งจริง 0, END ที่ 330 mm
    st: 0, tick: 0, x: 0, v: 0, a: 0, th: 0, om: 0, thm: 0, amp: 0, zero: false, cal: false, run: 0, runId: 0, P: null, prof: null, t0: 0, K: null, m: null, wn: Math.sqrt(G/.22), still: 0, wait: 0, calN: 0 };
  const log = (lv, t) => { D.logs.push([D.logId++, lv, 1, t]); if (D.logs.length > 30) D.logs.shift(); };
  // LPF ไจโร Butterworth ลำดับ 2 ที่ 4 Hz (ตรงกับ GYRO_LPF_HZ ใน Board1)
  const F = (() => { const k = Math.tan(Math.PI*4*DT), q = Math.SQRT1_2, n = 1/(1 + k/q + k*k); return { b0:k*k*n, b1:2*k*k*n, b2:k*k*n, a1:2*(k*k - 1)*n, a2:(1 - k/q + k*k)*n, z1:0, z2:0 }; })();
  const lpf = x => { const y = F.b0*x + F.z1; F.z1 = F.b1*x - F.a1*y + F.z2; F.z2 = F.b2*x - F.a2*y; return y; };
  function plan(from, to, vmax, amax){ const d = Math.abs(to - from), s = to >= from ? 1 : -1; let vp, ta, tc; if (d < vmax*vmax/amax){ vp = Math.sqrt(d*amax); ta = vp/amax; tc = 0; } else { vp = vmax; ta = vmax/amax; tc = (d - vmax*vmax/amax)/vmax; } return { x0:from, d, s, vp, a:amax, ta, tc, T:2*ta + tc, tgt:from + s*d }; }
  function ev(P, t){ let px, pv, pa; if (t <= 0){ px = pv = pa = 0; } else if (t < P.ta){ px = .5*P.a*t*t; pv = P.a*t; pa = P.a; } else if (t < P.ta + P.tc){ px = .5*P.a*P.ta*P.ta + P.vp*(t - P.ta); pv = P.vp; pa = 0; } else if (t < P.T){ const td = P.T - t; px = P.d - .5*P.a*td*td; pv = P.a*td; pa = -P.a; } else { px = P.d; pv = 0; pa = 0; } return [P.x0 + P.s*px, P.s*pv, P.s*pa]; }
  function swingFree(from, to, vmax, amax, Tp){ const d = Math.abs(to - from); for (let n = 1; n <= 20; n++){ const ta = n*Tp; let v = vmax; if (v*ta > d) v = d/ta; const a = v/ta; if (a <= amax) return plan(from, to, v, a); } return plan(from, to, vmax, amax); }
  function setV(v){ const c = D.cfg, vl = vCapOf(c); v = Math.max(-vl, Math.min(vl, v)); if (+c.lim && D.lh && v < 0) v = 0; if (+c.lim && D.le && v > 0) v = 0; if (D.zero){ const dp = c.smax - D.x, dn = D.x - c.smin, vp = dp > 0 ? Math.sqrt(2*c.alim*dp) : 0, vn = dn > 0 ? Math.sqrt(2*c.alim*dn) : 0; if (v > vp){ v = vp; D.sh = true; } if (v < -vn){ v = -vn; D.sh = true; } } D.a = (v - D.v)/DT; D.v = v; }
  function finish(reason, t){
    const P = D.prof, m = D.m, Q = D.P, R = { i:0, ep:Math.floor(Date.now()/1000), run:D.runId, mode:+Q.mode, set:0, end:reason, sl:D.sh ? 1 : 0, m:+Q.mass, r:+Q.rope, tr:+Q.trial, d:+Q.dist, v:+Q.vmax, a:+Q.amax, T:P.T, mm:m.mm, ma:m.ma, st:-1, tt:-1, fe:D.x - P.tgt, ov:m.ov, th:+Q.thr, ac:m.ac };
    if (reason === 0){ R.set = 1; R.st = Math.max(0, m.bad - P.T); }
    else if (reason === 1 && m.A1 > 0 && D.amp < m.A1 && D.amp > D.P.thr && t - m.t1 > 2){ const lam = Math.log(m.A1/D.amp)/(t - m.t1); R.set = 2; R.st = m.t1 + Math.log(m.A1/D.P.thr)/lam - P.T; }
    if (R.st >= 0) R.tt = P.T + R.st;
    if (reason === 5){ R.mm = R.ma = R.ov = R.fe = R.sl = 0; R.T = 0; }
    R.i = D.res.length; D.res.push(R); D.rv++;
    log(reason === 0 ? 0 : 1, `จบ Run#${D.runId} (${ENDN[reason]}) θmax=${m.mm.toFixed(2)}° settle=${R.st.toFixed(2)}s`);
    D.st = Math.abs(D.v) > .01 ? 6 : 0;
  }
  function step(){
    D.tick++;
    // ---- plant: ลูกตุ้มไม่เชิงเส้น + หน่วงอากาศนิดหน่อย ----
    const L = ((D.P ? +D.P.rope : 200) + D.cfg.com)/1000, sub = 5, h = DT/sub;
    const hand = D.st === 3 || D.st === 2 ? 4 : 0;   // ตอนรอนิ่ง/คาลิเบรต = เหมือนเอามือจับลูกตุ้มให้นิ่ง
    for (let i = 0; i < sub; i++){ const thdd = (-G*Math.sin(D.th) - D.a/1000*Math.cos(D.th))/L - (.025 + hand)*D.om; D.om += thdd*h; D.th += D.om*h; }
    D.x += D.v*DT;
    const omD = lpf(D.om*57.2958 + (Math.random() - .5)*.15);
    D.thm += omD*DT; D.thm -= D.thm*DT/(D.st >= 3 && D.st <= 5 ? 2 : 3);   // τ ตอนทดลอง 2 วิ (ตรงกับ TAU_LEAK_RUN)
    D.amp = Math.sqrt(D.thm*D.thm + (omD/D.wn)**2);
    const tp = D.x + D.off, limOnD = !!+D.cfg.lim; D.lh = limOnD && tp <= 0; D.le = limOnD && tp >= 330;
    if (D.st !== 7 && ((D.lh && D.v < -.01) || (D.le && D.v > .01))){
      const w = D.le ? 2 : 1; D.v = 0; D.a = 0;
      if (D.st === 4 || D.st === 5) finish(6, (D.tick - D.t0)*DT);
      D.st = 0; D.zero = false; D.homed = false; D.latch = w;
      log(2, w === 2 ? `ชนลิมิตท้าย (END) ที่ x=${D.x.toFixed(0)} mm! กด Back to origin` : `ชนลิมิต HOME ที่ x=${D.x.toFixed(0)} mm! กด Back to origin`);
    }
    if (D.st === 7){
      if (D.hp === 0){
        if (D.lh){ D.v = 0; D.x = -8; D.off = 8; D.zero = true; D.prof = plan(D.x, 0, 30, 600); D.t0 = D.tick; D.hp = 1; }
        else setV(Math.max(-30, D.v - 600*DT));
      } else {
        const t = (D.tick - D.t0)*DT, [xr, vr] = ev(D.prof, t); setV(vr + 5*(xr - D.x));
        if (t > D.prof.T + .1){ D.st = 0; D.homed = true; D.latch = 0; log(0, 'Back to origin เสร็จ ✓ รถอยู่ที่ 0 mm พร้อมทดลอง'); }
      }
    }
    if (D.st === 0) setV(0);
    else if (D.st === 6){ const dv = 3000*DT; setV(Math.abs(D.v) <= dv ? 0 : D.v - Math.sign(D.v)*dv); if (D.v === 0) D.st = 0; }
    else if (D.st === 2){ setV(0); if (++D.calN >= 1000){ D.cal = true; D.thm = 0; D.st = 0; log(0, 'คาลิเบรตผ่าน bias=0.12°/s sd=0.05'); } }
    else if (D.st === 1){ const t = (D.tick - D.t0)*DT, [xr, vr] = ev(D.prof, t); setV(vr + 5*(xr - D.x)); if (t > D.prof.T + .1) D.st = 0; }
    else if (D.st === 8){ const t = (D.tick - D.t0)*DT, [xr, vr] = ev(D.ret, t); setV(vr + 5*(xr - D.x)); if (t > D.ret.T + .1){ D.st = 3; D.wait = D.tick; D.still = 0; } }
    else if (D.st === 3){ setV(0); D.still = D.amp < .6 ? D.still + 1 : 0;
      if (D.still >= 250){ D.prof = plan(D.x, D.tgt, +D.P.vmax, +D.P.amax); D.P.dist = D.tgt - D.x; D.t0 = D.tick; D.m = { mm:0, ma:0, bad:0, ov:0, ac:0, A1:-1, t1:0 }; D.sh = false; D.st = 4; }
      else if ((D.tick - D.wait)*DT > 15){ log(1, 'ลูกตุ้มไม่นิ่ง จับให้นิ่งแล้วกดใหม่'); D.prof = plan(D.x, D.x, 1, 1); D.m = { mm:0, ma:0, bad:0, ov:0, ac:0, A1:-1, t1:0 }; finish(5, 0); } }
    else if (D.st === 4 || D.st === 5){
      const t = (D.tick - D.t0)*DT, [xr, vr, ar] = ev(D.prof, t), K = D.K;
      if (+D.P.mode === 1){ let a = ar + K.k1*(xr - D.x) + K.k2*(vr - D.v) + K.k3*D.thm/57.2958*1000 + K.k4*omD/57.2958*1000; a = Math.max(-D.cfg.alim, Math.min(D.cfg.alim, a)); setV(D.v + a*DT);
        if (D.sh){ log(1, `ชดเชยจนรถแตะขอบ x=${D.x.toFixed(0)} mm หยุดรอบนี้`); finish(3, t); return; } }
      else setV(vr + 5*(xr - D.x));
      const m = D.m, ab = Math.abs(D.thm);
      if (t <= D.prof.T) m.mm = Math.max(m.mm, ab); else m.ma = Math.max(m.ma, ab);
      m.ov = Math.max(m.ov, D.prof.s*(D.x - D.prof.tgt)); m.ac = Math.max(m.ac, Math.abs(D.a));
      if (m.A1 < 0 && t >= D.prof.T + 1){ m.A1 = D.amp; m.t1 = t; }
      if (t > D.prof.T) D.st = 5;
      const ok = t > D.prof.T && D.amp < +D.P.thr && Math.abs(D.v) < 5; if (!ok) m.bad = t;
      if (t > D.prof.T && t - m.bad >= +D.P.hold) finish(0, t); else if (t >= +D.P.tout) finish(1, t);
    }
    if (D.tick % 10 === 0){
      const rs = isRun(D.st), rt = (D.st === 4 || D.st === 5) ? (D.tick - D.t0)*DT : 0;
      D.ring.push([D.idx++, Math.round(D.tick*2), rs ? D.runId : 0, rt, D.x, D.v, D.thm, omD, D.amp, D.a, D.st, rs ? +D.P.mode : 0, 1 | (D.cal ? 2 : 0) | (D.zero ? 4 : 0) | 32 | (D.lh ? 64 : 0) | (D.le ? 128 : 0), 0, 410,
        (D.homed ? 1 : 0) | (D.latch === 1 ? 2 : 0) | (D.latch === 2 ? 4 : 0)]);
      if (D.ring.length > 400) D.ring.shift();
    }
  }
  setInterval(() => { for (let i = 0; i < 10; i++) step(); }, 20);
  setTimeout(() => { D.th = .12; log(0, 'Board1 บูตเพราะ: ไฟเข้าใหม่ (ไฟดับ/สายหลวม/ขา EN)'); log(0, 'B1 192.168.1.23 คุยกับ B2 192.168.1.10 ได้แล้ว (โหมดจำลอง)'); D.st = 2; }, 300);
  function handle(path, body){
    const u = new URL(path, 'http://x'), q = Object.fromEntries(u.searchParams);
    if (u.pathname === '/api/state'){
      const since = +q.since, logS = +q.log; let s = D.ring.filter(r => r[0] > since); if (since === 0) s = s.slice(-120); s = s.slice(0, 120);
      return { boot:D.boot, up:1, b1:1, age:20, rssi:-48, rssi2:-52, loss:0.2, cl:0, q:0, cfgOk:1, rv:D.rv, nres:D.res.length, fs:1,
        net:0, ssid:'DemoWiFi_2.4G', ip:'192.168.1.10', b1ip:'192.168.1.23', b1peer:'192.168.1.10', b1rst:1, b1rb:0, b1drop:0, b1up:Math.round(D.tick/500), b2rst:1,
        tm:D.ring[D.ring.length - 1] || null, gap:0, s, last:s.length ? s[s.length - 1][0] : since, logs:D.logs.filter(l => l[0] > logS) };
    }
    if (u.pathname === '/api/cmd'){
      const c = body.c;
      const zh = +D.cfg.lim ? 'กด Back to origin ก่อน' : 'jog รถไปหัวราง แล้วกด Set Zero ก่อน';
      if (c === 'stop'){
        if (D.st === 4 || D.st === 5) finish(2, (D.tick - D.t0)*DT);
        else if (D.st === 8 || D.st === 3){ log(1, `ยกเลิก Run#${D.runId} (ยังไม่ได้เริ่มวิ่ง ไม่ลงผล)`); D.st = Math.abs(D.v) > .01 ? 6 : 0; }
        else if (D.st) D.st = 6;
        log(1, 'STOP'); return { ok:true };
      }
      if (D.st !== 0 && c !== 'stop'){ log(1, 'ไม่รับคำสั่ง: เครื่องยังไม่ว่าง'); return { ok:true }; }
      if (c === 'jog' || c === 'goto'){
        if (c === 'goto' && !D.zero){ log(1, zh); return { ok:true }; }
        let tg = c === 'jog' ? D.x + +body.d : +body.p; if (D.zero) tg = Math.max(D.cfg.smin, Math.min(D.cfg.smax, tg));
        if ((D.le && tg > D.x) || (D.lh && tg < D.x)){ log(1, 'ทางนี้ติดลิมิตสวิตช์อยู่ ขยับไม่ได้'); return { ok:true }; }
        D.prof = plan(D.x, tg, +body.sp || 50, 600); D.t0 = D.tick; D.st = 1; }
      if (c === 'zero'){ D.off += D.x; D.x = 0; D.zero = true; D.latch = 0; log(0, 'ตั้งจุดศูนย์แล้ว (0 mm)'); }
      if (c === 'home'){
        if (+D.cfg.lim){ D.hp = 0; D.zero = false; D.homed = false; D.st = 7; log(0, 'Back to origin: วิ่งหา HOME...'); }
        else if (!D.zero) log(1, 'ยังไม่ได้ใช้ Limit switch: jog รถไปหัวราง แล้วกด Set Zero ก่อน 1 ครั้ง');
        else { D.prof = plan(D.x, 0, 50, 600); D.t0 = D.tick; D.st = 1; log(0, 'Back to origin: กลับ 0 mm'); }
      }
      if (c === 'calib'){ D.calN = 0; D.st = 2; log(0, 'คาลิเบรตไจโร 2 วิ ห้ามแตะลูกตุ้ม...'); }
      if (c === 'run'){
        if (!D.zero){ log(1, 'ไม่รับ RUN: ' + zh); return { ok:true }; }
        const C = D.cfg, Q = { ...body }, vc = vCapOf(C);
        if (+Q.vmax > vc){ log(1, `v ${(+Q.vmax).toFixed(0)} mm/s เกินที่มอเตอร์ไหว → ใช้ ${vc.toFixed(0)} mm/s (เพดาน ${C.rpm} rpm)`); Q.vmax = vc; }
        const start = +Q.ret ? 0 : D.x, tg = +Q.toend ? +C.smax - +C.emar : start + +Q.dist;
        if (start < C.smin){ log(1, +Q.ret ? `ไม่รับ RUN: หัวราง ${C.smin} mm ต้องติดลบ เช่น -5` : `ไม่รับ RUN: รถอยู่ ${start.toFixed(0)} mm ต่ำกว่าหัวราง (${C.smin})`); return { ok:true }; }
        if (tg < C.smin || tg > C.smax){ log(1, `ไม่รับ RUN: เป้า ${tg.toFixed(0)} mm เกินขอบราง (${C.smin}..${C.smax})`); return { ok:true }; }
        if (Math.abs(tg - start) < 10){ log(1, `ไม่รับ RUN: ระยะวิ่งสั้นไป (${(tg - start).toFixed(0)} mm)`); return { ok:true }; }
        Q.dist = tg - start; D.P = Q; D.tgt = tg;
        const L = (+Q.rope + C.com)/1000; D.wn = Math.sqrt(G/L); D.K = gains(L, C.z1, C.wc, C.z2);
        D.runId++; D.prof = plan(D.x, D.x, 1, 1); D.m = { mm:0, ma:0, bad:0, ov:0, ac:0, A1:-1, t1:0 }; D.wait = D.tick; D.still = 0;
        log(0, `Run#${D.runId} ${+Q.mode ? 'ชดเชย' : 'ไม่ชดเชย'} ${start.toFixed(0)}→${tg.toFixed(0)} mm L=${L.toFixed(3)} m`);
        if (Math.abs(D.x - start) > 1){ D.ret = swingFree(D.x, start, +Q.vmax, +Q.amax, 2*Math.PI/D.wn); D.t0 = D.tick; D.st = 8; log(0, `กลับหัวรางก่อน (${D.ret.T.toFixed(1)} วิ แบบไม่ให้ลูกตุ้มแกว่ง)`); }
        else D.st = 3;
      }
      return { ok:true };
    }
    if (u.pathname === '/api/config'){ if (body){ if (body.reset) Object.assign(D.cfg, CDEF); else for (const k in body) D.cfg[k] = +body[k]; if (!+D.cfg.lim) D.latch = 0; } return { ...D.cfg }; }
    if (u.pathname === '/api/results') return D.res.map(r => ({ ...r }));
    if (u.pathname === '/api/results/del'){ D.res.splice(+body.i, 1); D.res.forEach((r, i) => r.i = i); D.rv++; return { ok:true }; }
    if (u.pathname === '/api/results/clear'){ D.res = []; D.rv++; return { ok:true }; }
    return { ok:false };
  }
  return { handle };
})();

// ------------------------------------------------------------ start
if (DEMO) $('#demoTag').style.display = 'inline-block';
setMode(mode); loadCfg(); poll(); queueDraw();
</script>
</body>
</html>
)rawliteral";
