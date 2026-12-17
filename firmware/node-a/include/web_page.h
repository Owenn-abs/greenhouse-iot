#pragma once
#include <pgmspace.h>

static const char kWebPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="vi">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Node A · Greenhouse</title>
<style>
:root{color-scheme:light;--bg:#f4f6f5;--surface:#fff;--ink:#172720;--sub:#586962;--line:#dce3de;--green:#04794f;--soft:#e8f6ef;--accent:#0a8557;--amber:#aa5b0f;--red:#b33329;--btn:#08794f;--onbtn:#fff}
:root[data-theme="dark"]{color-scheme:dark;--bg:#101513;--surface:#181f1c;--ink:#eef4f0;--sub:#a3b4ab;--line:#303b35;--green:#6fe0ab;--soft:#163b2e;--accent:#46cc93;--amber:#ffbc69;--red:#ff948d;--btn:#6adba6;--onbtn:#0e2c1e}
*{box-sizing:border-box}
[hidden]{display:none!important}
body{margin:0;background:var(--bg);color:var(--ink);font:14px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;font-variant-numeric:tabular-nums;-webkit-font-smoothing:antialiased}
h2,h3,p{margin:0}
h2{font-size:17px;font-weight:650;letter-spacing:-.4px}
h3{font-size:13.5px;font-weight:560;display:flex;align-items:center;gap:7px;color:var(--sub)}
i{display:inline-flex;flex-shrink:0;align-items:center}
i svg{width:18px;height:18px;stroke:currentColor;fill:none;stroke-linecap:round;stroke-linejoin:round;stroke-width:1.75}
h3 i,.brand i{color:var(--green)}
button,input{font:inherit;color:inherit;border:1px solid var(--line);background:var(--surface);border-radius:5px;min-height:42px;padding:0 12px;max-width:100%}
button{font-weight:560;cursor:pointer;touch-action:manipulation;display:inline-flex;align-items:center;justify-content:center;gap:7px}
button:hover:not(:disabled){background:var(--bg);border-color:var(--sub)}
button:disabled{cursor:default;opacity:.52}
button[aria-pressed="true"]{color:var(--green);border-color:var(--green);background:var(--soft)}
button:focus-visible,input:focus-visible{outline:2px solid var(--accent);outline-offset:2px}
button.primary{background:var(--btn);color:var(--onbtn);border:none;min-height:44px;font-weight:620}
button.primary:hover:not(:disabled){background:var(--btn);filter:brightness(.92)}
button.stop{background:transparent;color:var(--red);border:1px solid var(--red);min-height:44px}
button.stop:hover:not(:disabled){background:var(--bg);color:var(--red)}
small,.muted{color:var(--sub);font-size:12.5px}
.wrap{width:min(1080px,94%);margin:auto}
header{background:var(--surface);border-bottom:1px solid var(--line)}
.bar,.row,.heading,.tools,.lang,.brand,.statusline{display:flex;align-items:center;gap:8px}
.bar,.row,.heading{justify-content:space-between}
.bar{min-height:54px}
.brand{font-size:17px;font-weight:680;letter-spacing:-.4px}
.tools button,.lang button{padding:0 8px;min-width:42px;min-height:42px;background:none;border:none;color:var(--sub)}
.lang{gap:0;font-size:13px;color:var(--line)}
.lang button[aria-pressed="true"]{color:var(--ink);font-weight:700;background:none}
.statusline{min-height:38px;flex-wrap:wrap;gap:4px 16px;padding:6px 0;font-size:12.5px;color:var(--sub)}
.status{display:inline-flex;align-items:center;gap:7px;font-size:13px}
.status:before{content:"";width:7px;height:7px;border-radius:50%;background:var(--dot,var(--sub));flex:none}
.good{--dot:var(--accent);color:var(--green)}
.bad{--dot:var(--red);color:var(--red)}
.caution{--dot:var(--amber);color:var(--amber)}
.badge{display:inline-flex;align-items:center;padding:2px 8px;border-radius:5px;border:1px solid var(--line);background:var(--soft);color:var(--green);font-size:12px;font-weight:600}
.notice,#feedback{padding:8px 12px;border-left:3px solid var(--amber);background:var(--surface);margin-bottom:10px;color:var(--amber);font-size:13px;border-radius:0 5px 5px 0}
#feedback{margin:12px 0 0;border-left-color:var(--accent);color:var(--green)}
#feedback.wait{border-left-color:var(--amber);color:var(--amber)}
#feedback.err{border-left-color:var(--red);color:var(--red)}
.layout{display:grid;grid-template-columns:minmax(0,1.55fr) minmax(320px,1fr);gap:14px;padding-bottom:24px}
.panel{background:var(--surface);border:1px solid var(--line);border-radius:6px;padding:18px 20px;min-width:0;display:flex;flex-direction:column}
.readings{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));padding:14px 0}
.readings>div+div,.soil>div+div{padding-left:16px;border-left:1px solid var(--line)}
strong{display:block;font-size:clamp(22px,3vw,36px);letter-spacing:-1.2px;line-height:1.2;font-weight:600;margin:4px 0}
.unit{font-size:.52em;color:var(--sub);font-weight:500;letter-spacing:-.2px;margin-left:3px}
.tank,.soil,.mode,.pump,.fan,.meta{border-top:1px solid var(--line)}
.tank{padding:12px 0 14px}
b{font-size:21px;font-weight:620;letter-spacing:-.5px}
.meter{display:flex;gap:2px;height:14px;border-radius:3px;overflow:hidden;margin:7px 0}
.meter span{flex:1;background:var(--line)}
.meter span.filled{background:var(--accent)}
.meter.low span.filled{background:var(--amber)}
.meter.crit span.filled{background:var(--red)}
.soil{display:grid;grid-template-columns:repeat(auto-fit,minmax(160px,1fr));gap:12px;padding:14px 0}
.soilValue{display:flex;align-items:baseline;flex-wrap:wrap;gap:4px 10px;margin-top:4px}
.meta{padding-top:10px;margin-top:auto;display:flex;justify-content:space-between;flex-wrap:wrap;gap:8px}
.mode{padding:12px 0;margin-top:10px;flex-wrap:wrap}
.segmented{display:flex;border-radius:5px}
.segmented button{font-size:13px;min-width:82px;padding:0 14px;border-radius:5px 0 0 5px}
.segmented button+button{margin-left:-1px;border-radius:0 5px 5px 0}
.segmented [aria-pressed="true"]{position:relative;z-index:1}
.controls h3{color:var(--ink)}
.pump{padding:12px 0;flex:1}
#durations{display:flex;flex-wrap:wrap;gap:6px;margin:10px 0}
#durations button{padding:0 8px;flex:1 1 56px;white-space:nowrap;font-size:13px}
#durations #btnCustom{flex:1.4 1 84px}
#customRow{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:10px}
#durationInput{width:92px}
#pumpBtn{width:100%}
#pumpNote:not(:empty){display:block;margin-top:7px}
.fan{padding:12px 0 2px;flex-wrap:wrap}
#fanState{margin-right:auto}
#fanBtn{min-width:116px}
dialog{padding:20px;border:1px solid var(--line);border-radius:6px;background:var(--surface);color:var(--ink);width:min(390px,92%)}
dialog::backdrop{background:#07151088}
dialog p{margin:10px 0 16px;color:var(--sub)}
dialog .row{gap:10px}
dialog button{flex:1;min-height:44px}
@media(max-width:820px){
.layout{grid-template-columns:1fr;gap:10px}
.panel{padding:14px}
.readings{padding:12px 0}
.readings>div+div,.soil>div+div{padding-left:10px}
}
@media(max-width:520px){
.brand{font-size:16px}
.readings h3{font-size:12px;gap:4px}
.readings i svg{width:15px;height:15px}
strong{font-size:21px;letter-spacing:-.8px}
.soil{grid-template-columns:1fr}
.soil>div+div{padding-left:0;border-left:none;padding-top:10px;border-top:1px solid var(--line)}
}
</style>
</head>
<body>
<header>
<div class="wrap bar">
<div class="brand"><i aria-hidden="true"><svg viewBox="0 0 24 24"><path d="M5 18C1 4 15 8 20 3c1 8 0 19-13 16M3 22l11-10"/></svg></i><span>Node A · Greenhouse</span></div>
<div class="tools">
<div class="lang" role="group" aria-label="Language">
<button type="button" id="langVi" aria-pressed="true">VI</button>|
<button type="button" id="langEn" aria-pressed="false">EN</button>
</div>
<button type="button" id="themeBtn" aria-label="Theme"></button>
</div>
</div>
</header>
<main class="wrap">
<div class="statusline">
<span id="wifiBadge">Wi-Fi —</span>
<span id="ipBadge">IP —</span>
<span id="mqttBadge" class="status">MQTT —</span>
<span id="uptimeBadge">—</span>
<span id="demoBadge" class="badge" hidden></span>
</div>
<div id="connNotice" class="notice" role="status" hidden></div>
<div class="layout">
<section class="panel">
<div class="heading">
<h2 data-t="monitoring"></h2>
<small id="pollState"></small>
</div>
<div class="readings">
<div>
<h3><i><svg viewBox="0 0 24 24"><path d="M9 14V5a3 3 0 0 1 6 0v9a5 5 0 1 1-6 0ZM12 9v9"/></svg></i><span data-t="outTemp"></span></h3>
<strong id="tempVal">—</strong>
<small id="tempSub">SHT40</small>
</div>
<div>
<h3><i><svg viewBox="0 0 24 24"><path d="M12 2C10 6 5 10 5 15a7 7 0 0 0 14 0c0-5-5-9-7-13Z"/></svg></i><span data-t="outHum"></span></h3>
<strong id="humVal">—</strong>
<small id="humSub">SHT40</small>
</div>
<div>
<h3><i><svg viewBox="0 0 24 24"><path d="M17 12a5 5 0 1 1-10 0 5 5 0 0 1 10 0M12 2v2m0 16v2M2 12h2m16 0h2"/></svg></i><span data-t="light"></span></h3>
<strong id="lightVal">—</strong>
<small id="lightSub">BH1750</small>
</div>
</div>
<div class="tank">
<div class="row">
<h3><i><svg viewBox="0 0 24 24"><path d="M2 8q2.5-2.5 5 0t5 0 5 0 5 0M2 14q2.5-2.5 5 0t5 0 5 0 5 0"/></svg></i><span data-t="tank"></span></h3>
<b id="waterVal">—</b>
</div>
<div id="waterMeter" class="meter" aria-hidden="true"></div>
<div class="row">
<span id="waterStatus" class="status">—</span>
<small id="distanceVal">—</small>
</div>
</div>
<div class="soil">
<div>
<h3 data-t="soil1"></h3>
<div class="soilValue">
<b id="soilVal">—</b>
<small id="soilSub">—</small>
</div>
</div>
<div id="demoSoilBox" hidden>
<div class="row">
<h3 data-t="demoSoil"></h3>
<span class="badge" data-t="demoTag"></span>
</div>
<div class="soilValue">
<b id="demoSoilVal">—</b>
<small data-t="demoOutNote"></small>
</div>
</div>
</div>
<div class="meta">
<small id="modbusVal">—</small>
<small data-t="liveOutputs"></small>
</div>
</section>
<section class="panel controls">
<h2 data-t="controls"></h2>
<div class="mode row">
<h3 data-t="mode"></h3>
<div class="segmented" role="group">
<button type="button" id="btnManual" aria-pressed="false" data-t="manual" disabled></button>
<button type="button" id="btnAuto" aria-pressed="false" data-t="auto" disabled></button>
</div>
</div>
<div class="pump">
<div class="row">
<h3><i><svg viewBox="0 0 24 24"><path d="M3 12h6v-2h6v2h3v5h3v-6q0-3-4-3H7m4-1V4M7 4h8"/></svg></i><span data-t="pump"></span></h3>
<span id="pumpState" class="status">—</span>
</div>
<div class="row" style="margin-top:6px">
<small id="pumpRemain"></small>
</div>
<div id="durations">
<button type="button" data-sec="5">5 s</button>
<button type="button" data-sec="10" aria-pressed="true">10 s</button>
<button type="button" data-sec="30">30 s</button>
<button type="button" data-sec="60">60 s</button>
<button type="button" id="btnCustom" data-t="custom"></button>
</div>
<div id="customRow" hidden>
<small id="durationLabel"></small>
<input id="durationInput" type="number" min="1" max="300" step="1" value="10">
</div>
<button type="button" id="pumpBtn" class="primary" data-t="startPump" disabled></button>
<small id="pumpNote"></small>
</div>
<div class="fan row">
<h3><i><svg viewBox="0 0 24 24"><path d="M14 12a2 2 0 1 1-4 0 2 2 0 1 1 4 0M11 10C4-1 22 0 16 7l-3 3M14 12c13-1 4 14 1 6l-2-4M11 14C5 25-3 10 5 11l5 1"/></svg></i><span data-t="fan"></span></h3>
<span id="fanState" class="status">—</span>
<button type="button" id="fanBtn" data-t="startFan" disabled></button>
</div>
<div id="feedback" role="status" hidden></div>
</section>
</div>
</main>
<dialog id="confirmDialog">
<h2 data-t="confirmTitle"></h2>
<p id="confirmBody"></p>
<div class="row">
<button type="button" id="confirmCancel" data-t="cancel"></button>
<button type="button" id="confirmOk" class="primary" data-t="confirm"></button>
</div>
</dialog>
<script>
(()=>{
const $=id=>document.getElementById(id);
const T={
monitoring:["Giám sát","Monitoring"],
controls:["Điều khiển","Controls"],
outTemp:["Nhiệt độ ngoài","Outdoor temp"],
outHum:["Độ ẩm ngoài","Outdoor humidity"],
light:["Ánh sáng","Illuminance"],
tank:["Mực nước bồn","Tank water level"],
soil1:["Ẩm đất · Vùng 1","Soil · Zone 1"],
demoSoil:["Ẩm đất mô phỏng","Demo soil"],
demoTag:["Mô phỏng","Demo · Simulated"],
demoOutNote:["Ngõ ra vẫn là tải thật","Outputs remain live"],
liveOutputs:["Ngõ ra: Tải thật","Live outputs"],
mode:["Chế độ","Mode"],
manual:["Thủ công","Manual"],
auto:["Tự động","Auto"],
pump:["Máy bơm","Water pump"],
fan:["Quạt","Fan"],
custom:["Tùy chỉnh","Custom"],
startPump:["Bật bơm","Start pump"],
stopPump:["Dừng bơm","Stop pump"],
startFan:["Bật quạt","Start fan"],
stopFan:["Tắt quạt","Stop fan"],
running:["Đang chạy","Running"],
off:["Đang tắt","Off"],
noSignal:["Mất tín hiệu","No signal"],
avail:["Đủ nước","Water available"],
refill:["Cần cấp nước","Refill needed"],
lowWater:["Không đủ nước","Low water"],
dist:["Khoảng cách","Distance"],
inAir:["Ngoài không khí","In air"],
outRange:["Ngoài dải","Out of range"],
valid:["Hợp lệ","Valid"],
modbus:["Lỗi Modbus","Modbus errors"],
mqttOn:["MQTT Kết nối","MQTT Online"],
mqttOff:["MQTT Mất kết nối","MQTT Offline"],
mqttDis:["MQTT Đã tắt","MQTT Disabled"],
demoBadge:["Chế độ Demo","Demo mode"],
uptime:["Hoạt động","Uptime"],
updated:["Cập nhật","Updated"],
remain:["Còn lại","Remaining"],
secUnit:["giây","s"],
demoLimit:["Giới hạn demo: 1–10 giây","Demo limit: 1–10 s"],
durRange:["Thời gian (1–{max} giây)","Duration (1–{max} s)"],
waterLock:["Bơm bị khóa do thiếu nước hoặc mẫu đo không hợp lệ.","Pump locked: water is low or reading is invalid."],
confirmTitle:["Xác nhận điều khiển","Confirm control"],
confirmAuto:["Bật thiết bị sẽ chuyển Node A sang Thủ công. Tiếp tục?","Starting this output switches Node A to Manual. Continue?"],
confirmMode:["Đổi chế độ sẽ tắt cả bơm và quạt. Tiếp tục?","Changing mode stops both pump and fan. Continue?"],
cancel:["Hủy","Cancel"],
confirm:["Xác nhận","Confirm"],
queued:["Đã gửi lệnh, đang chờ thiết bị…","Command queued, waiting for device…"],
confirmed:["Đã xác nhận trạng thái thiết bị.","Device state confirmed."],
unconfirmed:["Thiết bị chưa đổi trạng thái.","Device state did not change."],
connLost:["Không thể kết nối Node A.","Cannot reach Node A."],
authErr:["Xác thực thất bại hoặc bị giới hạn tốc độ.","Authentication failed or rate limited."],
err_unauthorized:["Sai thông tin đăng nhập.","Unauthorized."],
err_rate_limited:["Thử lại sau ít giây (quá nhiều lần sai).","Too many failed attempts. Wait 30 s."],
err_origin:["Yêu cầu bị từ chối do kiểm tra nguồn gốc.","Request blocked by origin check."],
err_invalid:["Tham số lệnh không hợp lệ.","Invalid command parameters."],
err_duration_limit:["Thời gian bơm vượt giới hạn cho phép.","Pump duration exceeds limit."],
err_pump_running:["Máy bơm đang chạy.","Pump is already running."],
err_water_lock:["Bơm bị khóa do thiếu nước hoặc mất tín hiệu nước.","Pump locked by water safety interlock."],
err_queue_full:["Hàng đợi lệnh đang đầy, thử lại.","Command queue is full."],
err_fail:["Không thể gửi lệnh.","Request failed."]
};
let lang=localStorage.gh_lang==="en"?"en":"vi";
let theme=localStorage.gh_theme||"";
const darkMQ=matchMedia("(prefers-color-scheme:dark)");
const t=(k,v)=>(T[k]?.[lang==="en"?1:0]??k).replace("{max}",v??"");
const fmt=(n,d=1)=>Number.isFinite(n)?n.toLocaleString(lang==="vi"?"vi-VN":"en-US",{minimumFractionDigits:d,maximumFractionDigits:d}):"—";
let lastState=null,lastPollDate=null,selectedSec=10,customMode=false,inFlight=false,pollBusy=false,pollAgain=false,pollTimer=null,pumpEndPerf=0,pendingConfirm=null,pendingCmd=null;
function setVal(id,num,unit,digits=1){
const el=$(id);
if(Number.isFinite(num)){el.innerHTML=`${fmt(num,digits)}<span class="unit">${unit}</span>`;}
else{el.textContent="—";}
}

const meter=$("waterMeter");
for(let i=0;i<20;i++)meter.appendChild(document.createElement("span"));

function applyTheme(){
const dark=theme==="dark"||(theme===""&&darkMQ.matches);
document.documentElement.dataset.theme=dark?"dark":"light";
$("themeBtn").innerHTML=`<i><svg viewBox="0 0 24 24"><path d="${dark?"M20 14A9 9 0 0 1 10 3a9 9 0 1 0 10 11Z":"M17 12a5 5 0 1 1-10 0 5 5 0 0 1 10 0M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1.5 1.5m11 11L19 19M5 19l1.5-1.5m11-11L19 5"}"/></svg></i>`;
}
function applyLang(){
document.documentElement.lang=lang;
$("langVi").setAttribute("aria-pressed",lang==="vi");
$("langEn").setAttribute("aria-pressed",lang==="en");
document.querySelectorAll("[data-t]").forEach(el=>el.textContent=t(el.dataset.t));
if(lastState)render(lastState);
}
$("langVi").onclick=()=>{localStorage.gh_lang=lang="vi";applyLang();};
$("langEn").onclick=()=>{localStorage.gh_lang=lang="en";applyLang();};
$("themeBtn").onclick=()=>{
const dark=document.documentElement.dataset.theme==="dark";
localStorage.gh_theme=theme=dark?"light":"dark";
applyTheme();
};
darkMQ.onchange=()=>{if(!theme)applyTheme();};

function fmtUptime(s){
if(!Number.isFinite(s))return"—";
const d=Math.floor(s/86400),h=Math.floor((s%86400)/3600),m=Math.floor((s%3600)/60),sec=Math.floor(s%60);
const p=n=>String(n).padStart(2,"0");
return(d>0?d+"d ":"")+`${p(h)}:${p(m)}:${p(sec)}`;
}
function showFeedback(msg,kind){
const fb=$("feedback");
fb.textContent=msg;
fb.classList.toggle("err",kind==="err");
fb.classList.toggle("wait",kind==="wait");
fb.hidden=false;
}
function checkPending(s){
if(!pendingCmd)return;
const m=pendingCmd.method,p=pendingCmd.params;
const matched=(m==="setPump"&&s.pump===(p.on?1:0)&&(!p.on||s.mode==="manual"))||(m==="setFan"&&s.fan===(p.on?1:0)&&(!p.on||s.mode==="manual"))||(m==="setMode"&&s.mode===p.mode);
if(matched){pendingCmd=null;showFeedback(t("confirmed"),"ok");render(s);}
else if(performance.now()>pendingCmd.expiresAt){pendingCmd=null;showFeedback(t("unconfirmed"),"wait");render(s);}
}
function updatePumpRemain(){
if(!lastState||!lastState.pump){$("pumpRemain").textContent="";return;}
const sec=Math.max(0,Math.ceil((pumpEndPerf-performance.now())/1000));
$("pumpRemain").textContent=`${t("remain")} ${sec} ${t("secUnit")}`;
}
function syncDurationUI(maxS,running){
const inp=$("durationInput");
inp.max=String(maxS);
$("durationLabel").textContent=t("durRange",maxS);
if(selectedSec>maxS)selectedSec=maxS;
if(Number(inp.value)>maxS)inp.value=String(maxS);
document.querySelectorAll("#durations [data-sec]").forEach(b=>{
const v=Number(b.dataset.sec);
b.disabled=running||v>maxS;
b.setAttribute("aria-pressed",!customMode&&v===selectedSec);
});
$("btnCustom").disabled=running;
$("btnCustom").setAttribute("aria-pressed",customMode);
$("customRow").hidden=!customMode;
inp.disabled=running;
}
function render(s){
lastState=s;
pumpEndPerf=s.pump?performance.now()+(s.pump_remaining_ms||0):0;
$("wifiBadge").textContent=s.wifi_connected&&Number.isFinite(s.rssi)?`Wi-Fi ${s.rssi} dBm`:"Wi-Fi —";
$("ipBadge").textContent=s.ip?`IP ${s.ip}`:"IP —";
const mb=$("mqttBadge");
if(!s.mqtt_configured){mb.className="status";mb.textContent=t("mqttDis");}
else if(s.mqtt_connected){mb.className="status good";mb.textContent=t("mqttOn");}
else{mb.className="status bad";mb.textContent=t("mqttOff");}
$("uptimeBadge").textContent=`${t("uptime")} ${fmtUptime(s.uptime_s)}`;
$("demoBadge").hidden=!s.demo_mode;
$("demoBadge").textContent=t("demoBadge");

const hasT=Number.isFinite(s.zone3_temperature);
setVal("tempVal",s.zone3_temperature,"°C",1);
$("tempSub").textContent=hasT?"SHT40":t("noSignal");
const hasH=Number.isFinite(s.zone3_humidity);
setVal("humVal",s.zone3_humidity,"%",1);
$("humSub").textContent=hasH?"SHT40":t("noSignal");
const hasL=Number.isFinite(s.light);
setVal("lightVal",s.light,"lx",0);
$("lightSub").textContent=hasL?"BH1750":t("noSignal");
$("pollState").textContent=lastPollDate?`${t("updated")} ${lastPollDate.toLocaleTimeString("en-GB")}`:"";

const wv=!!s.water_level_valid&&Number.isFinite(s.water_level_pct);
setVal("waterVal",wv?s.water_level_pct:NaN,"%",0);
const segs=wv?Math.max(0,Math.min(20,Math.round(s.water_level_pct/5))):0;
meter.className="meter"+(wv&&!s.tank_water_available?" crit":(wv&&s.tank_refill_needed?" low":""));
[...meter.children].forEach((el,i)=>el.classList.toggle("filled",i<segs));
const ws=$("waterStatus");
if(!wv){ws.className="status bad";ws.textContent=t("noSignal");}
else if(!s.tank_water_available){ws.className="status bad";ws.textContent=t("lowWater");}
else if(s.tank_refill_needed){ws.className="status caution";ws.textContent=t("refill");}
else{ws.className="status good";ws.textContent=t("avail");}
$("distanceVal").textContent=`${t("dist")} ${Number.isFinite(s.water_distance_cm)?fmt(s.water_distance_cm,1)+" cm":"—"}`;

setVal("soilVal",s.soil_valid?s.soil_moisture:NaN,"%",0);
const soilStatus=s.soil_in_air?t("inAir"):(s.soil_valid?t("valid"):(Number.isFinite(s.soil_raw)?t("outRange"):t("noSignal")));
const adcTxt=Number.isFinite(s.soil_raw)?`ADC ${s.soil_raw}`:"ADC —";
$("soilSub").textContent=`${soilStatus} · ${adcTxt}`;
$("demoSoilBox").hidden=!s.demo_mode;
if(s.demo_mode){
setVal("demoSoilVal",s.demo_soil_pct>=0?s.demo_soil_pct:NaN,"%",0);
}
$("modbusVal").textContent=`${t("modbus")}: ${s.modbus_errors??0}`;

const busy=inFlight||!!pendingCmd;
const isAuto=s.mode==="auto";
$("btnAuto").setAttribute("aria-pressed",isAuto);
$("btnManual").setAttribute("aria-pressed",!isAuto);
$("btnAuto").disabled=busy;
$("btnManual").disabled=busy;

const pOn=s.pump===1;
$("pumpState").className="status"+(pOn?" good":"");
$("pumpState").textContent=pOn?t("running"):t("off");
updatePumpRemain();
const maxS=s.max_pump_s||300;
syncDurationUI(maxS,pOn||busy);
const pb=$("pumpBtn");
pb.className=pOn?"stop":"primary";
pb.textContent=pOn?t("stopPump"):t("startPump");
pb.disabled=pOn?inFlight:(busy||!s.tank_water_available);

const notes=[];
if(s.demo_mode)notes.push(t("demoLimit"));
if(!s.tank_water_available)notes.push(t("waterLock"));
$("pumpNote").textContent=notes.join(" · ");

const fOn=s.fan===1;
$("fanState").className="status"+(fOn?" good":"");
$("fanState").textContent=fOn?t("running"):t("off");
const fb=$("fanBtn");
fb.className=fOn?"stop":"";
fb.textContent=fOn?t("stopFan"):t("startFan");
fb.disabled=fOn?inFlight:busy;
}

document.querySelectorAll("#durations [data-sec]").forEach(btn=>{
btn.onclick=()=>{
customMode=false;
selectedSec=Number(btn.dataset.sec);
$("durationInput").value=String(selectedSec);
if(lastState)syncDurationUI(lastState.max_pump_s||300,lastState.pump===1);
};
});
$("btnCustom").onclick=()=>{
customMode=true;
if(lastState)syncDurationUI(lastState.max_pump_s||300,lastState.pump===1);
$("durationInput").focus();
};

function schedulePoll(ms){
clearTimeout(pollTimer);
pollTimer=setTimeout(pollState,ms);
}
async function pollState(){
if(pollBusy){pollAgain=true;return;}
pollBusy=true;
try{
const r=await fetch("/api/state",{cache:"no-store"});
if(r.status===401||r.status===429){
$("connNotice").textContent=t("authErr");
$("connNotice").hidden=false;
}else if(!r.ok){
$("connNotice").textContent=t("connLost");
$("connNotice").hidden=false;
}else{
const data=await r.json();
lastPollDate=new Date();
$("connNotice").hidden=true;
render(data);
checkPending(data);
}
}catch{
$("connNotice").textContent=t("connLost");
$("connNotice").hidden=false;
}finally{
pollBusy=false;
const next=pollAgain?120:2000;
pollAgain=false;
schedulePoll(next);
}
}

async function sendCommand(payload,confirmed){
if(inFlight)return;
inFlight=true;
if(lastState)render(lastState);
try{
const headers={"Content-Type":"application/json","X-Requested-With":"gh-node-a"};
if(confirmed)headers["X-Confirm-Action"]="yes";
const r=await fetch("/api/commands",{method:"POST",headers,body:JSON.stringify(payload)});
const data=await r.json().catch(()=>({}));
if(r.status===409&&(data.error==="confirm_auto"||data.error==="confirm_mode")){
inFlight=false;
if(lastState)render(lastState);
askConfirm(data.error==="confirm_auto"?t("confirmAuto"):t("confirmMode"),()=>sendCommand(payload,true));
return;
}
if(r.ok){
pendingCmd={method:payload.method,params:payload.params,expiresAt:performance.now()+5000};
showFeedback(t("queued"),"wait");
schedulePoll(120);
}else{
showFeedback(t("err_"+(data.error||"fail")),"err");
}
}catch{
showFeedback(t("connLost"),"err");
}finally{
inFlight=false;
if(lastState)render(lastState);
}
}

function askConfirm(msg,onOk){
pendingConfirm=onOk;
$("confirmBody").textContent=msg;
$("confirmDialog").showModal();
}
$("confirmCancel").onclick=()=>{pendingConfirm=null;$("confirmDialog").close();};
$("confirmDialog").oncancel=()=>{pendingConfirm=null;};
$("confirmOk").onclick=()=>{
const fn=pendingConfirm;
pendingConfirm=null;
$("confirmDialog").close();
if(fn)fn();
};

function requestWithConfirm(payload,needsConfirm,msg){
if(needsConfirm){askConfirm(msg,()=>sendCommand(payload,true));return;}
sendCommand(payload,false);
}

$("btnManual").onclick=()=>{
if(!lastState||lastState.mode==="manual")return;
const active=lastState.pump===1||lastState.fan===1;
requestWithConfirm({method:"setMode",params:{mode:"manual"}},active,t("confirmMode"));
};
$("btnAuto").onclick=()=>{
if(!lastState||lastState.mode==="auto")return;
const active=lastState.pump===1||lastState.fan===1;
requestWithConfirm({method:"setMode",params:{mode:"auto"}},active,t("confirmMode"));
};
$("pumpBtn").onclick=()=>{
if(!lastState)return;
if(lastState.pump===1){
pendingCmd=null;
sendCommand({method:"setPump",params:{on:false}},false);
return;
}
const maxS=lastState.max_pump_s||300;
const raw=$("durationInput").value.trim();
const sec=customMode?(/^\d+$/.test(raw)?Number(raw):NaN):selectedSec;
if(!Number.isInteger(sec)||sec<1||sec>maxS){
showFeedback(t("err_duration_limit"),"err");
return;
}
requestWithConfirm({method:"setPump",params:{on:true,duration_s:sec}},lastState.mode==="auto",t("confirmAuto"));
};
$("fanBtn").onclick=()=>{
if(!lastState)return;
if(lastState.fan===1){
pendingCmd=null;
sendCommand({method:"setFan",params:{on:false}},false);
return;
}
requestWithConfirm({method:"setFan",params:{on:true}},lastState.mode==="auto",t("confirmAuto"));
};

applyTheme();
applyLang();
setInterval(updatePumpRemain,500);
pollState();
})();
</script>
</body>
</html>
)HTML";
