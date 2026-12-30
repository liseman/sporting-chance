static const char formHTML[] PROGMEM=R"WEB(<!doctype html><meta name=viewport content="width=device-width,initial-scale=1"><meta charset=utf-8>
<style>body{max-width:460px;margin:6vh auto;background:#0b172a;color:white;font:17px system-ui;padding:20px}input,select,button,textarea{box-sizing:border-box;width:100%;padding:14px;margin:6px 0 16px;border:0;border-radius:12px;font:inherit}button{background:#36dfce;font-weight:bold}small{color:#b4c7d4}</style>
<h2>Sporting Chance</h2>
<form method=post action=/wind>
Frame PIN<input name=pin required inputmode=numeric maxlength=8>
<select name=source id=source><option value=1>Más Viento / Ventana View</option><option value=2>iKitesurf Pro</option></select>
<select name=day id=day></select>
<div id=hourly hidden><small>iKitesurf hourly wind in knots. Use one local day, consecutive hours, no gusts. Leave blank for a single forecast.</small>
<p>First hour (0–23)</p><input type=number name=start min=0 max=23 value=0 required>
<textarea id=hours name=hours placeholder="12 14 15 18 20 19"></textarea></div>
<div id=single><small>Paste one forecast here. Only the number you confirm goes to your frame.</small>
<textarea id=raw placeholder="La Ventana today 16–20 kt"></textarea>
<div id=help></div>Wind in knots<input name=knots id=wind type=number step=0.1 min=0 max=120 required></div>
<button>Confirm forecast</button><button name=remove value=1 formnovalidate>Clear selected manual forecast</button></form>
<script>
function mode(){
 const get=id=>document.getElementById(id);
 const kite=get("source").value==="2";
 get("hourly").hidden=!kite;
 const use=kite && !!get("hours").value.trim();
 get("single").hidden=use;
 get("wind").disabled=use;
}
for(const id of ["source","hours"])document.getElementById(id).oninput=mode;
mode();
// Shared parser for the offline phone form and Google Apps Script.
function parseWind(text){
  const out=[];
  for (let line of text.split(/[\n;!?]+/)){
    line=line.replace(/[–—−]/g,"-").replace(/\s+/g," ");
    if(/\b(gusts?|rachas?|gusting|threshold|trigger|alert if|at least|exceed|less than|greater than)\b/i.test(line))continue;
    const re=/(?:^|[^\d.:<>-])(\d{1,3}(?:\.\d+)?)(?:\s*(?:-|to|a)\s*(\d{1,3}(?:\.\d+)?))?\s*(knots?|kts?|kn|nudos?|mph|km\/h|kph|m\/s)\b/gi;
    for(const m of line.matchAll(re)){
      const a=Number(m[1]),b=Number(m[2]||a),u=m[3].toLowerCase();
      const factor=u==="mph"?0.868976:u==="m/s"?1.943844:u==="kph"||u==="km/h"?1/1.852:1;
      if(b>=a&&b*factor<=120)out.push(Math.round((a+b)*5*factor)/10);
    }
  }
  return [...new Set(out)];
}
function emailRow(source,text,received,now){
  if(received>now+60||now-received>18*3600)return null;
  if(!/\b(la ventana|el sargento|baja joe'?s|ventana windsports)\b/i.test(text))return null;
  if(source===2&&!/forecast|pron[oó]stico/i.test(text))return null;
  if(/\b(yesterday|ayer|observed|current wind|gusting|last week|hace \d+ horas)\b/i.test(text))return null;
  const values=parseWind(text);
  if(values.length!==1)return null;
  const day=Math.floor((received-25200)/86400);
  // Only explicit relative dates. Reject ambiguous multi-day or undated alerts.
  const today=/\b(today|hoy)\b/i.test(text),tomorrow=/\b(tomorrow|mañana)\b/i.test(text);
  if(today===tomorrow || /esta mañana|por la mañana|day after tomorrow|pasado mañana/i.test(text))return null;
  return {source,day:day+Number(tomorrow),knots:values[0],issued:received};
}
function ventanaSection(text){
  const blocks=text.replace(/\[\s*https?:\/\/[^\]]+\]/gi,"").replace(/\r/g,"").split(/\n\s*\n/);
  const section=blocks.find(b=>/^\s*m[aá]s viento\b/i.test(b));
  if(!section||section.length>2400||/hurricane|hurac[aá]n|tropical storm|cyclone|advisory|upper.level|aloft|example|background winds|last night/i.test(section))return "";
  if(!/\b(la ventana|el sargento)\b/i.test(section))return "";
  return section;
}

for(let i=0;i<7;i++)document.querySelector('#day').add(new Option(i?new Date(Date.now()+86400000*i).toLocaleDateString('en-US',{timeZone:'America/Mazatlan',weekday:'long',month:'short',day:'numeric'}):'Today',i));
document.querySelector('#raw').oninput=function(){
const v=parseWind(this.value);
document.querySelector('#wind').value=v.length===1?v[0]:"";
document.querySelector('#help').textContent=v.length===1?'Check day and speed before saving.':'Choose a single forecast speed and type it below.';
}
</script>
)WEB";
