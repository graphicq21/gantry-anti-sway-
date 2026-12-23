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
      <h2>ทดลองวิ่งไป-กลับ <span class="sp"></span><span class="tag">แบบคลิป AntiSway</span></h2>
      <div class="seglbl">กรณีทดลอง</div>
      <div class="row">
        <button class="seg" id="mOpen" data-mode="0">ปิดระบบกันแกว่ง<br><small>วิ่งธรรมดา (open-loop)</small></button>
        <button class="seg" id="mClosed" data-mode="1">เปิดระบบกันแกว่ง<br><small>โปรไฟล์ไม่แกว่ง + MPU6050</small></button>
      </div>
      <div class="grid3" style="margin-top:10px">
        <label>มวลลูกตุ้ม<select id="fMass"><option value="100">100 g</option><option value="200">200 g</option><option value="500">500 g</option></select></label>
        <label>ความยาวเชือก<select id="fRope"><option value="150">15 cm</option><option value="200" selected>20 cm</option><option value="250">25 cm</option></select></label>
        <label>ครั้งที่<input id="fTrial" type="number" value="1" min="1" max="999"></label>
        <label>ไป-กลับกี่รอบ<select id="fTrips"><option value="1">1 รอบ</option><option value="2" selected>2 รอบ</option><option value="3">3 รอบ</option><option value="4">4 รอบ</option></select></label>
        <label>v สูงสุด (mm/s)<input id="fVmax" type="number" value="70" step="5"></label>
        <label>a (mm/s²)<input id="fAmax" type="number" value="800" step="100"></label>
        <label>จอดที่ปลายราง (s)<input id="fDwell" type="number" value="1" step="0.5" min="0.3" max="10"></label>
        <label>เกณฑ์นิ่ง (°)<input id="fThr" type="number" value="1" step="0.1"></label>
        <label>นิ่งต่อเนื่อง (s)<input id="fHold" type="number" value="1" step="0.5"></label>
        <label>รอนิ่งนานสุด (s)<input id="fTout" type="number" value="40" step="5"></label>
      </div>
      <div class="row" style="margin-top:10px">
        <label class="chk"><input type="checkbox" id="fSync" checked>เข้าจังหวะคาบแกว่ง (ปิดระบบจะแกว่งชัดสุด)</label>
        <label class="chk"><input type="checkbox" id="fWait">รอลูกตุ้มนิ่งก่อนออกตัว (แบบเดิม)</label>
      </div>
      <p class="hint" id="spdHint"></p>
      <div class="seglbl" style="margin-top:12px">อยากให้แกว่งก่อนออกตัว (ไม่บังคับ)</div>
      <div class="row">
        <label style="width:110px">แกว่งกี่องศา<input id="fShAmp" type="number" value="10" min="2" max="20" step="1"></label>
        <button id="btnShSwing" style="flex:1;align-self:flex-end">🌊 สั่งให้แกว่งก่อน</button>
      </div>
      <p class="hint" id="shAmpHint" style="margin-top:4px"></p>
      <div class="row" style="margin-top:8px">
        <button class="go" id="btnRun" style="flex:1">▶ เริ่มวิ่งไป-กลับ</button>
        <button id="btnBack" title="วิ่งกลับ 0 mm">↩ กลับหัวราง</button>
      </div>
      <p class="hint" id="runHint">กดเริ่มได้ทันที ไม่ต้องรอนิ่ง · ลูกตุ้มนิ่ง → รถไปหัวรางแบบไม่ให้แกว่ง แล้วออกตัวเลย · ลูกตุ้มแกว่งอยู่ (กด 🌊 หรือแกว่งด้วยมือ) → ออกตัวจากตรงนั้นทันที วิ่งไปปลายที่ไกลกว่าก่อน (กด ▶ ตอนไหนก็ได้หลังกด 🌊 รถจะออกตัวตอนมุมถึงพอดี) · วิ่งไปท้ายราง จอด แล้ววิ่งกลับ ตามจำนวนรอบ → จับเวลาจนนิ่ง · ปิดระบบ = ออกตัว/เบรกกระตุกแบบเครนทั่วไป แกว่งค้างไปตลอดทาง · เปิดระบบ = เร่ง/เบรกยาว 1 คาบแกว่งพอดี + MPU ดูดการแกว่งทิ้งระหว่างวิ่ง · รอนิ่งนานสุด นับจากจอดครั้งสุดท้าย</p>
    </section>

    <section class="card">
      <h2>แกว่งก่อน แล้วสั่งหยุด <span class="sp"></span><span class="tag">แบบคลิป AntiSway</span></h2>
      <div class="grid3">
        <label>อยากให้แกว่ง (°)<input id="fSwAmp" type="number" value="10" min="2" max="20" step="1"></label>
      </div>
      <p class="hint" id="swAmpHint" style="margin-top:4px"></p>
      <div class="row" style="margin-top:10px">
        <button id="btnSwing" style="flex:1">① 🌊 สั่งให้แกว่ง</button>
      </div>
      <div class="row">
        <button class="go" id="btnDampOn" style="flex:1">② เปิดระบบ<br><small>รถขยับดูดการแกว่ง</small></button>
        <button id="btnDampOff" style="flex:1">② ปิดระบบ<br><small>รถจอดนิ่ง ปล่อยหยุดเอง</small></button>
      </div>
      <p class="hint" id="swHint">① รถไปกลางราง แล้วเขย่าโดยดูมุมจริงจาก MPU จนถึงมุมที่ตั้ง (~3–6 วิ) จากนั้นเลี้ยงมุมไว้ให้ 20 วิ รอกด ② (แกว่งด้วยมือเองก็ได้ แต่ต้องเกิน 2× เกณฑ์นิ่ง) · ② กดตอนไหนก็ได้ เริ่มที่มุมเดิมและจังหวะเดิมทุกรอบ: ระบบจับเวลาจนแกว่ง &lt; เกณฑ์นิ่ง · ใช้มวล/เชือก/เกณฑ์นิ่ง/รอนิ่งนานสุด จากการ์ดด้านบน</p>
      <p class="hint" id="swPer" style="display:none"></p>
      <div class="row" id="usePerRow" style="display:none"><button id="btnUseL" style="flex:1">ใช้ค่านี้</button></div>
    </section>
  </div>

  <!-- ================= SUMMARY ================= -->
  <section class="card full">
    <h2>สรุปเปรียบเทียบ ปิด/เปิดระบบกันแกว่ง <span class="sp"></span><span class="tag">ค่าเฉลี่ยจากผลที่ "นิ่งแล้ว/หมดเวลา"</span></h2>
    <div class="seglbl">วิ่งไป-กลับจนสุดราง</div>
    <div class="tablewrap"><table id="tblSum"></table></div>
    <p class="hint">ออกตัวตอนลูกตุ้มนิ่ง · แกว่งตอนวิ่ง = มุมสูงสุดตั้งแต่ออกตัวเที่ยวแรกจนจอดเที่ยวสุดท้าย (รวมตอนจอดกลางทาง) · ค้างหลังจอด = มุมสูงสุดหลังจอดครั้งสุดท้าย · รอนิ่ง = นับจากจอดครั้งสุดท้ายจนแกว่ง &lt; เกณฑ์ต่อเนื่อง · เวลารวม = เวลาวิ่ง + รอนิ่ง (เวลาที่ต้องใช้จริงกว่าจะทำงานต่อได้) · "~" = ประมาณจากอัตราการลดลง (ยังไม่นิ่งตอนหมดเวลา)</p>
    <div id="sumSwungBox" style="display:none;margin-top:12px">
      <div class="seglbl">วิ่งไป-กลับ แบบออกตัวทั้งที่ลูกตุ้มแกว่งอยู่</div>
      <div class="tablewrap"><table id="tblSumSwung"></table></div>
      <p class="hint">แกว่งตอนออกตัว = แอมพลิจูดตอนรถเริ่มวิ่ง · หยุดแกว่งที่ = นับจากออกตัว จนแกว่ง &lt; เกณฑ์นิ่งแล้วไม่กลับมาเกินอีกเลย (เปิดระบบ: หยุดได้ทั้งที่รถยังวิ่ง · ปิดระบบ: แกว่งไปตลอดทาง นิ่งหลังจอดครั้งสุดท้าย) · เร็วขึ้น = หยุดแกว่งที่ ปิด ÷ เปิด</p>
    </div>
    <div id="sumDampBox" style="display:none;margin-top:12px">
      <div class="seglbl">แกว่งก่อน แล้วสั่งหยุด (รถอยู่กับที่)</div>
      <div class="tablewrap"><table id="tblSumDamp"></table></div>
      <p class="hint">มุมเริ่ม = แอมพลิจูดตอนกด ② · เวลานิ่ง = นับจากกด ② จนแกว่ง &lt; เกณฑ์ต่อเนื่อง · รถออกไปไกลสุด = รถขยับห่างจุดเดิมมากสุดตอนเปิดระบบ</p>
    </div>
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
      <div class="row" style="margin-top:8px"><button id="btnSpd" style="flex:1">⚡ หาความเร็วสูงสุดที่ไม่หลุดสเต็ป (~2–3 นาที)</button></div>
      <p class="hint" id="spdTestHint"></p>
      <div class="seglbl" style="margin-top:10px">ราง + Limit switch</div>
      <div class="grid3">
        <label>Limit switch<select id="cLim"><option value="0">ยังไม่ติด (ปิด)</option><option value="1">ติดแล้ว (เปิด)</option></select></label>
        <label>หัวราง: ขอบต่ำสุด (mm)<input id="cSmin" type="number"></label>
        <label>ท้ายราง: ขอบสูงสุด (mm)<input id="cSmax" type="number"></label>
        <label>เผื่อขอบราง 2 ฝั่ง (mm)<input id="cEmar" type="number" step="5" min="0"></label>
      </div>
      <p class="hint">หัวราง ต้องติดลบ (เช่น -5) เพราะ Back to origin จอดรถที่ 0 mm · ท้ายราง = ระยะจากจุด 0 ไปถึงจุดไกลสุดที่รถไปได้โดยไม่ชน · วิ่งไป-กลับใช้ช่วง (หัวราง + เผื่อ) ↔ (ท้ายราง − เผื่อ) เผื่อไว้ให้ตัวชดเชยขยับเลยปลายได้</p>
      <div class="seglbl" style="margin-top:10px">ไจโร + ตัวชดเชย</div>
      <div class="grid3">
        <label>แกนไจโร<select id="cAxis"><option value="3">รวม 3 แกน (แนะนำ)</option><option value="0">X อย่างเดียว</option><option value="1">Y อย่างเดียว</option><option value="2">Z อย่างเดียว</option></select></label>
        <label>กลับเครื่องหมายมุม<select id="cGinv"><option value="0">ไม่</option><option value="1">กลับ</option></select></label>
        <label>กลับทิศมอเตอร์<select id="cDinv"><option value="0">ไม่</option><option value="1">กลับ</option></select></label>
        <label>ปลายเชือก→จุด CoM (mm)<input id="cCom" type="number"></label>
        <label>ζ1 หน่วงการแกว่ง<input id="cZ1" type="number" step="0.05"></label>
        <label>ω2 คุมตำแหน่ง (rad/s)<input id="cWc" type="number" step="0.5"></label>
        <label>ζ2 หน่วงตำแหน่ง<input id="cZ2" type="number" step="0.1"></label>
      </div>
      <div class="seglbl" style="margin-top:10px">มุมแกว่งให้ตรงกับของจริง</div>
      <div class="grid3">
        <label><span id="lTs">สเกลมุม MPU (1 = เห็นครบ)</span><input id="cTs" type="number" step="0.01" min="0.2" max="2"></label>
        <label>วัด L + สเกลเองตอนสั่งแกว่ง<select id="cAuto"><option value="1">เปิด (แนะนำ)</option><option value="0">ปิด</option></select></label>
        <label>สั่งแกว่งได้มากสุด (°)<input id="cSwmax" type="number" step="1" min="5" max="80"></label>
      </div>
      <p class="hint" id="idHint"></p>
      <div class="row" style="margin-top:10px">
        <button class="pri" id="btnSaveCfg">บันทึก + ส่งให้ Board1</button>
        <button id="btnResetCfg">ค่าเริ่มต้น</button>
        <span class="tag" id="cfgState">–</span>
      </div>
      <div class="tablewrap" style="margin-top:10px"><table id="tblGain"></table></div>
      <p class="hint">Gain คำนวณอัตโนมัติด้วย pole placement จากความยาวเชือก: a = a<sub>ref</sub> + K1(x<sub>ref</sub>−x) + K2(v<sub>ref</sub>−v) + K3·(θ−θ<sub>ref</sub>) + K4·(θ̇−θ̇<sub>ref</sub>) · θ<sub>ref</sub> = มุมที่ลูกตุ้ม "ควร" แกว่งตามโปรไฟล์ (แบบจำลอง) ตอนหยุดแกว่งอยู่กับที่ θ<sub>ref</sub> = 0 · ค่าเริ่มต้น ζ1 0.5, ω2 4, ζ2 1</p>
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
const STN = ['ว่าง','กำลังขยับ','คาลิเบรต…','รอลูกตุ้มนิ่ง…','ทดลอง: วิ่ง','ทดลอง: รอนิ่ง','กำลังเบรก','กำลังกลับ HOME…','ไปหัวราง…','กำลังสั่งให้แกว่ง…','ทดสอบความเร็ว…'];
const OPT_DAMP = 4, OPT_SHUTTLE = 8, OPT_SYNC = 16, OPT_WAIT = 32, OPT_SWUNG = 64;   // RUN_OPT_* ใน protocol.h
const isDamp = r => !!(+r.o & OPT_DAMP);              // แกว่งก่อน แล้วสั่งหยุด
const isShut = r => !!(+r.o & OPT_SHUTTLE);           // วิ่งไป-กลับ (การทดลองหลัก)
const isSwung = r => !!(+r.o & OPT_SWUNG);            // วิ่งไป-กลับที่ออกตัวทั้งที่ลูกตุ้มแกว่งอยู่ (v7)
const LEG_PARKED = 128, LEG_TO_A = 64, LEG_N = 63;    // Telemetry.leg
const SWING_GO = 1.5;                                 // SH_SWING_GO_DEG ใน Board1
const SW_CENTER = 1, SW_PUMP = 2, SW_HOLD = 3;        // Telemetry.leg ตอน st 9 (SWING_STEP_* ใน protocol.h)
let swTgt = null, cvAsked = 0;                        // มุมที่สั่งแกว่งล่าสุด, เวอร์ชันค่าตั้งที่โหลดแล้ว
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
if (store.get('ver', 0) < 4){ ['fVmax', 'fAmax', 'fTout'].forEach(k => { try { localStorage.removeItem('gal_' + k); } catch(e){} }); store.set('ver', 4); }  // v6: ค่าเริ่มต้นของแบบไป-กลับ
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
// Wi-Fi สะดุด 1–2 ครั้งเป็นเรื่องปกติ → ขึ้น "ช้า" ก่อน ขึ้น "หลุด" เมื่อพลาดติดกัน ≥ 3 ครั้ง (~3 วิ)
// แท็บที่ซ่อนอยู่/จอมือถือดับ → ถามแค่ 1 ครั้ง/2 วิ (บอร์ดรับเว็บได้ทีละเครื่อง ไม่ไปแย่งเครื่องที่ใช้งานจริง)
let lastOk = 0;
async function poll(){
  for(;;){
    const t0 = performance.now();
    try {
      const j = await api(`/api/state?since=${lastIdx}&log=${lastLog}&ts=${Math.floor(Date.now()/1000)}`);
      onState(j); fails = 0; lastOk = Date.now(); setPill('#pWeb', 'ok', 'เว็บ <b>เชื่อมต่อ</b>');
    } catch(e){
      fails++;
      if (fails < 3) setPill('#pWeb', 'warn', `เว็บ <b>ช้า</b> (ลองใหม่ ${fails})`);
      else setPill('#pWeb', 'bad', `เว็บ <b>หลุด</b> ${lastOk ? Math.round((Date.now() - lastOk)/1000) + ' วิ' : ''} (ลองใหม่ ${fails})`);
    }
    const wait = document.hidden ? 2000 : fails ? Math.min(1500, 150*fails) : 150;
    await new Promise(r => setTimeout(r, Math.max(20, wait - (performance.now() - t0))));
  }
}
document.addEventListener('visibilitychange', () => { if (!document.hidden) queueDraw(); });
function setPill(sel, cls, html){ const e = $(sel); e.className = 'pill ' + (cls||''); e.innerHTML = html; }
function escH(s){ return String(s).replace(/[&<>"]/g, c => ({ '&':'&amp;', '<':'&lt;', '>':'&gt;', '"':'&quot;' })[c]); }

function onState(j){
  if (boot !== j.boot){ if (boot !== null){ live = []; toast('Board2 รีสตาร์ท'); } boot = j.boot; lastIdx = 0; lastLog = 0; }
  if (j.gap) live.push(null);
  for (const s of j.s){
    const p = { idx:s[0], t:s[1]/1000, run:s[2], rt:s[3], x:s[4], v:s[5], th:s[6], om:s[7], amp:s[8], a:s[9], st:s[10], mode:s[11], fl:s[12], leg:s[16] || 0 };
    live.push(p);
    if (p.run > 0){
      if (!curRun || curRun.id !== p.run){
        const pp = pendingParams || {};
        curRun = { id:p.run, mode:p.mode, damp:!!+pp.damp, mass:+pp.mass||0, rope:+pp.rope||0, trial:+pp.trial||0, trips:+pp.trips||0, ends:pp.ends, tgt:pp.tgt, thr:+pp.thr||1, pts:[] };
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
  setPill('#pCl', j.b2drop ? 'warn' : '', (j.net === 0 ? `เราเตอร์ ${escH(j.ssid || '')}` : `${escH(j.ssid || 'Wi-Fi')} · ${j.cl} เครื่อง`) + (j.ip ? ` · B2 ${escH(j.ip)}` : '')
    + (j.rssi2 ? ` ${j.rssi2} dBm` : '') + (j.b2drop ? ` · B2 หลุด ${j.b2drop} ครั้ง` : ''));
  $('#pCl').title = (j.net === 0 ? 'ทั้ง 2 บอร์ดต่อเราเตอร์ตัวเดียวกัน' : 'Board2 ปล่อย Wi-Fi เอง (โหมดสำรอง)') + (j.b2drop ? ` · หลุดล่าสุดเพราะรหัส ${j.b2why} (200 = สัญญาณหาย, 201 = หาเราเตอร์ไม่เจอ)` : '');

  const tm = j.tm;
  if (tm){
    const p = { th:tm[6], amp:tm[8], x:tm[4], v:tm[5], st:tm[10], fl:tm[12], i2c:tm[13], lmax:tm[14], run:tm[2], f2:tm[15] || 0, leg:tm[16] || 0 };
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
    const legN = p.leg & LEG_N, legAll = curRun && curRun.trips ? curRun.trips * 2 : 0;
    $('#tSt').textContent = !j.b1 ? 'ออฟไลน์' : (p.st === 4 && legN) ? `${p.leg & LEG_PARKED ? 'จอดปลายราง' : (p.leg & LEG_TO_A ? 'วิ่งกลับ' : 'วิ่งไป')} ${legN}${legAll ? '/' + legAll : ''}`
      : (p.st === 8 && curRun && curRun.trips) ? 'ไปจุดออกตัว…'
      : p.st === 9 ? (p.leg === SW_HOLD ? 'แกว่งถึงแล้ว รอกดเริ่ม' : p.leg === SW_PUMP ? `เขย่า ${fmt(p.amp,0)}${swTgt ? '/' + swTgt : ''}°` : 'ไปกลางราง…') : p.st === 10 ? `ลอง ${p.leg * 10} rpm` : (STN[p.st] || p.st);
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
    // ระหว่างสั่งแกว่ง (9) กดได้หมด: ▶/② = เริ่มทันทีที่มุมถึง, 🌊 = เปลี่ยนมุมเป้า
    const lock = (busy && p.st !== 9) || !j.b1;
    ['#btnSwing', '#btnShSwing', '#btnDampOn', '#btnDampOff', '#btnRun'].forEach(s => $(s).disabled = lock);
    $('#btnSpd').disabled = busy || !j.b1 || !lim;
    renderSpdTest(j.spd);
    $('#btnRun').textContent = p.st !== 9 ? '▶ เริ่มวิ่งไป-กลับ' : p.leg === SW_HOLD ? `▶ ออกตัวเลย (แกว่งอยู่ ${fmt(p.amp,0)}°)` : '▶ ออกตัวทันทีที่มุมถึง';
    if (lastState !== null && lastState >= 3 && lastState <= 5 && p.st < 3) { /* run finished */ }
    lastState = p.st;
    $('#runInfo').textContent = curRun ? `รอบ #${curRun.id} · ${runKind(curRun)} · ${curRun.pts.length} จุด` : '';
  }
  measurePeriod();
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
  if (j.cv && cfg && +cfg.cv !== j.cv && cvAsked !== j.cv){ cvAsked = j.cv; loadCfg(); }   // บอร์ดวัดค่าใหม่/เครื่องอื่นแก้ค่าตั้ง → โหลดมาโชว์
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
  for (const vl of (o.vlines || [])){ if (vl.x < x0 || vl.x > x1) continue; g.strokeStyle = vl.c; g.setLineDash([4,4]); g.beginPath(); g.moveTo(X(vl.x), T); g.lineTo(X(vl.x), T + ph); g.stroke(); g.setLineDash([]); g.fillStyle = vl.c; const rt = X(vl.x) > L + pw * 0.8; g.textAlign = rt ? 'right' : 'left'; g.textBaseline = 'top'; g.fillText(vl.t || '', X(vl.x) + (rt ? -4 : 4), T + 2); }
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
    const prof = curRun.damp ? null : P.find(p => p.st === 5);    // หยุดแกว่งอยู่กับที่: ไม่มีช่วงวิ่ง
    // วิ่งไป-กลับ: เส้นประจางตรงที่รถออกตัวแต่ละเที่ยว
    const legs = []; for (let i = 1; i < P.length; i++) if (P[i].leg && (P[i].leg & 127) !== (P[i-1].leg & 127)) legs.push({ x:P[i].rt, c:css('--grid'), t:'' });
    chart($('#cvTh'), { x0:0, x1:tEnd, y0:-m, y1:m, xu:'s', bands:[{ lo:-curRun.thr, hi:curRun.thr, c:thrCol }],
      vlines: legs.concat(prof ? [{ x:prof.rt, c:css('--mute'), t:curRun.trips ? 'จอดสุดท้าย' : 'ถึงเป้า' }] : []),
      series:[ { pts:P.map(p => [p.rt, p.amp]), c:css('--acc2'), w:1.4, dash:[5,3] }, { pts:P.map(p => [p.rt, p.th]), c:css('--acc') } ] });
    const tg = curRun.ends ? curRun.ends : isFinite(curRun.tgt) ? [curRun.tgt] : [];
    let [a, b] = range(P, 'x', 20); for (const v of tg){ a = Math.min(a, v - 5); b = Math.max(b, v + 5); }
    chart($('#cvX'), { x0:0, x1:tEnd, y0:a, y1:b, xu:'s', series:tg.map(v => ({ pts:[[0, v], [tEnd, v]], c:css('--mute'), w:1, dash:[4,4] })).concat([{ pts:P.map(p => [p.rt, p.x]), c:css('--ok') }]) });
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
function totalTxt(r){ return r.tt >= 0 ? (r.set === 2 ? '~' : '') + fmt(r.tt, 1) : '–'; }
// ชื่อชนิดการทดลอง (ใช้ได้ทั้งผลจากบอร์ด r และรอบในกราฟ R)
function runKind(r){
  const md = r.mode ? 'เปิดระบบ' : 'ปิดระบบ';
  if (r.damp || (r.o !== undefined && isDamp(r))) return 'หยุดแกว่ง · ' + md;
  const n = r.trips !== undefined ? r.trips : r.n;
  const sw = (r.o !== undefined && isSwung(r)) || r.swung ? ' · เริ่มแกว่ง' : '';
  return n ? `ไป-กลับ ×${n} · ${md}${sw}` : `ทางเดียว (แบบเก่า) · ${md}`;
}
// ผลจาก v7 ขึ้นไปมี a0 (แกว่งตอนออกตัว) / sa (หยุดแกว่งที่วินาทีเท่าไร) · ผลเก่า sa = -1
const hasV7 = r => r.sa !== undefined && !(r.sa < 0 && !r.a0);
function stillTxt(r){ return r.sa >= 0 ? (r.set === 2 ? '~' : '') + fmt(r.sa, r.sa < 10 ? 2 : 1) : '–'; }
function renderResults(){
  $('#nRes').textContent = results.length;
  const head = `<tr><th class="l">#</th><th class="l">เวลา</th><th class="l">กรณี</th><th>มวล g</th><th>เชือก cm</th><th>ครั้ง</th><th>ระยะ mm</th><th>v mm/s</th><th>แกว่งตอนออกตัว °</th><th>แกว่งตอนวิ่ง °</th><th>ค้างหลังจอด °</th><th>หยุดแกว่งที่ s</th><th>รอนิ่ง s</th><th>เวลารวม s</th><th>รถเลยปลาย mm</th><th class="l">จบเพราะ</th><th>เทียบ</th><th></th></tr>`;
  const rows = results.slice().reverse().map(r => {
    const t = r.ep ? new Date(r.ep * 1000).toLocaleString('th-TH', { hour12:false, day:'2-digit', month:'short', hour:'2-digit', minute:'2-digit' }) : '–';
    const has = runs.has(r.run) && runs.get(r.run).pts.length;
    const dist = isDamp(r) ? 'อยู่กับที่' : isShut(r) ? `↔${fmt(r.d,0)}` : fmt(r.d,0);
    const a0 = isDamp(r) ? r.mm : hasV7(r) ? r.a0 : NaN;
    return `<tr class="${r.mode ? 'closed' : 'open'}"><td>${r.i + 1}</td><td class="l">${t}</td><td class="l md">${runKind(r)}</td><td>${r.m}</td><td>${r.r/10}</td><td>${r.tr}</td><td>${dist}</td><td>${isDamp(r) ? '–' : fmt(r.v,1)}</td><td>${fmt(a0,1)}</td><td>${isDamp(r) ? '–' : fmt(r.mm,2)}</td><td>${fmt(r.ma,2)}</td><td>${hasV7(r) ? stillTxt(r) : '–'}</td><td>${settleTxt(r)}</td><td>${totalTxt(r)}</td><td>${fmt(r.ov,1)}</td><td class="l">${ENDN[r.end] || r.end}${r.sl ? ' <span class="tag">แตะขอบ</span>' : ''}</td><td>${has ? `<input type="checkbox" data-cmp="${r.run}" ${cmpSel.has(r.run) ? 'checked' : ''} style="width:auto">` : ''}</td><td><button class="danger" data-del="${r.i}" style="padding:2px 8px">ลบ</button></td></tr>`;
  }).join('');
  $('#tblRes').innerHTML = head + (rows || `<tr><td colspan="18" class="l" style="color:var(--mute)">ยังไม่มีผล — ลองกด "เริ่มวิ่งไป-กลับ" ดูเลย</td></tr>`);
}
function avg(a){ return a.length ? a.reduce((s, v) => s + v, 0) / a.length : NaN; }
const byKey = (a, b) => { const x = a.split('|').map(Number), y = b.split('|').map(Number); for (let i = 0; i < x.length; i++) if (x[i] !== y[i]) return x[i] - y[i]; return 0; };
// ตารางสรุปหลัก: วิ่งไป-กลับ ปิด vs เปิดระบบ (แยกตาม มวล · เชือก · จำนวนรอบ)
function renderSummary(){
  renderSummaryDamp(); renderSummarySwung();
  const ok = results.filter(r => (r.end === 0 || r.end === 1) && isShut(r) && !isSwung(r));
  const keys = [...new Set(ok.map(r => r.m + '|' + r.r + '|' + r.n))].sort(byKey);
  const head = `<tr><th class="l">มวล</th><th class="l">เชือก</th><th>รอบ</th><th>n ปิด/เปิด</th><th>แกว่งตอนวิ่ง ปิด</th><th>เปิด</th><th>ลดลง</th><th>ค้างหลังจอด ปิด</th><th>เปิด</th><th>รอนิ่ง ปิด s</th><th>เปิด s</th><th>เวลารวม ปิด s</th><th>เปิด s</th><th>เร็วขึ้น</th></tr>`;
  const rows = keys.map(k => {
    const [m, r, n] = k.split('|').map(Number);
    const o = ok.filter(x => x.m === m && x.r === r && x.n === n && x.mode === 0), c = ok.filter(x => x.m === m && x.r === r && x.n === n && x.mode === 1);
    const om = avg(o.map(x => x.mm)), cm = avg(c.map(x => x.mm)), oa = avg(o.map(x => x.ma)), ca = avg(c.map(x => x.ma));
    const os = avg(o.filter(x => x.set).map(x => x.st)), cs = avg(c.filter(x => x.set).map(x => x.st));
    const ot = avg(o.filter(x => x.set).map(x => x.tt)), ct = avg(c.filter(x => x.set).map(x => x.tt));
    const oEst = o.some(x => x.set === 2 || !x.set), cEst = c.some(x => x.set === 2 || !x.set), est = oEst || cEst ? '~' : '';
    const dPct = (om - cm) / om * 100, ratio = ot / ct;
    return `<tr><td class="l">${m} g</td><td class="l">${r/10} cm</td><td>×${n}</td><td>${o.length}/${c.length}</td><td>${fmt(om,2)}°</td><td>${fmt(cm,2)}°</td><td class="${dPct > 0 ? 'good' : ''}">${isFinite(dPct) ? fmt(dPct,0) + '%' : '–'}</td><td>${fmt(oa,2)}°</td><td>${fmt(ca,2)}°</td><td>${oEst && isFinite(os) ? '~' : ''}${fmt(os,1)}</td><td>${cEst && isFinite(cs) ? '~' : ''}${fmt(cs,2)}</td><td>${oEst && isFinite(ot) ? '~' : ''}${fmt(ot,1)}</td><td>${cEst && isFinite(ct) ? '~' : ''}${fmt(ct,1)}</td><td class="${ratio > 1 ? 'good' : ''}">${isFinite(ratio) ? est + fmt(ratio, 1) + ' เท่า' : '–'}</td></tr>`;
  }).join('');
  $('#tblSum').innerHTML = head + (rows || `<tr><td colspan="14" class="l" style="color:var(--mute)">วิ่งไป-กลับทั้ง ปิด และ เปิดระบบ ด้วยมวล+เชือก+จำนวนรอบเดียวกัน แล้วตารางนี้จะคำนวณให้เอง</td></tr>`);
}
// ตารางสรุปวิ่งไป-กลับที่ "ออกตัวทั้งที่แกว่งอยู่" (v7): เทียบว่าหยุดแกว่งได้ที่วินาทีเท่าไรนับจากออกตัว
function renderSummarySwung(){
  const ok = results.filter(r => (r.end === 0 || r.end === 1) && isShut(r) && isSwung(r));
  $('#sumSwungBox').style.display = ok.length ? 'block' : 'none';
  if (!ok.length) return;
  const keys = [...new Set(ok.map(r => r.m + '|' + r.r + '|' + r.n))].sort(byKey);
  const head = `<tr><th class="l">มวล</th><th class="l">เชือก</th><th>รอบ</th><th>n ปิด/เปิด</th><th>แกว่งตอนออกตัว ปิด</th><th>เปิด</th><th>หยุดแกว่งที่ ปิด s</th><th>เปิด s</th><th>เร็วขึ้น</th><th>ค้างหลังจอด ปิด</th><th>เปิด</th><th>เวลารวม ปิด s</th><th>เปิด s</th></tr>`;
  $('#tblSumSwung').innerHTML = head + keys.map(k => {
    const [m, r, n] = k.split('|').map(Number);
    const o = ok.filter(x => x.m === m && x.r === r && x.n === n && x.mode === 0), c = ok.filter(x => x.m === m && x.r === r && x.n === n && x.mode === 1);
    const o0 = avg(o.map(x => x.a0)), c0 = avg(c.map(x => x.a0));
    const os = avg(o.filter(x => x.sa >= 0).map(x => x.sa)), cs = avg(c.filter(x => x.sa >= 0).map(x => x.sa));
    const oa = avg(o.map(x => x.ma)), ca = avg(c.map(x => x.ma));
    const ot = avg(o.filter(x => x.set).map(x => x.tt)), ct = avg(c.filter(x => x.set).map(x => x.tt));
    const oEst = o.some(x => x.set === 2 || !x.set), cEst = c.some(x => x.set === 2 || !x.set);
    const ratio = os / Math.max(cs, 0.1);
    return `<tr><td class="l">${m} g</td><td class="l">${r/10} cm</td><td>×${n}</td><td>${o.length}/${c.length}</td><td>${fmt(o0,1)}°</td><td>${fmt(c0,1)}°</td><td>${oEst && isFinite(os) ? '~' : ''}${fmt(os,1)}</td><td>${cEst && isFinite(cs) ? '~' : ''}${fmt(cs,2)}</td><td class="${ratio > 1 ? 'good' : ''}">${isFinite(ratio) ? (oEst || cEst ? '~' : '') + fmt(ratio, ratio < 10 ? 1 : 0) + ' เท่า' : '–'}</td><td>${fmt(oa,2)}°</td><td>${fmt(ca,2)}°</td><td>${oEst && isFinite(ot) ? '~' : ''}${fmt(ot,1)}</td><td>${cEst && isFinite(ct) ? '~' : ''}${fmt(ct,1)}</td></tr>`;
  }).join('');
}
// ตารางสรุปแบบ "แกว่งก่อน แล้วสั่งหยุด": เทียบเวลาหยุดแกว่ง ปิดระบบ (ปล่อยเอง) vs เปิดระบบ
function renderSummaryDamp(){
  const ok = results.filter(r => (r.end === 0 || r.end === 1) && isDamp(r));
  $('#sumDampBox').style.display = ok.length ? 'block' : 'none';
  if (!ok.length) return;
  const keys = [...new Set(ok.map(r => r.m + '|' + r.r))].sort((a, b) => { const [m1, r1] = a.split('|').map(Number), [m2, r2] = b.split('|').map(Number); return m1 - m2 || r1 - r2; });
  const head = `<tr><th class="l">มวล</th><th class="l">เชือก</th><th>n ปิด/เปิด</th><th>มุมเริ่ม ปิด</th><th>มุมเริ่ม เปิด</th><th>เวลานิ่ง ปิด s</th><th>เวลานิ่ง เปิด s</th><th>เร็วขึ้น</th><th>รถออกไปไกลสุด (เปิด) mm</th></tr>`;
  $('#tblSumDamp').innerHTML = head + keys.map(k => {
    const [m, r] = k.split('|').map(Number);
    const o = ok.filter(x => x.m === m && x.r === r && x.mode === 0), c = ok.filter(x => x.m === m && x.r === r && x.mode === 1);
    const oa = avg(o.map(x => x.mm)), ca = avg(c.map(x => x.mm));
    const os = avg(o.filter(x => x.set).map(x => x.st)), cs = avg(c.filter(x => x.set).map(x => x.st));
    const oEst = o.some(x => x.set === 2 || !x.set), cEst = c.some(x => x.set === 2 || !x.set);
    const ratio = os / cs, cov = avg(c.map(x => x.ov));
    return `<tr><td class="l">${m} g</td><td class="l">${r/10} cm</td><td>${o.length}/${c.length}</td><td>${fmt(oa,1)}°</td><td>${fmt(ca,1)}°</td><td>${oEst && isFinite(os) ? '~' : ''}${fmt(os,1)}</td><td>${cEst && isFinite(cs) ? '~' : ''}${fmt(cs,2)}</td><td class="${ratio > 1 ? 'good' : ''}">${isFinite(ratio) ? (oEst || cEst ? '~' : '') + fmt(ratio, ratio < 10 ? 1 : 0) + ' เท่า' : '–'}</td><td>${fmt(cov,1)}</td></tr>`;
  }).join('');
}
function suggestTrial(){
  const m = +$('#fMass').value, r = +$('#fRope').value, n = +$('#fTrips').value;
  const k = results.filter(x => x.m === m && x.r === r && x.n === n && x.mode === mode && (x.end === 0 || x.end === 1) && isShut(x)).length;
  $('#fTrial').value = k + 1;
}
// ครั้งที่ของการทดลองหยุดแกว่ง (นับแยกจากการวิ่งไปท้ายราง)
function dampTrial(md){
  const m = +$('#fMass').value, r = +$('#fRope').value;
  return results.filter(x => x.m === m && x.r === r && x.mode === md && (x.end === 0 || x.end === 1) && isDamp(x)).length + 1;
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
  $('#cmpLegend').innerHTML = sel.map((id, i) => { const R = runs.get(id); return `<span><i style="background:${sty[i].c}${sty[i].dash.length ? ';opacity:.6' : ''}"></i>#${id} ${runKind(R)} ${R.mass}g ${R.rope/10}cm</span>`; }).join('');
  chart($('#cvCmp'), { x0:0, x1:Math.min(tEnd, 60), y0:-m*1.1, y1:m*1.1, xu:'s', series });
}

// ------------------------------------------------------------ CSV (กราฟรอบล่าสุด)
function download(name, text){
  const a = document.createElement('a'); a.href = URL.createObjectURL(new Blob(['﻿' + text], { type:'text/csv' })); a.download = name;
  document.body.appendChild(a); a.click(); setTimeout(() => { URL.revokeObjectURL(a.href); a.remove(); }, 500);
}
$('#btnRunCsv').onclick = () => {
  if (!curRun || !curRun.pts.length) return toast('ยังไม่มีข้อมูลรอบล่าสุด');
  const R = curRun;
  // leg = เที่ยวที่ (1..) · parked = 1 ตอนจอดที่ปลายราง · to_a = 1 เที่ยวที่วิ่งไปหัวราง
  const rows = ['t_s,x_mm,v_mms,theta_deg,omega_dps,amp_deg,a_mms2,state,leg,parked,to_a'].concat(R.pts.map(p => [p.rt.toFixed(3), p.x.toFixed(2), p.v.toFixed(1), p.th.toFixed(3), p.om.toFixed(2), p.amp.toFixed(3), p.a.toFixed(0), p.st, p.leg & LEG_N, p.leg & LEG_PARKED ? 1 : 0, p.leg & LEG_TO_A ? 1 : 0].join(',')));
  download(`run${R.id}_${R.damp ? 'damp_' : R.trips ? 'shuttle' + R.trips + '_' : ''}${R.mode ? 'closed' : 'open'}_${R.mass}g_${R.rope/10}cm_t${R.trial}.csv`, rows.join('\r\n'));
};

// ------------------------------------------------------------ config
const CF = { spm:'#cSpm', smin:'#cSmin', smax:'#cSmax', axis:'#cAxis', ginv:'#cGinv', dinv:'#cDinv', com:'#cCom', z1:'#cZ1', wc:'#cWc', z2:'#cZ2', alim:'#cAlim', vlim:'#cVlim',
             ppr:'#cPpr', rpm:'#cRpm', emar:'#cEmar', lim:'#cLim', ts:'#cTs', swmax:'#cSwmax', auto:'#cAuto' };
function fillCfg(c){
  cfg = c; for (const k in CF) if (c[k] !== undefined) $(CF[k]).value = c[k];
  $('#cLead').value = +(c.ppr / c.spm).toFixed(3);
  renderGains(); renderMotor(); applyLimUi(); updateRunHints(); renderPeriod(); clampAmp('#fShAmp'); clampAmp('#fSwAmp'); renderAmpHints();
}
// ---- มุมที่สั่งแกว่ง: ช่องโชว์เท่าไร บอร์ดใช้เท่านั้น (เกินเพดาน → แก้ในช่องให้เห็น ไม่ตัดเงียบ ๆ)
const swMax = () => (cfg && +cfg.swmax) || 20;
function clampAmp(sel){
  const e = $(sel), v = +e.value || 10, c = Math.max(2, Math.min(swMax(), v));
  e.max = swMax(); if (String(c) !== e.value){ e.value = c; store.set(sel.slice(1), String(c)); }
  return { v:c, cut:v > c + 1e-6 };
}
function renderAmpHints(){
  if (!cfg) return;
  const L = +$('#fRope').value + +cfg.com;
  [['#fShAmp', '#shAmpHint'], ['#fSwAmp', '#swAmpHint']].forEach(([f, h]) => {
    const a = +$(f).value || 0, over = a > swMax();
    $(h).innerHTML = over ? `<b class="bad">ตั้งได้ไม่เกิน ${fmt(swMax(),0)}°</b> (กันลูกตุ้มชนเสา · แก้เพดานได้ที่ ตั้งค่าระบบ → สั่งแกว่งได้มากสุด ถึง 80°)`
      : `มุมจริง ${fmt(a,0)}° = ก้อนน้ำหนักเบนออกจากแนวดิ่งข้างละ ~<b>${fmt(L * Math.sin(a * Math.PI / 180) / 10,1)} cm</b> (เอาไม้บรรทัดเทียบได้) · ตั้งได้ 2–${fmt(swMax(),0)}°`
        + (a > 40 ? ` · <b class="bad">มุมใหญ่: ยกก้อนน้ำหนักด้วยมือถึง ${fmt(a,0)}° ทั้ง 2 ฝั่งก่อน ดูว่าไม่ชนเสา/สายไฟ</b> (ใช้เวลาเขย่า ~${a > 70 ? 25 : a > 50 ? 15 : 10} วิ)` : '');
  });
  const auto = +$('#cAuto').value === 1;
  $('#cTs').disabled = auto;                            // เปิดวัดเอง = บอร์ดเป็นคนเขียนช่องนี้ (กรอกเองก็โดนทับ) → ล็อกไว้ให้เห็นชัด
  $('#lTs').textContent = auto ? 'สเกลมุม MPU (บอร์ดวัดให้)' : 'สเกลมุม MPU (1 = เห็นครบ)';
  const av = cfg.av || [1, 0, 0], one = Math.max(...av.map(Math.abs)) * +cfg.ts * 100;
  $('#idHint').innerHTML = `ตอนนี้ใช้: L จริง <b>${fmt(L,0)} mm</b> (เชือก ${$('#fRope').value/10} cm + CoM ${fmt(+cfg.com,0)}) · MPU เห็น <b>${fmt(+cfg.ts * 100,0)}%</b> ของมุมจริง (บอร์ดขยายกลับให้แล้ว มุมทุกที่บนเว็บ = มุมจริง)`
    + (+cfg.axis === 3 ? ` · แกนแกว่งใน MPU: X ${fmt(av[0],2)} Y ${fmt(av[1],2)} Z ${fmt(av[2],2)}` + (one < 97 ? ` (ติดเอียง แกนเดียวเห็นแค่ ${fmt(one,0)}% เลยเอา 3 แกนมารวมกัน)` : '') : ' · ใช้ไจโรแกนเดียว ถ้า MPU ติดเอียงจะเห็นไม่ครบ → เลือก "รวม 3 แกน"')
    + (+cfg.auto ? ' · กดสั่งแกว่งตอนลูกตุ้มนิ่ง บอร์ดจะวัดค่าพวกนี้ใหม่เอง ถ้าต่างเกิน 3% จะแก้ให้ (อยากกรอกสเกลเอง → ตั้ง "วัด L + สเกลเอง" เป็น ปิด) · เปลี่ยนเชือก/ก้อนน้ำหนัก/ขยับ MPU แล้วแค่สั่งแกว่งใหม่ 1 ครั้ง' : ' · ปิดวัดเองไว้ ถ้าเปลี่ยนเชือก/น้ำหนักต้องแก้เอง');
}
// ความเร็วรถสูงสุดที่ใช้ได้ = min(v สูงสุดรวม, รอบสูงสุด, พัลส์สูงสุด 20 kHz) — สูตรเดียวกับ Board1
function vCapOf(c){ const spm = +c.spm || 1; return Math.min(+c.vlim, (+c.rpm)/60*(+c.ppr)/spm, 19999/spm); }
const rpmOf = (v, c) => v * (+c.spm) / (+c.ppr) * 60;
function formCfg(){ const o = {}; for (const k in CF) o[k] = $(CF[k]).value; return o; }
function renderMotor(){
  const c = formCfg(), vc = vCapOf(c), lead = +c.ppr / +c.spm;
  $('#motHint').innerHTML = `${fmt(+c.spm,2)} steps/mm · บอลสกรูหมุน 1 รอบ = ${fmt(lead,2)} mm · รถวิ่งได้เร็วสุด <b>${fmt(vc,0)} mm/s</b> (มอเตอร์ ${fmt(rpmOf(vc, c),0)} rpm, พัลส์ ${fmt(vc * c.spm / 1000,1)} kHz)`;
}
// ---- ทดสอบความเร็ว: หา rpm ที่มอเตอร์เริ่มหลุดสเต็ป (Board1 ทำเองทั้งหมด เว็บแค่สั่ง + โชว์ผล)
let spdSeen = null;
function renderSpdTest(s){
  if (!cfg) return;
  const k = JSON.stringify([s, cfg.rpm, cfg.lim]); if (k === spdSeen) return; spdSeen = k;
  $('#spdTestHint').innerHTML = (!limOn() ? '<b class="bad">ต้องเปิดใช้ Limit switch ก่อน</b> · ' : '')
    + (s && s[0] ? (s[1] ? `ผลล่าสุด: ไหวสุด <b class="ok">${s[1]} rpm</b> → ตั้งเพดานให้ ${s[2]} rpm (เผื่อ 5%) · ` : '<b class="bad">ผลล่าสุด: หลุดตั้งแต่ 600 rpm เช็กไฟเลี้ยงไดรเวอร์</b> · ') : '')
    + 'รถวิ่งไล่ 600, 700, 800… rpm แล้วกลับมาแตะสวิตช์ HOME เช็กว่าตำแหน่งเพี้ยนไหม เจอจุดที่หลุดแล้วตั้ง "รอบมอเตอร์สูงสุด" ให้เอง · ใส่น้ำหนักที่จะใช้จริงไว้ และเฝ้ารางจนเสร็จ · อยากได้เร็วกว่านั้นต้องเพิ่มโวลต์ไฟเลี้ยงไดรเวอร์ แล้วทดสอบใหม่';
}
$('#btnSpd').onclick = async () => {
  if (!confirm('เริ่มทดสอบความเร็ว?\n\nรถจะวิ่งเต็มราง ไล่ความเร็วขึ้นจนมอเตอร์หลุดสเต็ป (มีเสียงครืด/สั่นตอนหลุด ไม่เป็นไร) ใช้เวลา ~2–3 นาที\nเฝ้ารางไว้ กด STOP ได้ตลอด')) return;
  if (await cmd('spdtest')) toast('⚡ เริ่มทดสอบความเร็ว ดูผลในกล่องข้อความจากระบบ', 4000);
};
function applyLimUi(){
  const lim = limOn();
  $('#limOff').style.display = lim ? 'none' : 'inline-block';
  $('#swHome').style.display = $('#swEnd').style.display = lim ? '' : 'none';
  $('#btnHomeMain').textContent = lim ? '🏠 Back to origin (วิ่งหาสวิตช์ HOME + ตั้งศูนย์)' : '🏠 Back to origin (กลับ 0 mm)';
  $('#ctlHint').textContent = lim ? 'เปิดเครื่องทุกครั้ง → กด Back to origin ก่อน · ชน HOME/END ระหว่างวิ่ง รถจะหยุดทันที แล้วกด Back to origin เพื่อกลับมาเริ่มใหม่'
    : 'ยังไม่ใช้ Limit switch: เปิดเครื่องแล้ว jog รถไปหัวราง → กด 📍 Set Zero เอง 1 ครั้ง · จากนั้น Back to origin = วิ่งกลับ 0 mm (ติดสวิตช์แล้วไปเปิดที่ ตั้งค่าระบบ → Limit switch)';
}
// แผนวิ่งไป-กลับ — สูตรเดียวกับ startRun() ใน Board1 (ต้องแก้คู่กัน)
//  ช่วงวิ่ง A = หัวราง + เผื่อ ↔ B = ท้ายราง − เผื่อ · v ≤ 97% เพดาน (SHUTTLE_V_HEADROOM)
//  เข้าจังหวะ: ระยะ/v = (k+½)·คาบ  (แรงกระตุกตอนออกตัวกับตอนเบรกเสริมกัน) · เวลาจอด = j·คาบ − v/a
const V_HEAD = 0.97;
function shuttlePlan(c, rope, vUser, aUser, dwellUser, trips, sync){
  const A = +c.smin + +c.emar, B = +c.smax - +c.emar, d = B - A;
  const L = Math.max(0.03, (+rope + +c.com) / 1000), Tp = 2 * Math.PI * Math.sqrt(L / 9.81);
  const vc = vCapOf(c) * V_HEAD, a = Math.min(Math.max(10, +aUser || 800), +c.alim);
  let v = Math.min(Math.max(5, +vUser || 70), vc), dwell = Math.max(0.3, Math.min(10, +dwellUser || 1));
  trips = Math.max(1, Math.min(4, Math.round(+trips || 2)));
  let vNext = 0;                                         // เข้าจังหวะ: ความเร็วขั้นถัดไปที่ยังลงจังหวะ
  if (sync){
    const k = Math.max(0, Math.ceil(d / (v * Tp) - 0.5 - 1e-4));
    v = d / ((k + 0.5) * Tp); vNext = k > 0 ? d / ((k - 0.5) * Tp) : 0;
    const ta = v / a, j = Math.max(1, Math.round((dwell + ta) / Tp));
    dwell = j * Tp - ta;
  }
  const legOff = d / v + v / a, legOn = d / v + Tp;      // เวลา 1 เที่ยว: ปิดระบบ (trapezoid) / เปิดระบบ (เร่ง-เบรกยาว 1 คาบ)
  const tOff = 2 * trips * legOff + (2 * trips - 1) * dwell, tOn = 2 * trips * legOn + (2 * trips - 1) * dwell;
  return { A, B, d, L, Tp, v, a, dwell, trips, sync, vc, vNext, tOff, tOn, ok:d >= 50 };
}
function formPlan(){ return cfg ? shuttlePlan(cfg, $('#fRope').value, $('#fVmax').value, $('#fAmax').value, $('#fDwell').value, $('#fTrips').value, $('#fSync').checked) : null; }
function updateRunHints(){
  if (!cfg) return;
  const P = formPlan(), vIn = +$('#fVmax').value;
  if (!P.ok){ $('#spdHint').innerHTML = `<b class="bad">รางสั้นไป: ${fmt(P.A,0)}..${fmt(P.B,0)} mm เช็กขอบราง/ระยะเผื่อในตั้งค่าระบบ</b>`; return; }
  $('#spdHint').innerHTML = `วิ่ง ${fmt(P.A,0)} ↔ ${fmt(P.B,0)} mm (${fmt(P.d,0)} mm) × ${P.trips} รอบ · v จริง <b>${fmt(P.v,1)} mm/s</b> (${fmt(rpmOf(P.v, cfg),0)} rpm) · จอด ${fmt(P.dwell,2)} s · คาบแกว่ง ${fmt(P.Tp,3)} s`
    + ` · ใช้เวลาวิ่ง ~${fmt(P.tOff,0)} s (ปิด) / ~${fmt(P.tOn,0)} s (เปิด)`
    + (!P.sync && vIn > P.vc + 0.5 ? ` · <b class="bad">v เกิน 97% ของที่มอเตอร์ไหว จะถูกจำกัดที่ ${fmt(P.vc,1)} mm/s</b> (อยากเร็วกว่านี้ → ตั้งค่าระบบ → ⚡ หาความเร็วสูงสุด)` : '')
    + (P.sync ? ' · <b class="ok">เข้าจังหวะ ✓</b>' + (P.vNext ? ` (ขั้นถัดไปที่ลงจังหวะ: ${fmt(P.vNext,1)} mm/s ต้องมีเพดาน ≥ ${fmt(Math.ceil(rpmOf(P.vNext, cfg) / V_HEAD / 10) * 10,0)} rpm)` : '') : '');
}
['#fVmax', '#fAmax', '#fDwell', '#fTrips', '#fSync', '#fRope'].forEach(s => $(s).addEventListener('input', updateRunHints));
['#cPpr', '#cLead'].forEach(s => $(s).addEventListener('input', () => { const ld = +$('#cLead').value; if (ld > 0) $('#cSpm').value = +($('#cPpr').value / ld).toFixed(3); renderMotor(); }));
$('#cSpm').addEventListener('input', () => { const s = +$('#cSpm').value; if (s > 0) $('#cLead').value = +($('#cPpr').value / s).toFixed(3); renderMotor(); });
['#cRpm', '#cVlim'].forEach(s => $(s).addEventListener('input', renderMotor));
$('#cAuto').addEventListener('change', renderAmpHints);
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
const FORM = ['fMass', 'fRope', 'fTrips', 'fVmax', 'fAmax', 'fDwell', 'fThr', 'fHold', 'fTout', 'fSwAmp', 'fShAmp'];
FORM.forEach(id => { const v = store.get(id, null); if (v !== null) $('#' + id).value = v; $('#' + id).addEventListener('change', () => { store.set(id, $('#' + id).value); if (id === 'fMass' || id === 'fRope' || id === 'fTrips') suggestTrial(); if (id === 'fRope'){ renderPeriod(); renderAmpHints(); } }); });
['#fShAmp', '#fSwAmp'].forEach(s => $(s).addEventListener('input', renderAmpHints));
['fSync', 'fWait'].forEach(id => { const v = store.get(id, null); if (v !== null) $('#' + id).checked = !!v; $('#' + id).addEventListener('change', () => store.set(id, $('#' + id).checked)); });
$('#btnRun').onclick = async () => {
  const P = formPlan(), during = lastState === 9;
  const p = { mode, mass:$('#fMass').value, rope:$('#fRope').value, trial:$('#fTrial').value, trips:$('#fTrips').value, vmax:$('#fVmax').value, amax:$('#fAmax').value,
              dwell:$('#fDwell').value, sync:$('#fSync').checked ? 1 : 0, wait:$('#fWait').checked ? 1 : 0, thr:$('#fThr').value, hold:$('#fHold').value, tout:$('#fTout').value };
  pendingParams = { ...p, ends:P ? [P.A, P.B] : undefined };
  if (await cmd('run', p)) toast((during ? 'มุมถึงแล้วออกตัวทันที · ' : '') + `วิ่งไป-กลับ ×${p.trips}: ${mode ? 'เปิดระบบกันแกว่ง' : 'ปิดระบบ (วิ่งธรรมดา)'} · ${p.mass} g · ${p.rope/10} cm` + (P ? ` · v ${fmt(P.v,1)} mm/s` : ''));
};
$('#btnBack').onclick = () => cmd('goto', { p:0, sp:$('#jogSp').value });
// ---- สั่งให้แกว่ง (ใช้ได้ทั้ง 2 การ์ด: แกว่งแล้ววิ่งไป-กลับ / แกว่งแล้วหยุดอยู่กับที่) ----
async function swingCmd(sel){
  const { v:amp, cut } = clampAmp(sel); renderAmpHints();
  if (cut) toast(`⚠ ตั้งได้ไม่เกิน ${amp}° → ใช้ ${amp}° แทน`, 4000);
  swTgt = amp;
  if (await cmd('swing', { amp, rope:$('#fRope').value })) toast(`🌊 สั่งให้แกว่ง ${amp}° · เชือก ${$('#fRope').value/10} cm`);
}
$('#btnSwing').onclick = () => swingCmd('#fSwAmp');
$('#btnShSwing').onclick = () => swingCmd('#fShAmp');
async function runDamp(md){
  const p = { mode:md, damp:1, mass:$('#fMass').value, rope:$('#fRope').value, trial:dampTrial(md), vmax:$('#fVmax').value, amax:$('#fAmax').value,
              thr:$('#fThr').value, hold:$('#fHold').value, tout:$('#fTout').value };
  pendingParams = { ...p, tgt:lastState === 9 && cfg ? (+cfg.smin + +cfg.smax)/2 : curX };
  if (await cmd('run', p)) toast(`② ${md ? 'เปิดระบบ: รถขยับหยุดแกว่ง' : 'ปิดระบบ: ปล่อยหยุดเอง'} · ${p.mass} g · ${p.rope/10} cm`);
}
$('#btnDampOn').onclick = () => runDamp(1);
$('#btnDampOff').onclick = () => runDamp(0);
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
  const rows = ['no,mode,mass_g,rope_mm,trial,dist_mm,vmax_mms,profile_s,max_swing_moving_deg,max_swing_after_deg,settle_s,settle_type,total_s,end_reason,test,trips,swung,start_amp_deg,still_at_s'].concat(results.map(r => [r.i + 1, r.mode ? 'closed' : 'open', r.m, r.r, r.tr, r.d, r.v.toFixed(1), r.T.toFixed(2), r.mm.toFixed(3), r.ma.toFixed(3), r.st.toFixed(3), ['none','measured','estimated'][r.set], r.tt.toFixed(2), r.end, isDamp(r) ? 'damp' : isShut(r) ? 'shuttle' : 'move', r.n || 0, isSwung(r) ? 1 : 0, (+r.a0 || 0).toFixed(2), (r.sa ?? -1).toFixed(2)].join(',')));
  download('gantry_results_demo.csv', rows.join('\r\n'));
});

// ------------------------------------------------------------ วัดคาบแกว่งจริง → ความยาว L จริง
// หลังสั่งให้แกว่ง (หรือแกว่งด้วยมือ) ตอนรถจอดนิ่ง: หาจุดที่ ω ตัดศูนย์ (ทุกครึ่งคาบ) จากข้อมูลสด
// ใช้เวลาของ Board1 (ไม่โดนเน็ตกระตุก) · L = g·(T/2π)²  → ถ้าไม่ตรงกับ เชือก+CoM ที่ตั้ง กดปรับ CoM ได้เลย
// (โหมดไป-กลับใช้ L คำนวณจังหวะ: L คลาด ~15% ปิดระบบจะแกว่งน้อยกว่าที่ควรมาก)
let perMeas = null;
function measurePeriod(){
  const P = live; let cr = [], am = [];
  for (let i = P.length - 1; i > 0 && P.length - i < 600; i--){
    const a = P[i-1], b = P[i];
    const good = a && b && a.st === 0 && b.st === 0 && Math.abs(b.v) < 0.5 && b.amp > 1.5;
    if (!good){ if (cr.length) break; else continue; }
    if ((a.om < 0) !== (b.om < 0) && a.om !== b.om) { cr.push(a.t + (b.t - a.t) * (a.om / (a.om - b.om))); am.push(b.amp); }
  }
  if (cr.length < 7) return;
  cr = cr.slice(0, 13).reverse();                          // ล่าสุดไม่เกิน 6 คาบ
  const h = []; for (let i = 1; i < cr.length; i++) h.push(cr[i] - cr[i-1]);
  const m = avg(h), sd = Math.sqrt(avg(h.map(x => (x - m) ** 2)));
  if (!(m > 0.15) || sd > 0.06 * m) return;                // ไม่สม่ำเสมอ (มีคนแตะ/สัญญาณกวน) → ไม่เอา
  // แกว่งกว้าง คาบยาวกว่ามุมเล็ก (40° +3%, 60° +7%) → คิดกลับเป็นคาบมุมเล็ก ไม่งั้นได้ L ยาวเกินจริง
  const q = .5 * (1 + Math.sqrt(Math.cos(Math.min(170, avg(am.slice(0, cr.length))) * Math.PI / 360)));
  const T = 2 * m * q * q;
  if (perMeas && Math.abs(perMeas.T - T) < 1e-4) return;
  perMeas = { T, L:9.81 * (T / (2 * Math.PI)) ** 2, n:h.length / 2 };
  renderPeriod();
}
function renderPeriod(){
  if (!perMeas || !cfg){ $('#swPer').style.display = 'none'; $('#usePerRow').style.display = 'none'; return; }
  const rope = +$('#fRope').value, Lset = (rope + +cfg.com) / 1000, diff = (perMeas.L - Lset) / Lset * 100;
  const comNew = Math.round(perMeas.L * 1000 - rope);
  $('#swPer').style.display = 'block';
  $('#swPer').innerHTML = `⏱ คาบแกว่งที่วัดได้ <b>${fmt(perMeas.T,3)} s</b> (${fmt(perMeas.n,0)} คาบ) → L จริง <b>${fmt(perMeas.L*1000,0)} mm</b> · ตั้งไว้ ${fmt(Lset*1000,0)} mm (เชือก ${rope/10} cm + CoM ${fmt(+cfg.com,0)})`
    + (Math.abs(diff) < 3 ? ' <b class="ok">ตรงแล้ว ✓</b>' : ` <b class="bad">ต่าง ${diff > 0 ? '+' : ''}${fmt(diff,0)}%</b>`);
  const show = Math.abs(diff) >= 3 && comNew >= -200 && comNew <= 500;
  $('#usePerRow').style.display = show ? 'flex' : 'none';
  $('#btnUseL').textContent = `ใช้ค่านี้: ตั้ง CoM = ${comNew} mm (เชือก ${rope/10} cm)`;
  $('#btnUseL').dataset.com = comNew;
}
$('#btnUseL').onclick = async () => {
  const com = +$('#btnUseL').dataset.com;
  if (!confirm(`ตั้ง "ปลายเชือก→จุด CoM" = ${com} mm ให้ L ตรงกับคาบที่วัดได้?\n(ใช้กับเชือก ${$('#fRope').value/10} cm ที่เลือกอยู่)`)) return;
  try { fillCfg(await api('/api/config', { com })); toast(`ตั้ง CoM = ${com} mm แล้ว`); renderPeriod(); } catch(e){ toast('⚠ บันทึกไม่สำเร็จ'); }
};
window.addEventListener('resize', queueDraw);
if (window.matchMedia) matchMedia('(prefers-color-scheme: dark)').addEventListener('change', queueDraw);

// ======================================================================
//  DEMO: จำลอง Board1+Board2 ในเบราว์เซอร์ (เปิดไฟล์นี้ตรง ๆ หรือใส่ ?demo)
//  ใช้สมการ/ลอจิกเดียวกับเฟิร์มแวร์ ไว้ซ้อมใช้หน้าเว็บก่อนมีของจริง
// ======================================================================
const Demo = (() => {
  const G = 9.81, DT = 1/500;
  const CDEF = { spm:40, smin:-5, smax:300, com:20, z1:.5, wc:4, z2:1, alim:3000, vlim:450, axis:3, ginv:0, dinv:0, lim:0, ppr:400, rpm:600, emar:20, ts:1, swmax:20, auto:1, av:[1, 0, 0] };
  const COM_REAL = 8, AX_REAL = [.788, .492, .37];   // "ของจริง" ในโหมดจำลอง: ยาวกว่าที่ตั้ง + MPU ติดเอียง 38° (แกน X เห็น 79%)
  const STALL_RPM = 870;                             // มอเตอร์จำลองหลุดสเต็ปเกินนี้ → ลองปุ่มทดสอบความเร็วได้
  const axV = c => +c.axis === 3 ? c.av : [0, 1, 2].map(i => i === +c.axis ? 1 : 0);
  const sees = c => axV(c).reduce((s, v, i) => s + v * AX_REAL[i], 0);      // แกนที่ใช้อยู่เห็นกี่เท่าของมุมจริง
  const bigF = A => { const q = .5 * (1 + Math.sqrt(Math.cos(Math.min(A, 170) * Math.PI / 360))); return q * q; };   // bigSwingFreq
  const ampE = (th, dth, w0) => { const a = Math.sin(th * Math.PI / 360), b = dth * Math.PI / 360 / w0; return 2 * Math.asin(Math.sqrt(Math.min(a*a + b*b, .9999))) * 57.29578; };
  const isRun = s => (s >= 3 && s <= 5) || s === 8;
  const D = { boot: 12345, b1s: 777, ring: [], idx: 1, logs: [], logId: 1, res: [], rv: 1, cfg: { ...CDEF, synced:1, cv:1 }, ret: null, tgt: 0,
    off: 60, lh: false, le: false, homed: false, latch: 0, hp: 0,   // สวิตช์ HOME อยู่ที่ตำแหน่งจริง 0, END ที่ 330 mm
    st: 0, tick: 0, x: 0, v: 0, a: 0, th: 0, om: 0, thm: 0, amp: 0, zero: false, cal: false, run: 0, runId: 0, P: null, prof: null, t0: 0, K: null, m: null, wn: Math.sqrt(G/.22), still: 0, wait: 0, calN: 0,
    spt: null, spd: [0, 0, 0], slip: false,   // ทดสอบความเร็ว
    rope: 200, sw: null,     // rope = เชือกที่ใช้จำลองลูกตุ้ม, sw = สถานะ "สั่งให้แกว่ง"
    shu: null, ref: { th:0, om:0, thM:0, omM:0 } };   // shu = สถานะวิ่งไป-กลับ, ref = ลูกตุ้มอ้างอิง
  const log = (lv, t) => { D.logs.push([D.logId++, lv, 1, t]); if (D.logs.length > 30) D.logs.shift(); };
  // LPF ไจโร Butterworth ลำดับ 2 ที่ 4 Hz (ตรงกับ GYRO_LPF_HZ ใน Board1) · FR = ตัวเดียวกันสำหรับลูกตุ้มอ้างอิง
  const mkF = () => { const k = Math.tan(Math.PI*4*DT), q = Math.SQRT1_2, n = 1/(1 + k/q + k*k); return { b0:k*k*n, b1:2*k*k*n, b2:k*k*n, a1:2*(k*k - 1)*n, a2:(1 - k/q + k*k)*n, z1:0, z2:0 }; };
  const F = mkF(), FR = mkF();
  const bq = (F, x) => { const y = F.b0*x + F.z1; F.z1 = F.b1*x - F.a1*y + F.z2; F.z2 = F.b2*x - F.a2*y; return y; };
  const lpf = x => bq(F, x);
  const refReset = () => { D.ref = { th:0, om:0, thM:0, omM:0 }; FR.z1 = FR.z2 = 0; };
  function plan(from, to, vmax, amax){ const d = Math.abs(to - from), s = to >= from ? 1 : -1; let vp, ta, tc; if (d < vmax*vmax/amax){ vp = Math.sqrt(d*amax); ta = vp/amax; tc = 0; } else { vp = vmax; ta = vmax/amax; tc = (d - vmax*vmax/amax)/vmax; } return { x0:from, d, s, vp, a:amax, ta, tc, T:2*ta + tc, tgt:from + s*d }; }
  function ev(P, t){ let px, pv, pa; if (t <= 0){ px = pv = pa = 0; } else if (t < P.ta){ px = .5*P.a*t*t; pv = P.a*t; pa = P.a; } else if (t < P.ta + P.tc){ px = .5*P.a*P.ta*P.ta + P.vp*(t - P.ta); pv = P.vp; pa = 0; } else if (t < P.T){ const td = P.T - t; px = P.d - .5*P.a*td*td; pv = P.a*td; pa = -P.a; } else { px = P.d; pv = 0; pa = 0; } return [P.x0 + P.s*px, P.s*pv, P.s*pa]; }
  function swingFree(from, to, vmax, amax, Tp){ const d = Math.abs(to - from); for (let n = 1; n <= 20; n++){ const ta = n*Tp; let v = vmax; if (v*ta > d) v = d/ta; const a = v/ta; if (a <= amax) return plan(from, to, v, a); } return plan(from, to, vmax, amax); }
  function setV(v){ const c = D.cfg, vl = vCapOf(D.st === 10 ? { ...c, rpm:D.spt.rpm } : c); v = Math.max(-vl, Math.min(vl, v)); if (+c.lim && D.lh && v < 0) v = 0; if (+c.lim && D.le && v > 0) v = 0; if (D.zero && !(D.st === 10 && D.spt.ph >= 2)){ const dp = c.smax - D.x, dn = D.x - c.smin, vp = dp > 0 ? Math.sqrt(2*c.alim*dp) : 0, vn = dn > 0 ? Math.sqrt(2*c.alim*dn) : 0; if (v > vp){ v = vp; D.sh = true; } if (v < -vn){ v = -vn; D.sh = true; } } D.a = (v - D.v)/DT; D.v = v; }
  function finish(reason, t){                          // ตรงกับ sendResult() ใน Board1
    const m = D.m, Q = D.P, damp = +Q.damp, S = D.shu, mv = Math.max(0, Math.min(damp || !S ? 0 : S.end, t));
    const R = { i:0, ep:Math.floor(Date.now()/1000), run:D.runId, mode:+Q.mode, set:0, end:reason, sl:D.sh ? 1 : 0, m:+Q.mass, r:+Q.rope, tr:+Q.trial, d:damp ? 0 : +Q.dist, v:+Q.vmax, a:+Q.amax, T:mv, mm:m.mm, ma:m.ma, st:-1, tt:-1, fe:D.x - D.tgt, ov:m.ov, th:+Q.thr, ac:m.ac,
      o:damp ? OPT_DAMP : OPT_SHUTTLE | (+Q.sync ? OPT_SYNC : 0) | (+Q.wait ? OPT_WAIT : 0) | (m.swung ? OPT_SWUNG : 0), n:damp ? 0 : +Q.trips,
      a0:m.a0 || 0, sa:-1 };
    if (reason === 0){ R.set = 1; R.st = Math.max(0, m.bad - mv); R.sa = Math.max(0, m.ls); }
    else if (reason === 1 && m.A1 > 0 && D.amp < m.A1 && D.amp > Q.thr && t - m.t1 > 2){ const lam = Math.log(m.A1/D.amp)/(t - m.t1); R.set = 2; R.st = m.t1 + Math.log(m.A1/Q.thr)/lam - mv; R.sa = mv + R.st; }
    if (R.st >= 0) R.tt = mv + R.st;
    if (reason === 5){ R.mm = R.ma = R.ov = R.fe = R.sl = 0; R.T = 0; R.a0 = D.amp; }
    R.i = D.res.length; D.res.push(R); D.rv++;
    log(reason === 0 ? 0 : 1, R.n && m.swung ? `จบ Run#${D.runId} (${ENDN[reason]}) เริ่ม ${R.a0.toFixed(1)}° นิ่งที่ ${R.sa.toFixed(1)}s`
      : R.n ? `จบ Run#${D.runId} (${ENDN[reason]}) θวิ่ง ${m.mm.toFixed(1)}° หลังจอด ${m.ma.toFixed(1)}°` : `จบ Run#${D.runId} (${ENDN[reason]}) θmax=${m.mm.toFixed(2)}° settle=${R.st.toFixed(2)}s`);
    D.st = Math.abs(D.v) > .01 ? 6 : 0;
  }
  // วิ่งไป-กลับ (ตรงกับ legToB / planLeg / shuttleRef / beginProfile ใน Board1)
  const legToB = S => (S.leg % 2 === 0) === S.firstB;
  function planLeg(){
    const S = D.shu, toB = legToB(S), fr = S.leg === 0 ? S.x0 : (toB ? S.A : S.B), to = toB ? S.B : S.A;
    D.prof = +D.P.mode === 1 ? swingFree(fr, to, +D.P.vmax, +D.P.amax, S.Tp) : plan(fr, to, +D.P.vmax, +D.P.amax);
    S.parked = false; S.t0 = D.tick;
  }
  function beginShuttle(){
    const S = D.shu;
    D.t0 = D.tick; S.leg = 0; S.end = 1e9; refReset();
    S.x0 = D.x; S.firstB = (S.B - S.x0) >= (S.x0 - S.A);       // ไปปลายที่ไกลกว่าก่อน
    const sw = D.amp >= SWING_GO;
    D.m = { mm:0, ma:0, bad:0, ov:0, ac:0, A1:-1, t1:0, a0:D.amp, ls:D.amp >= +D.P.thr ? 0 : -1, swung:sw }; D.sh = false;
    if (sw) log(0, `ออกตัวทั้งที่แกว่ง ${D.amp.toFixed(1)}° จาก x=${D.x.toFixed(0)}`);
    planLeg(); D.st = 4;
  }
  function startShuttle(body){                         // ตรงกับ startRun ใน Board1 (ส่วนวิ่งไป-กลับ)
    if (!D.cal){ log(1, 'ไม่รับ RUN: กดคาลิเบรตไจโรก่อน'); return; }
    if (!D.zero){ log(1, 'ไม่รับ RUN: ' + (+D.cfg.lim ? 'กด Back to origin ก่อน' : 'jog รถไปหัวราง แล้วกด Set Zero ก่อน')); return; }
    const C = D.cfg, Q = { ...body }, P = shuttlePlan(C, Q.rope, Q.vmax, Q.amax, Q.dwell, Q.trips, +Q.sync);
    if (!P.ok){ log(1, `ไม่รับ RUN: รางสั้นไป (${P.A.toFixed(0)}..${P.B.toFixed(0)} mm) เช็กขอบราง/ระยะเผื่อ`); return; }
    if (!P.sync && +Q.vmax > P.vc + .5) log(1, `v ${(+Q.vmax).toFixed(0)} mm/s เกินที่มอเตอร์ไหว → ใช้ ${P.vc.toFixed(0)} mm/s`);
    Q.vmax = P.v; Q.amax = P.a; Q.dwell = P.dwell; Q.trips = P.trips; Q.dist = P.d; D.P = Q; D.rope = +Q.rope;
    D.shu = { A:P.A, B:P.B, Tp:P.Tp, dwell:P.dwell, legs:2*P.trips, leg:0, parked:false, t0:0, end:1e9, x0:P.A, firstB:true, goNow:!+Q.wait };
    D.tgt = P.A; D.wn = Math.sqrt(G/P.L); D.K = gains(P.L, C.z1, C.wc, C.z2);
    D.runId++; D.m = { mm:0, ma:0, bad:0, ov:0, ac:0, A1:-1, t1:0, a0:D.amp, ls:-1 }; D.wait = D.tick; D.still = 0;
    log(0, `Run#${D.runId} ไป-กลับ ${P.trips} รอบ ${+Q.mode ? 'เปิดระบบ' : 'ปิดระบบ'} ${P.A.toFixed(0)}↔${P.B.toFixed(0)} mm v${P.v.toFixed(1)} จอด${P.dwell.toFixed(2)}s`);
    log(0, `L=${P.L.toFixed(3)} คาบ ${P.Tp.toFixed(3)}s K=${D.K.k1.toFixed(1)},${D.K.k2.toFixed(1)},${D.K.k3.toFixed(1)},${D.K.k4.toFixed(2)}`);
    let goTo = P.A;                                     // ออกตัวจากไหน (แกว่งอยู่ = ตรงนี้ / ชิดปลายราง = กลางราง)
    if (!+Q.wait && D.amp >= SWING_GO){
      if (Math.min(D.x - P.A, P.B - D.x) >= 40) goTo = D.x;
      else { goTo = (P.A + P.B)/2; log(0, 'แกว่งอยู่แต่ชิดปลายราง → ไปกลางรางก่อน'); }
    }
    if (Math.abs(D.x - goTo) > 1){ D.ret = swingFree(D.x, goTo, P.v, P.a, P.Tp); D.t0 = D.tick; D.st = 8; log(0, `ไป ${goTo.toFixed(0)} mm ก่อน (${D.ret.T.toFixed(1)} วิ ไม่ให้แกว่ง)`); }
    else if (+Q.wait){ D.wait = D.tick; D.st = 3; }
    else beginShuttle();
  }
  // ---- สั่งให้แกว่ง (ตรงกับ SwingIdent / beginShake / swingIdentify / swingPump ใน Board1) ----
  function mkIdent(){
    const f = mkF(); let y0 = 0, y1 = 0, u0 = 0, u1 = 0, d0 = 0, d1 = 0, ua = 0, n = 0;
    const N = [0,0,0,0,0].map(() => [0,0,0,0,0]), o = { t:0 };
    o.step = (y, v) => {
      const W = 6, Z = .7; ua += (d1 - ua)*.425; d1 = d0; d0 = v;
      const u = bq(f, ua), ay = W*W*(y - y0) - 2*Z*W*y1, au = W*W*(u - u0) - 2*Z*W*u1, r = [-y1, -y0, -au, .05, ay];
      y0 += y1*DT + .5*ay*DT*DT; y1 += ay*DT; u0 += u1*DT + .5*au*DT*DT; u1 += au*DT;
      if (++o.t % 5 || o.t < 250) return;
      for (let i = 0; i < 5; i++) for (let j = i; j < 5; j++) N[i][j] += r[i]*r[j];
      n++;
    };
    o.solve = () => {
      if (n < 60 || N[4][4] <= 0) return null;
      const at = (i, j) => i <= j ? N[i][j] : N[j][i], A = [0,1,2,3].map(i => [0,1,2,3,4].map(j => at(i, j))), z = [0,0,0,0];
      const wt = .005*N[4][4]/n/.04; A[0][0] += wt; A[0][4] += wt*.1;
      for (let i = 0; i < 4; i++){
        let p = i; for (let q = i + 1; q < 4; q++) if (Math.abs(A[q][i]) > Math.abs(A[p][i])) p = q;
        if (Math.abs(A[p][i]) < 1e-12) return null;
        [A[i], A[p]] = [A[p], A[i]];
        for (let q = i + 1; q < 4; q++){ const m = A[q][i]/A[i][i]; for (let j = i; j < 5; j++) A[q][j] -= m*A[i][j]; }
      }
      for (let i = 3; i >= 0; i--){ z[i] = A[i][4]; for (let j = i + 1; j < 4; j++) z[i] -= A[i][j]*z[j]; z[i] /= A[i][i]; }
      let sse = N[4][4]; for (let i = 0; i < 4; i++){ sse -= 2*z[i]*N[i][4]; for (let j = 0; j < 4; j++) sse += z[i]*z[j]*at(i, j); }
      if (z[1] < 12) return null;
      const L = G/z[1]; return { L, k:z[2]*L, r2:1 - sse/N[4][4] };
    };
    return o;
  }
  function beginShake(){
    const S = D.sw; S.ph = 1; S.t0 = D.tick; S.wo = D.wn * bigF(D.amp); S.V = 0; S.r = 1; S.lam = .05; S.okT = 0; S.still = D.amp < 1.5;
    S.psi = S.still ? Math.PI/2 : Math.atan2(D.thm, D.omD/D.wn);
    S.exT = D.thm/57.29578; S.exO = D.omD/57.29578; S.last = null; S.neg = 0; S.idDone = S.adapt = false; S.id = mkIdent();
  }
  function setTs(s){ D.thm *= D.cfg.ts/s; D.cfg.ts = s; }
  function swingIdentify(){
    const S = D.sw, q = S.id.solve();
    if (!q || q.r2 < .97 || q.L < .08 || q.L > .8) return true;
    if (q.k < -.3) return ++S.neg < 2;
    S.neg = 0; if (q.k < .3 || q.k > 1.3) return true;
    const agree = S.last && Math.abs(q.k/S.last.k - 1) < .03 && Math.abs(q.L/S.last.L - 1) < .03;
    S.last = { k:q.k, L:q.L }; if (!agree) return true;
    S.idDone = true;
    const Lc = (S.rope + +D.cfg.com)/1000;
    if (+D.cfg.auto && +D.cfg.axis === 3){               // รวม 3 แกน (ของจริงหาทิศจากไจโร 3 แกน ดู swingAxis · demo รู้ทิศอยู่แล้ว)
      const dot = sees(D.cfg); if (dot < .9986){ D.cfg.av = AX_REAL.slice(); D.cfg.ts /= dot; S.r *= dot; F.z1 /= dot; F.z2 /= dot; S.adapt = true; }
    }
    q.k /= S.r; if (+D.cfg.axis === 3 && Math.abs(q.k - 1) < .06) q.k = 1;
    if (Math.abs(q.k/D.cfg.ts - 1) > .03 || Math.abs(q.L/Lc - 1) > .03) S.adapt = true;
    if (S.adapt && +D.cfg.auto){ setTs(q.k); D.cfg.com = q.L*1000 - S.rope; }
    return true;
  }
  function swingPump(){
    const S = D.sw, C = D.cfg, A = D.amp, w = S.wo, tP = (D.tick - S.t0)*DT, d2r = Math.PI/180, r = w/(2*Math.PI*4);
    const lag = w*.006 + 1/(w*3) + Math.atan2(Math.SQRT2*r, 1 - r*r), ph = Math.atan2(D.thm, (D.omD - D.thm/3)/w) + lag;
    const gate = Math.max(0, Math.min(1, (A*C.ts - .8)/1.5)), e = Math.atan2(Math.sin(ph - S.psi), Math.cos(ph - S.psi))*gate;
    S.wo = Math.max(3.5, Math.min(14, S.wo + 2*e*DT)); const dPsi = S.wo + 3*e, psi0 = S.psi; S.psi += dPsi*DT; D.wn = S.wo/bigF(A);
    const L = G/(D.wn*D.wn)*1000, err = S.tgt - A, xc = (+C.smin + +C.smax)/2;
    const vMax = Math.min(.8*vCapOf(C), .8*C.alim/S.wo), vTop = Math.min(vMax, 2*L*S.tgt*d2r/(2.5*2*Math.PI/S.wo));
    let want = 2*L*d2r*(1.6*err + S.lam*A);
    if (Math.abs(err) < .15*S.tgt && Math.abs(want) < vTop) S.lam = Math.max(0, Math.min(.6, S.lam + .32*err/S.tgt*DT));
    want = Math.max(-vTop, Math.min(vTop, want)); const dv = vMax*2*DT; S.V += Math.max(-dv, Math.min(dv, want - S.V));
    setV(-S.V*Math.sin(S.psi)*dPsi/S.wo + 5*(xc + S.V/S.wo*Math.cos(S.psi) - D.x));
    if (!S.ready && S.still){
      S.exO += (-S.wo*S.wo*S.exT - .1*S.exO - D.a/L)*DT; S.exT += S.exO*DT;
      const ex = Math.hypot(S.exT, S.exO/S.wo)/d2r;
      if (ex < 13 || S.id.t < 1000) S.id.step(D.omR*S.r*d2r, D.v/1000);
      if ((D.tick - S.t0) % 125 === 0 && tP > 1.4 && A*C.ts > 1.5 && !swingIdentify()){ log(2, "มุมกลับด้าน! สลับ 'กลับเครื่องหมายมุม'"); D.st = 6; D.swRun = null; return; }
      if (ex > S.tgt + 5 && A < .5*ex){ log(2, `MPU เห็นแค่ ${A.toFixed(1)}° (ควร ~${ex.toFixed(0)}°) เช็กแกนไจโร`); D.st = 6; D.swRun = null; return; }
    }
    S.okT = Math.abs(err) < Math.max(.3, .1 + .02*S.tgt) ? S.okT + DT : 0;
    if (!S.ready){
      const late = tP > 15 + .5*Math.max(0, S.tgt - 20);
      if ((S.okT > .4 && !(S.still && !S.idDone && tP < 5)) || late){
        S.ready = true; S.tR = D.tick;
        if (S.adapt && +C.auto){ C.cv++; log(0, `วัดจริง: L ${(S.rope + C.com).toFixed(0)} mm คาบ ${(2*Math.PI*Math.sqrt((S.rope + C.com)/1000/G)).toFixed(2)}s MPU เห็น ${(C.ts*100).toFixed(0)}% → ปรับแล้ว`);
          if (+C.axis === 3) log(0, `รวม 3 แกน: X ${C.av[0].toFixed(2)} Y ${C.av[1].toFixed(2)} Z ${C.av[2].toFixed(2)} (แกนเดียวเห็นแค่ ${(100*C.ts*Math.max(...C.av.map(Math.abs))).toFixed(0)}%)`); }
        else if (S.adapt) log(1, `วัดจริง: L ${(S.last.L*1000).toFixed(0)} mm MPU เห็น ${(S.last.k*100).toFixed(0)}% (ปิดปรับเองไว้)`);
        log(late ? 1 : 0, late ? `แกว่งได้แค่ ${A.toFixed(1)}° (ตั้ง ${S.tgt.toFixed(0)}°)` : `แกว่ง ${A.toFixed(1)}° แล้ว (ตั้ง ${S.tgt.toFixed(0)}°) ${D.swRun ? 'ออกตัว' : 'กดเริ่มได้เลย'}`);
      }
    }
    const cross = psi0 < Math.PI && S.psi >= Math.PI; if (S.psi >= 2*Math.PI) S.psi -= 2*Math.PI; else if (S.psi < 0) S.psi += 2*Math.PI;
    if (S.ready && cross){
      if (D.swRun){ const go = D.swRun; D.swRun = null; D.st = 0; if (+go.damp) startDamp(go); else startShuttle(go); }
      else if ((D.tick - S.tR)*DT > 20){ log(0, 'ครบ 20 วิ ไม่ได้กดเริ่ม → ปล่อย'); D.st = 0; }
    }
  }
  // ---- ทดสอบความเร็ว (ตรงกับ startSpeedTest / sptBegin / sptLost / sptDone / speedTestStep ใน Board1) ----
  const sptV = () => D.spt.rpm/60*D.cfg.ppr/D.cfg.spm;
  function sptMove(to, v){ D.prof = plan(D.x, to, v, v > 50 ? +D.cfg.alim : 600); D.t0 = D.tick; D.sh = false; }
  function sptHome(){ D.hp = 0; D.zero = false; D.homed = false; D.st = 7; log(0, 'Back to origin: วิ่งหา HOME...'); }
  function sptBegin(){
    const S = D.spt, v = sptV(); if (v > +D.cfg.vlim || v*D.cfg.spm > 19999){ sptDone(false); return; }
    S.on = true; S.pass = 0; S.ph = 0; D.st = 10; sptMove(D.cfg.smax - D.cfg.emar, v); log(0, `ลอง ${S.rpm} rpm (${v.toFixed(0)} mm/s)...`);
  }
  function sptLost(how){
    const S = D.spt; D.v = 0; D.a = 0; log(0, `${S.rpm} rpm: หลุดสเต็ป (${how})`);
    const again = !S.fine && S.ok > 0; if (again){ S.fine = true; S.rpm = S.ok + 50; } else sptDone(true);
    sptHome(); S.on = again;
  }
  function sptDone(lost){
    const S = D.spt, set = S.ok ? Math.floor(S.ok*.95/10)*10 : 0; S.on = false;
    if (S.ok){ D.cfg.rpm = set; D.cfg.cv++; log(0, `ไหวสุด ${S.ok} rpm → ตั้งเพดาน ${set} rpm (${(set/60*D.cfg.ppr/D.cfg.spm).toFixed(0)} mm/s)`); } else log(2, 'หลุดตั้งแต่ 600 rpm! เช็กไฟเลี้ยงไดรเวอร์');
    D.spd = [D.spd[0] + 1, S.ok, set]; if (!lost){ D.prof = plan(D.x, 0, 50, 600); D.t0 = D.tick; D.st = 1; }
  }
  function sptStep(){
    const S = D.spt, t = (D.tick - D.t0)*DT, B = D.cfg.smax - D.cfg.emar, A = +D.cfg.smin + +D.cfg.emar;
    if (D.lh && D.v < -.01 && S.ph !== 3){ sptLost('ถึง HOME ก่อนกำหนด'); return; }
    if (S.ph === 3){
      const er = D.x + 8;
      if (D.lh){ D.v = 0; D.a = 0;
        if (Math.abs(er) > .3){ sptLost(`คลาด ${er.toFixed(1)} mm`); return; }
        if (S.pass === 0){ S.pass = 1; S.ph = 0; sptMove(B, 50); return; }
        S.ok = S.rpm; log(0, `${S.rpm} rpm: ผ่าน ✓`); if (S.fine){ sptDone(false); return; } S.rpm += 100; sptBegin(); return; }
      if (er < -5){ sptLost('คลาดเกิน 5 mm'); return; }
      setV(Math.max(-4, D.v - 600*DT)); return;
    }
    const [xr, vr] = ev(D.prof, t); setV(vr + 5*(xr - D.x)); if (t < D.prof.T + .15) return;
    if (S.ph === 0){ S.ph = 1; sptMove(A, S.pass === 1 ? sptV() : 50); } else if (S.ph === 1){ S.ph = 2; sptMove(-5, 30); } else S.ph = 3;
  }
  function startDamp(body){                            // หยุดแกว่งอยู่กับที่ (ตรงกับ startDamp)
    const C = D.cfg, Q = { ...body };
    if (!D.zero){ log(1, 'ไม่รับ RUN: ' + (+C.lim ? 'กด Back to origin ก่อน' : 'jog รถไปหัวราง แล้วกด Set Zero ก่อน')); return; }
    if (D.amp < 2*(+Q.thr)){ log(1, `ลูกตุ้มแกว่งแค่ ${D.amp.toFixed(1)}° กด สั่งให้แกว่ง ก่อน`); return; }
    Q.vmax = vCapOf(C); Q.amax = C.alim; Q.dist = 0; Q.trips = 0; D.P = Q; D.tgt = D.x; D.rope = +Q.rope; D.shu = null; refReset();
    const L = (+Q.rope + C.com)/1000; D.wn = Math.sqrt(G/L); D.K = gains(L, C.z1, C.wc, C.z2);
    D.runId++; D.prof = plan(D.x, D.x, 1, 1); D.m = { mm:D.amp, ma:0, bad:0, ov:0, ac:0, A1:-1, t1:0, a0:D.amp, ls:0 }; D.sh = false; D.t0 = D.tick; D.st = 5;
    log(0, `Run#${D.runId} หยุดแกว่ง ${+Q.mode ? 'ชดเชย' : 'ไม่ชดเชย'} เริ่ม ${D.amp.toFixed(1)}° x=${D.x.toFixed(0)} L=${L.toFixed(3)}`);
  }
  function step(){
    D.tick++;
    // ---- plant: ลูกตุ้มไม่เชิงเส้น + หน่วงอากาศนิดหน่อย ----
    const L = ((D.rope || 200) + COM_REAL)/1000, sub = 5, h = DT/sub;
    const hand = D.st === 3 || D.st === 2 ? 4 : 0;   // ตอนรอนิ่ง/คาลิเบรต = เหมือนเอามือจับลูกตุ้มให้นิ่ง
    // หน่วงอากาศ 0.08 → ปล่อยแกว่งเองหายช้า ~25 วิ/เท่า e (ของจริงที่วัดได้ ~10–20 วิ)
    for (let i = 0; i < sub; i++){ const thdd = (-G*Math.sin(D.th) - D.a/1000*Math.cos(D.th))/L - (.08 + hand)*D.om; D.om += thdd*h; D.th += D.om*h; }
    D.x += D.v*DT;
    if (rpmOf(Math.abs(D.v), D.cfg) > STALL_RPM) D.slip = true; else if (Math.abs(D.v) < .5) D.slip = false;
    if (D.slip) D.off -= D.v*DT;                         // หลุดสเต็ป: ตัวเลขเดิน แต่รถจริงไม่ขยับ
    const omR = lpf(D.om*57.2958*sees(D.cfg) + (Math.random() - .5)*.15), omD = omR/D.cfg.ts, tau = isRun(D.st) ? 2 : 3;   // τ ตอนทดลอง 2 วิ (TAU_LEAK_RUN)
    D.omR = omR; D.omD = omD;
    D.thm += omD*DT; D.thm -= D.thm*DT/tau;
    D.amp = ampE(D.thm, omD - D.thm/tau, D.wn);
    const tp = D.x + D.off, limOnD = !!+D.cfg.lim; D.lh = limOnD && tp <= 0; D.le = limOnD && tp >= 330;
    if (D.st !== 7 && D.st !== 10 && ((D.lh && D.v < -.01) || (D.le && D.v > .01))){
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
        if (t > D.prof.T + .1){ D.st = 0; D.homed = true; D.latch = 0; if (D.spt && D.spt.on) sptBegin(); else log(0, 'Back to origin เสร็จ ✓ รถอยู่ที่ 0 mm พร้อมทดลอง'); }
      }
    }
    if (D.st === 0) setV(0);
    else if (D.st === 10) sptStep();
    else if (D.st === 6){ const dv = 3000*DT; setV(Math.abs(D.v) <= dv ? 0 : D.v - Math.sign(D.v)*dv); if (D.v === 0) D.st = 0; }
    else if (D.st === 2){ setV(0); if (++D.calN >= 1000){ D.cal = true; D.thm = 0; D.st = 0; log(0, 'คาลิเบรตผ่าน bias=0.12°/s sd=0.05'); } }
    else if (D.st === 1){ const t = (D.tick - D.t0)*DT, [xr, vr] = ev(D.prof, t); setV(vr + 5*(xr - D.x)); if (t > D.prof.T + .1) D.st = 0; }
    else if (D.st === 8){ const t = (D.tick - D.t0)*DT, [xr, vr] = ev(D.ret, t); setV(vr + 5*(xr - D.x)); if (t > D.ret.T + .1){ if (D.shu.goNow) beginShuttle(); else { D.st = 3; D.wait = D.tick; D.still = 0; } } }
    else if (D.st === 9){                                // สั่งให้แกว่ง (ตรงกับ ST_SWING)
      const S = D.sw, t = (D.tick - D.t0)*DT;
      if (S.ph === 0){ const [xr, vr] = ev(D.ret, t); setV(vr + 5*(xr - D.x)); if (t > D.ret.T + .1) beginShake(); }
      else {
        swingPump();
      }
    }
    else if (D.st === 3){ setV(0); D.still = D.amp < .6 ? D.still + 1 : 0;
      if (D.still >= 250) beginShuttle();
      else if ((D.tick - D.wait)*DT > 15){ log(1, 'ลูกตุ้มไม่นิ่ง จับให้นิ่งแล้วกดใหม่'); D.m = { mm:0, ma:0, bad:0, ov:0, ac:0, A1:-1, t1:0 }; finish(5, 0); } }
    else if (D.st === 4 || D.st === 5){                  // ตรงกับ case ST_RUN_MOVE/SETTLE ใน Board1
      const t = (D.tick - D.t0)*DT, S = D.shu, damp = +D.P.damp, K = D.K;
      let xr = D.tgt, vr = 0, ar = 0;
      if (D.st === 4){
        const tp = (D.tick - S.t0)*DT;
        if (!S.parked){ [xr, vr, ar] = ev(D.prof, tp); if (tp >= D.prof.T){ S.parked = true; S.t0 = D.tick; if (S.leg + 1 >= S.legs){ S.end = t; D.tgt = D.prof.tgt; D.st = 5; } } }
        else { xr = D.prof.tgt; if (tp >= S.dwell){ S.leg++; planLeg(); } }
      }
      const moving = D.st === 4, R = D.ref, w2 = D.wn*D.wn;
      R.om += (-w2*R.th - ar/1000*w2/G)*DT; R.th += R.om*DT;              // ลูกตุ้มอ้างอิง
      R.omM = bq(FR, R.om*57.29578); R.thM += R.omM*DT; R.thM -= R.thM*DT/2;
      if (+D.P.mode === 1){ let a = ar + K.k1*(xr - D.x) + K.k2*(vr - D.v) + K.k3*(D.thm - R.thM)/57.2958*1000 + K.k4*(omD - R.omM)/57.2958*1000; a = Math.max(-D.cfg.alim, Math.min(D.cfg.alim, a)); setV(D.v + a*DT);
        if (D.sh){ log(1, `ชดเชยจนรถแตะขอบ x=${D.x.toFixed(0)} mm หยุดรอบนี้`); finish(3, t); return; } }
      else setV(vr + 5*(xr - D.x));
      const m = D.m, ab = Math.abs(D.thm);
      if (D.amp >= +D.P.thr) m.ls = t;                  // "หยุดแกว่งที่" = ครั้งสุดท้ายที่แกว่ง ≥ เกณฑ์นิ่ง
      if (moving) m.mm = Math.max(m.mm, ab); else m.ma = Math.max(m.ma, ab);
      m.ov = Math.max(m.ov, damp ? Math.abs(D.x - D.tgt) : Math.max(D.x - S.B, S.A - D.x)); m.ac = Math.max(m.ac, Math.abs(D.a));
      if (moving) m.bad = t;
      else {
        const end = damp ? 0 : S.end;
        if (m.A1 < 0 && t >= end + 1){ m.A1 = D.amp; m.t1 = t; }
        const ok = D.amp < +D.P.thr && Math.abs(D.v) < 5; if (!ok) m.bad = t;
        if (t - m.bad >= +D.P.hold) finish(0, t); else if (t - end >= +D.P.tout) finish(1, t);
      }
    }
    if (D.tick % 10 === 0){
      const rs = isRun(D.st), rt = (D.st === 4 || D.st === 5) ? (D.tick - D.t0)*DT : 0;
      const leg = D.st === 10 ? Math.round(D.spt.rpm/10) : D.st === 9 ? (D.sw.ph === 0 ? SW_CENTER : D.sw.ready ? SW_HOLD : SW_PUMP) : D.st === 4 && D.shu ? (D.shu.leg + 1) | (D.shu.parked ? LEG_PARKED : 0) | (legToB(D.shu) ? 0 : LEG_TO_A) : 0;
      D.ring.push([D.idx++, Math.round(D.tick*2), rs ? D.runId : 0, rt, D.x, D.v, D.thm, omD, D.amp, D.a, D.st, rs ? +D.P.mode : 0, 1 | (D.cal ? 2 : 0) | (D.zero ? 4 : 0) | 32 | (D.lh ? 64 : 0) | (D.le ? 128 : 0), 0, 410,
        (D.homed ? 1 : 0) | (D.latch === 1 ? 2 : 0) | (D.latch === 2 ? 4 : 0), leg]);
      if (D.ring.length > 400) D.ring.shift();
    }
  }
  setInterval(() => { for (let i = 0; i < 10; i++) step(); }, 20);
  setTimeout(() => { D.th = .12; log(0, 'Board1 บูตเพราะ: ไฟเข้าใหม่ (ไฟดับ/สายหลวม/ขา EN)'); log(0, 'B1 192.168.1.23 คุยกับ B2 192.168.1.10 ได้แล้ว (โหมดจำลอง)'); D.st = 2; }, 300);
  function handle(path, body){
    const u = new URL(path, 'http://x'), q = Object.fromEntries(u.searchParams);
    if (u.pathname === '/api/state'){
      const since = +q.since, logS = +q.log; let s = D.ring.filter(r => r[0] > since); if (since === 0) s = s.slice(-120); s = s.slice(0, 120);
      return { boot:D.boot, up:1, b1:1, age:20, rssi:-48, rssi2:-52, loss:0.2, cl:0, q:0, cfgOk:1, cv:D.cfg.cv, rv:D.rv, nres:D.res.length, fs:1,
        net:0, ssid:'DemoWiFi_2.4G', ip:'192.168.1.10', b1ip:'192.168.1.23', b1peer:'192.168.1.10', b1rst:1, b1rb:0, b1drop:0, b1up:Math.round(D.tick/500), b2rst:1, b2drop:0, b2why:0, spd:D.spd,
        tm:D.ring[D.ring.length - 1] || null, gap:0, s, last:s.length ? s[s.length - 1][0] : since, logs:D.logs.filter(l => l[0] > logS) };
    }
    if (u.pathname === '/api/cmd'){
      const c = body.c;
      const zh = +D.cfg.lim ? 'กด Back to origin ก่อน' : 'jog รถไปหัวราง แล้วกด Set Zero ก่อน';
      if (c === 'stop'){
        if (D.st === 4 || D.st === 5) finish(2, (D.tick - D.t0)*DT);
        else if (D.st === 8 || D.st === 3){ log(1, `ยกเลิก Run#${D.runId} (ยังไม่ได้เริ่มวิ่ง ไม่ลงผล)`); D.st = Math.abs(D.v) > .01 ? 6 : 0; }
        else if (D.st){ if (D.st === 10){ D.zero = false; D.homed = false; } D.st = 6; }
        D.swRun = null; if (D.spt) D.spt.on = false;
        log(1, 'STOP'); return { ok:true };
      }
      if (D.st === 9 && c === 'run'){ D.swRun = { ...body }; if (!D.sw.ready) log(0, `แกว่งถึง ${D.sw.tgt.toFixed(0)}° แล้วเริ่มทันที`); return { ok:true }; }
      if (D.st === 9 && c === 'swing'){ const S = D.sw; S.tgt = Math.max(2, Math.min(+D.cfg.swmax, +body.amp)); S.ready = false; S.okT = 0; if (S.ph === 1) S.t0 = D.tick; log(0, `เปลี่ยนเป้าเป็น ${S.tgt.toFixed(0)}°`); return { ok:true }; }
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
      if (c === 'spdtest'){                              // ทดสอบความเร็ว (ตรงกับ startSpeedTest)
        if (!+D.cfg.lim){ log(1, 'ทดสอบความเร็วต้องเปิดใช้ Limit switch ก่อน'); return { ok:true }; }
        D.spt = { on:true, rpm:600, ok:0, fine:false, pass:0, ph:0 }; sptHome(); log(0, 'ทดสอบความเร็ว: ใช้เวลา ~2-3 นาที เฝ้ารางไว้นะ');
      }
      if (c === 'calib'){ D.calN = 0; D.st = 2; log(0, 'คาลิเบรตไจโร 2 วิ ห้ามแตะลูกตุ้ม...'); }
      if (c === 'swing'){                                // สั่งให้แกว่ง (ตรงกับ startSwing)
        if (!D.cal){ log(1, 'ไม่รับสั่งแกว่ง: กดคาลิเบรตไจโรก่อน'); return { ok:true }; }
        if (!D.zero){ log(1, zh); return { ok:true }; }
        const C = D.cfg, L = (+body.rope + C.com)/1000, w = Math.sqrt(G/L), tgt = Math.max(2, Math.min(+C.swmax, +body.amp)), xc = (+C.smin + +C.smax)/2;
        if (+body.amp > +C.swmax + .05) log(1, `ขอ ${(+body.amp).toFixed(0)}° เกินเพดาน → ใช้ ${(+C.swmax).toFixed(0)}° แทน`);
        D.rope = +body.rope; D.wn = w; D.sh = false; D.swRun = null;
        D.sw = { tgt, rope:+body.rope, ph:0, ready:false };
        if (Math.abs(D.x - xc) > 1){ D.ret = swingFree(D.x, xc, Math.min(50, vCapOf(C)), 600, 2*Math.PI/w); D.t0 = D.tick; } else beginShake();
        D.st = 9;
        log(0, `สั่งแกว่ง ${tgt.toFixed(0)}° (L=${(L*1000).toFixed(0)} mm คาบ ${(2*Math.PI/w).toFixed(2)}s)`);
      }
      if (c === 'run' && +body.damp){ startDamp(body); return { ok:true }; }
      if (c === 'run') startShuttle(body);              // วิ่งไป-กลับ (ตรงกับ startRun ใน Board1)
      return { ok:true };
    }
    if (u.pathname === '/api/config'){ if (body){ if (body.reset) Object.assign(D.cfg, CDEF); else for (const k in body){ if (k === 'axis' && +body.axis === 3 && +D.cfg.axis !== 3) D.cfg.av = axV(D.cfg); D.cfg[k] = +body[k]; } D.cfg.cv++; if (!+D.cfg.lim) D.latch = 0; } return { ...D.cfg, com:+(+D.cfg.com).toFixed(1), ts:+(+D.cfg.ts).toFixed(3) }; }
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
