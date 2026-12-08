/**
 * Embedded mobile web UI (PROGMEM). English + Arabic with RTL toggle.
 */
#pragma once

#include <Arduino.h>
#include <pgmspace.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en" dir="ltr">
<head>
<meta charset="utf-8"/>
<meta name="viewport" content="width=device-width,initial-scale=1"/>
<title>PillPal</title>
<style>
:root{--bg:#0f1c17;--card:#173028;--ink:#e8f5ef;--muted:#9bb5a8;--accent:#3ecf8e;--warn:#f0b429;--danger:#ef6b6b;--line:#2a463a;--radius:14px;font-family:"Segoe UI",Tahoma,"Noto Sans Arabic",sans-serif}
*{box-sizing:border-box}
body{margin:0;background:radial-gradient(1200px 600px at 10% -10%,#1d3a2e 0%,var(--bg) 55%);color:var(--ink);min-height:100vh}
header{display:flex;justify-content:space-between;align-items:center;padding:1rem 1.1rem;border-bottom:1px solid var(--line);position:sticky;top:0;backdrop-filter:blur(8px);background:rgba(15,28,23,.85)}
h1{margin:0;font-size:1.25rem;letter-spacing:.02em}
h1 span{color:var(--accent)}
main{padding:1rem;max-width:720px;margin:0 auto;display:grid;gap:1rem}
.card{background:linear-gradient(180deg,rgba(255,255,255,.03),transparent),var(--card);border:1px solid var(--line);border-radius:var(--radius);padding:1rem}
h2{margin:0 0 .75rem;font-size:1rem;color:var(--muted);font-weight:600}
.row{display:flex;gap:.5rem;flex-wrap:wrap;align-items:center}
label{display:grid;gap:.25rem;font-size:.85rem;color:var(--muted);flex:1;min-width:110px}
input,select,button{font:inherit}
input,select{background:#0c1713;border:1px solid var(--line);color:var(--ink);border-radius:10px;padding:.55rem .65rem;width:100%}
button{border:0;border-radius:999px;padding:.55rem .9rem;background:var(--accent);color:#062116;font-weight:700;cursor:pointer}
button.secondary{background:transparent;color:var(--ink);border:1px solid var(--line)}
button.danger{background:var(--danger);color:#1a0505}
button:disabled{opacity:.5}
.dose{display:grid;gap:.6rem;padding:.75rem 0;border-top:1px solid var(--line)}
.dose:first-child{border-top:0;padding-top:0}
.status{display:flex;gap:.75rem;flex-wrap:wrap}
.pill{padding:.35rem .7rem;border-radius:999px;background:#0c1713;border:1px solid var(--line);font-size:.85rem}
.pill.ok{border-color:var(--accent);color:var(--accent)}
.pill.warn{border-color:var(--warn);color:var(--warn)}
table{width:100%;border-collapse:collapse;font-size:.9rem}
th,td{text-align:start;padding:.45rem .25rem;border-bottom:1px solid var(--line)}
.muted{color:var(--muted);font-size:.85rem}
.toast{position:fixed;inset-inline:1rem;bottom:1rem;background:#10261d;border:1px solid var(--accent);padding:.75rem 1rem;border-radius:12px;display:none}
[dir=rtl] body{font-family:"Noto Naskh Arabic","Segoe UI",Tahoma,sans-serif}
</style>
</head>
<body>
<header>
  <h1>Pill<span>Pal</span></h1>
  <div class="row">
    <button type="button" class="secondary" id="langBtn" onclick="toggleLang()">العربية</button>
  </div>
</header>
<main>
  <section class="card">
    <h2 data-i18n="status">Status</h2>
    <div class="status" id="statusRow"></div>
    <p class="muted" id="disclaimer" data-i18n="disclaimer">PillPal is not a medical device. Always follow your clinician's advice.</p>
  </section>
  <section class="card">
    <h2 data-i18n="schedule">Dose schedule (max 8)</h2>
    <div id="doses"></div>
    <div class="row" style="margin-top:.75rem">
      <button type="button" id="addBtn" onclick="addDose()" data-i18n="add">Add dose</button>
      <button type="button" class="secondary" onclick="saveSchedule()" data-i18n="save">Save schedule</button>
    </div>
  </section>
  <section class="card">
    <h2 data-i18n="timezone">Timezone</h2>
    <div class="row">
      <label><span data-i18n="tzName">Name</span><input id="tzName" placeholder="Africa/Cairo"/></label>
      <label style="flex:2"><span data-i18n="tzPosix">POSIX TZ</span><input id="tzPosix" placeholder="EET-2EEST,M4.5.5/0,M10.5.4/24"/></label>
    </div>
    <div class="row" style="margin-top:.75rem">
      <button type="button" class="secondary" onclick="saveTimezone()" data-i18n="saveTz">Save timezone</button>
    </div>
  </section>
  <section class="card">
    <h2 data-i18n="logs">Recent log</h2>
    <div class="row" style="margin-bottom:.5rem">
      <button type="button" class="secondary" onclick="loadLogs()" data-i18n="refresh">Refresh</button>
      <a class="muted" href="/api/logs" target="_blank" rel="noopener" data-i18n="export">Export JSON</a>
    </div>
    <table>
      <thead><tr><th data-i18n="colTime">Event time</th><th data-i18n="colSched">Scheduled</th><th data-i18n="colName">Medicine</th><th data-i18n="colKind">Event</th></tr></thead>
      <tbody id="logBody"></tbody>
    </table>
  </section>
</main>
<div class="toast" id="toast"></div>
<script>
const I18N={
 en:{status:"Status",schedule:"Dose schedule (max 8)",add:"Add dose",save:"Save schedule",timezone:"Timezone",tzName:"Name",tzPosix:"POSIX TZ",saveTz:"Save timezone",logs:"Recent log",refresh:"Refresh",export:"Export JSON",colTime:"Event time",colSched:"Scheduled",colName:"Medicine",colKind:"Event",disclaimer:"PillPal is not a medical device. Always follow your clinician's advice.",namePh:"Medicine name",enabled:"On",remove:"Remove",saved:"Saved",err:"Request failed",langBtn:"العربية",hh:"HH",mm:"MM",ntp:"NTP",wifi:"Wi-Fi",alarm:"Alarm",ntpOk:"OK",ntpWait:"not synced",wifiOff:"offline",taken:"taken",missed:"missed",snoozed:"snoozed",ringing:"ringing",idle:"idle",alarmSnoozed:"snoozed"},
 ar:{status:"الحالة",schedule:"جدول الجرعات (حد أقصى 8)",add:"إضافة جرعة",save:"حفظ الجدول",timezone:"المنطقة الزمنية",tzName:"الاسم",tzPosix:"POSIX TZ",saveTz:"حفظ المنطقة الزمنية",logs:"السجل",refresh:"تحديث",export:"تصدير JSON",colTime:"وقت الحدث",colSched:"المجدول",colName:"الدواء",colKind:"الحدث",disclaimer:"PillPal ليس جهازًا طبيًا. اتبع دائمًا إرشادات طبيبك.",namePh:"اسم الدواء",enabled:"مفعّل",remove:"حذف",saved:"تم الحفظ",err:"فشل الطلب",langBtn:"English",hh:"ساعة",mm:"دقيقة",ntp:"NTP",wifi:"واي فاي",alarm:"المنبّه",ntpOk:"متزامن",ntpWait:"غير متزامن",wifiOff:"غير متصل",taken:"تم التناول",missed:"فائت",snoozed:"تأجيل",ringing:"يرن",idle:"خامل",alarmSnoozed:"مؤجل"}
};
let lang="en", schedule=[];
function t(k){return (I18N[lang]||I18N.en)[k]||k}
function esc(s){return String(s==null?"":s).replace(/&/g,"&amp;").replace(/</g,"&lt;").replace(/>/g,"&gt;").replace(/"/g,"&quot;").replace(/'/g,"&#39;")}
function applyI18n(){
 document.documentElement.lang=lang;
 document.documentElement.dir=lang==="ar"?"rtl":"ltr";
 document.querySelectorAll("[data-i18n]").forEach(el=>{el.textContent=t(el.getAttribute("data-i18n"))});
 const b=document.getElementById("langBtn"); if(b) b.textContent=t("langBtn");
 renderDoses();
}
function toggleLang(){lang=lang==="en"?"ar":"en"; localStorage.setItem("pillpal_lang",lang); applyI18n(); fetch("/api/settings",{method:"PUT",headers:{"Content-Type":"application/json"},body:JSON.stringify({language:lang})}).catch(()=>{});}
function toast(msg){const el=document.getElementById("toast"); el.textContent=msg; el.style.display="block"; setTimeout(()=>el.style.display="none",2200)}
async function api(path, opts){const r=await fetch(path,opts); if(!r.ok) throw new Error("bad"); return r.json()}
function kindLabel(k){return t(k)||k}
function alarmLabel(s){if(s==="ringing")return t("ringing"); if(s==="snoozed")return t("alarmSnoozed"); return t("idle")}
function renderStatus(s){
 const row=document.getElementById("statusRow");
 row.textContent="";
 function pill(cls,text){const sp=document.createElement("span"); sp.className="pill"+(cls?(" "+cls):""); sp.textContent=text; row.appendChild(sp)}
 const synced=!!s.timeSynced;
 pill(synced?"ok":"warn", t("ntp")+": "+(synced?t("ntpOk"):t("ntpWait")));
 pill("", t("wifi")+": "+(s.ip&&s.ip!=="0.0.0.0"?s.ip:t("wifiOff")));
 pill("", t("alarm")+": "+alarmLabel(s.alarmState||"idle"));
 pill("", s.localTime||"--:--");
 pill("", "v"+(s.version||"?"));
}
function renderDoses(){
 const root=document.getElementById("doses");
 root.textContent="";
 schedule.forEach((d,i)=>{
  const div=document.createElement("div");
  div.className="dose";
  const row=document.createElement("div");
  row.className="row";

  const labEn=document.createElement("label"); labEn.style.flex="0";
  const sEn=document.createElement("span"); sEn.textContent=t("enabled");
  const cEn=document.createElement("input"); cEn.type="checkbox"; cEn.checked=!!d.enabled;
  cEn.onchange=()=>{schedule[i].enabled=cEn.checked};
  labEn.appendChild(sEn); labEn.appendChild(cEn);

  const labH=document.createElement("label");
  const sH=document.createElement("span"); sH.textContent=t("hh");
  const iH=document.createElement("input"); iH.type="number"; iH.min="0"; iH.max="23"; iH.value=d.hour;
  iH.onchange=()=>{schedule[i].hour=+iH.value};
  labH.appendChild(sH); labH.appendChild(iH);

  const labM=document.createElement("label");
  const sM=document.createElement("span"); sM.textContent=t("mm");
  const iM=document.createElement("input"); iM.type="number"; iM.min="0"; iM.max="59"; iM.value=d.minute;
  iM.onchange=()=>{schedule[i].minute=+iM.value};
  labM.appendChild(sM); labM.appendChild(iM);

  const labN=document.createElement("label"); labN.style.flex="2";
  const sN=document.createElement("span"); sN.textContent=t("namePh");
  const iN=document.createElement("input"); iN.value=d.name||"";
  iN.onchange=()=>{schedule[i].name=iN.value};
  labN.appendChild(sN); labN.appendChild(iN);

  const rm=document.createElement("button"); rm.type="button"; rm.className="danger"; rm.textContent=t("remove");
  rm.onclick=()=>removeDose(i);

  row.appendChild(labEn); row.appendChild(labH); row.appendChild(labM); row.appendChild(labN); row.appendChild(rm);
  div.appendChild(row);
  root.appendChild(div);
 });
 const addBtn=document.getElementById("addBtn");
 if(addBtn) addBtn.disabled=schedule.length>=8;
}
function addDose(){if(schedule.length>=8)return; schedule.push({enabled:true,hour:8,minute:0,name:""}); renderDoses()}
function removeDose(i){schedule.splice(i,1); renderDoses()}
async function saveSchedule(){
 try{await api("/api/schedule",{method:"PUT",headers:{"Content-Type":"application/json"},body:JSON.stringify({doses:schedule})}); toast(t("saved"))}catch(e){toast(t("err"))}
}
async function saveTimezone(){
 const body={timezone:{name:document.getElementById("tzName").value,posix:document.getElementById("tzPosix").value}};
 try{await api("/api/settings",{method:"PUT",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)}); toast(t("saved")); refreshStatus()}catch(e){toast(t("err"))}
}
async function loadLogs(){
 try{
  const data=await api("/api/logs");
  const tb=document.getElementById("logBody"); tb.textContent="";
  (data.logs||[]).forEach(e=>{
   const tr=document.createElement("tr");
   const tdT=document.createElement("td"); tdT.textContent=e.eventTime||e.time||"";
   const tdS=document.createElement("td"); tdS.textContent=e.scheduled||"";
   const tdN=document.createElement("td"); tdN.textContent=e.name||"";
   const tdK=document.createElement("td"); tdK.textContent=kindLabel(e.kind||"");
   tr.appendChild(tdT); tr.appendChild(tdS); tr.appendChild(tdN); tr.appendChild(tdK);
   tb.appendChild(tr);
  });
 }catch(e){toast(t("err"))}
}
async function refreshStatus(){
 try{
  const s=await api("/api/status");
  renderStatus(s);
  if(s.timezone){document.getElementById("tzName").value=s.timezone.name||""; document.getElementById("tzPosix").value=s.timezone.posix||""}
  if(s.language){lang=s.language; applyI18n()}
 }catch(e){}
}
async function boot(){
 lang=localStorage.getItem("pillpal_lang")||"en";
 try{
  const s=await api("/api/schedule");
  // Only keep used slots so Add dose can reveal the next empty one.
  schedule=(s.doses||[]).filter(d=>d && (d.enabled || (d.name&&String(d.name).trim()) || d.hour!=null));
  // If API returned 8 empty placeholders, treat as empty list.
  if(schedule.length===8 && schedule.every(d=>!d.enabled && !(d.name&&String(d.name).trim()))) schedule=[];
 }catch(e){schedule=[]}
 applyI18n();
 await refreshStatus();
 await loadLogs();
 setInterval(refreshStatus,5000);
}
boot();
</script>
</body>
</html>
)HTML";
