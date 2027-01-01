// Custom configuration page (HTML + CSS + JS) served as a data: URI.
var cfg = require('./config');

var CSS = [
  ':root{--bg:#0f1115;--card:#1a1d24;--text:#eceff4;--muted:#8b93a1;--accent:#ff7a3d;--line:#2a2e38;}',
  'body.light{--bg:#f2f3f5;--card:#fff;--text:#1b1d22;--muted:#6b7280;--line:#e2e4e9;}',
  '*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}',
  'body{margin:0;padding:16px 16px 96px;background:var(--bg);color:var(--text);',
  'font:16px/1.4 -apple-system,Roboto,Helvetica,Arial,sans-serif}',
  'h1{font-size:28px;margin:8px 0 16px;letter-spacing:1px}',
  '.card{background:var(--card);border-radius:14px;padding:14px 16px;margin-bottom:14px;border:1px solid var(--line)}',
  '.card h2{margin:0 0 4px;font-size:13px;text-transform:uppercase;letter-spacing:1.2px;color:var(--accent)}',
  '.hint{color:var(--muted);font-size:13px;margin:2px 0 8px}',
  '.row{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:10px 0;border-top:1px solid var(--line)}',
  '.row:first-of-type{border-top:0}',
  '.row label{flex:1}',
  'input[type=number]{background:var(--bg);color:var(--text);border:1px solid var(--line);border-radius:8px;',
  'padding:8px 10px;font-size:16px;max-width:55%;width:120px;text-align:right}',
  'input[type=number]:disabled{opacity:.45;cursor:not-allowed}',
  'input[type=range]{flex:1;accent-color:var(--accent)}',
  '.val{min-width:28px;text-align:right;color:var(--muted)}',
  '.sw{position:relative;width:48px;height:28px;flex:none}',
  '.sw input{opacity:0;width:100%;height:100%;margin:0;position:absolute;z-index:1}',
  '.sw i{position:absolute;inset:0;background:var(--line);border-radius:14px;transition:.15s}',
  '.sw i:after{content:"";position:absolute;width:22px;height:22px;left:3px;top:3px;background:#fff;border-radius:50%;transition:.15s}',
  '.sw input:checked+i{background:var(--accent)}',
  '.sw input:checked+i:after{transform:translateX(20px)}',
  '.qgrid{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:12px}',
  '.qcard{position:relative;display:flex;flex-direction:column;justify-content:space-between;min-height:92px;padding:12px;',
  'background:var(--bg);color:var(--text);border:1px solid var(--line);border-radius:10px;text-align:left;font:inherit;cursor:pointer}',
  '.qcard:active{opacity:.75}',
  '.qcard.tl{border-top-left-radius:20px;align-items:flex-start}',
  '.qcard.tr{border-top-right-radius:20px;align-items:flex-end;text-align:right}',
  '.qcard.bl{border-bottom-left-radius:20px;flex-direction:column-reverse;align-items:flex-start}',
  '.qcard.br{border-bottom-right-radius:20px;flex-direction:column-reverse;align-items:flex-end;text-align:right}',
  '.qcard .arc{width:32px;height:32px;flex:none}',
  '.qcard.tr .arc{transform:rotate(90deg)}',
  '.qcard.br .arc{transform:rotate(180deg)}',
  '.qcard.bl .arc{transform:rotate(270deg)}',
  '.qcard .qi{display:flex;flex-direction:column;gap:2px;max-width:100%}',
  '.qcard .qn{font-size:11px;text-transform:uppercase;letter-spacing:.8px;color:var(--muted)}',
  '.qcard .ql{font-size:14px;font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;max-width:100%}',
  '.bcard{display:flex;align-items:center;justify-content:space-between;width:100%;margin-top:10px;padding:12px 14px;',
  'background:var(--text);color:var(--bg);border:1px solid var(--text);border-radius:10px;text-align:left;font:inherit;cursor:pointer}',
  '.bcard:active{opacity:.75}',
  '.bcard .qn{font-size:11px;text-transform:uppercase;letter-spacing:.8px;opacity:.7}',
  '.bcard .ql{font-size:14px;font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;max-width:65%}',
  '.grid{display:flex;flex-wrap:wrap;gap:6px;margin-top:10px}',
  '.sheet .grid{padding:6px 12px 8px;margin-top:0}',
  '.sheet .row{padding:10px 12px;border-top:0}',
  '.c{width:30px;height:30px;border-radius:8px;border:2px solid transparent;box-shadow:inset 0 0 0 1px rgba(128,128,128,.4)}',
  '.c.on{border-color:var(--text);transform:scale(1.12)}',
  '.pick{display:flex;align-items:center;gap:6px;background:var(--bg);color:var(--text);border:1px solid var(--line);border-radius:8px;padding:8px 10px;font-size:16px;max-width:60%}',
  '.pick:after{content:"\\203A";transform:rotate(90deg);color:var(--muted);font-size:20px;line-height:1}',
  '.ov{position:fixed;inset:0;display:flex;align-items:center;justify-content:center;padding:16px;background:rgba(0,0,0,.55);opacity:0;pointer-events:none;transition:opacity .2s;z-index:10}',
  '.ov.open{opacity:1;pointer-events:auto}',
  '.sheet{width:100%;max-width:440px;max-height:85vh;display:flex;flex-direction:column;background:var(--card);',
  'border-radius:16px;border:1px solid var(--line);transform:scale(.96);transition:transform .2s ease;z-index:11;overflow:hidden}',
  '.ov.open .sheet{transform:scale(1)}',
  '.sheet .st{display:flex;align-items:center;justify-content:space-between;padding:12px 12px 10px 20px;font-weight:600;font-size:17px;flex:none;border-bottom:1px solid var(--line)}',
  '.sheet .x{width:36px;height:36px;border:0;border-radius:50%;background:var(--bg);color:var(--muted);font-size:16px;line-height:1}',
  '.sheet .x:active{opacity:.7}',
  '.sheet .sb{overflow-y:auto;overscroll-behavior:contain;-webkit-overflow-scrolling:touch;padding:0 8px 16px;flex:1}',
  '.sheet .sf{padding:12px 16px;border-top:1px solid var(--line);background:var(--card);flex:none}',
  '.sheet .sf button{width:100%;padding:13px;border:0;border-radius:12px;background:var(--accent);color:#fff;font-size:16px;font-weight:600;cursor:pointer}',
  '.sheet .sf button:active{opacity:.8}',
  '.sec{padding:16px 12px 6px;font-size:12px;text-transform:uppercase;letter-spacing:1.2px;color:var(--accent)}',
  '.sec-row{display:flex;align-items:center;justify-content:space-between;padding:16px 12px 6px}',
  '.sec-row .sec{padding:0}',
  '.sec-btn{border:1px solid var(--line);background:var(--bg);color:var(--accent);border-radius:999px;padding:4px 10px;font-size:12px;font-weight:600;cursor:pointer}',
  '.sec-btn:active{opacity:.7}',
  '.sec-sub{padding:0 12px 6px;font-size:12px;color:var(--muted)}',
  '.opt{display:flex;justify-content:space-between;align-items:center;padding:13px 12px;border-radius:10px}',
  '.opt:active{background:var(--bg)}',
  '.opt .ot{display:flex;flex-direction:column;gap:2px}',
  '.opt small{color:var(--muted);font-size:12px}',
  '.opt small.why{color:#e5534b}',
  '.opt.off{opacity:.6}',
  '.opt.off span{text-decoration:none}',
  '.opt.on{color:var(--accent);font-weight:600}',
  '.opt.on:after{content:"\\2713"}',
  '.pills{display:flex;flex-wrap:wrap;gap:8px;padding:6px 12px 10px}',
  '.pill{display:inline-flex;align-items:center;gap:6px;padding:6px 8px 6px 12px;border-radius:999px;background:var(--accent);color:#fff;font-size:13px;font-weight:600;max-width:100%}',
  '.pill span{white-space:nowrap;overflow:hidden;text-overflow:ellipsis}',
  '.pill button{border:0;background:rgba(0,0,0,.22);color:#fff;width:20px;height:20px;border-radius:50%;font-size:12px;line-height:1;padding:0;cursor:pointer;flex:none}',
  '.pill button:active{opacity:.7}',
  '.pills-empty{padding:4px 12px 8px;color:var(--muted);font-size:13px}',
  'body.lock{overflow:hidden}',
  '.bar{position:fixed;left:0;right:0;bottom:0;padding:12px 16px;background:var(--bg);border-top:1px solid var(--line)}',
  '.bar button{width:100%;padding:14px;border:0;border-radius:12px;background:var(--accent);color:#fff;font-size:17px;font-weight:600}',
  '.bar button:active{opacity:.8}'
].join('\n');

var SCRIPT = [
  'var D=window.__DATA__,S=D.settings,$=function(i){return document.getElementById(i)};',
  'function apply(){document.body.className=S.DarkTheme?"":"light"}',
  'function toggle(k){var e=$(k);e.checked=!!S[k];e.onchange=function(){S[k]=e.checked;apply()}}',
  'D.toggles.forEach(toggle);',
  'function label(secs,v){if(v===-1)return "Unset";var l="";secs.forEach(function(s){s.options.forEach(function(o){if(o.value===v)l=o.label})});return l||String(v)}',
  'var ov=$("ov"),sb=$("sheetBody"),sf=$("sheetFooter"),onConfirm=null;',
  'function closeSheet(){ov.className="ov";document.body.classList.remove("lock");onConfirm=null}',
  'function makeSecHeader(s,onRefresh){if(!s.title)return;',
  ' if(s.id==="complications"&&onRefresh){var row=document.createElement("div");row.className="sec-row";',
  '  var h=document.createElement("div");h.className="sec";h.textContent=s.title;row.appendChild(h);',
  '  var b=document.createElement("button");b.type="button";b.className="sec-btn";b.textContent="\\u21bb Refresh";b.onclick=onRefresh;row.appendChild(b);',
  '  sb.appendChild(row);return}',
  ' var h=document.createElement("div");h.className="sec";h.textContent=s.title;sb.appendChild(h)}',
  'function refreshComplications(reopenId,commitDraft){if(commitDraft)commitDraft();',
  ' document.location="pebblejs://close#"+encodeURIComponent(JSON.stringify({__refresh:true,__reopen:reopenId,settings:S}))}',
  'function renderSections(secs,state,key,useStatus,onPick,onRefresh){',
  ' var rows=[];secs.forEach(function(s){makeSecHeader(s,onRefresh);',
  '  if(s.subtitle){var sub=document.createElement("div");sub.className="sec-sub";sub.textContent=s.subtitle;sb.appendChild(sub)}',
  '  s.options.forEach(function(o){if(o.hidden)return;var st=(useStatus&&D.status[o.value])||{},off=st.enabled===false;',
  '   var r=document.createElement("div");r.className="opt"+(state[key]===o.value?" on":"")+(off?" off":"");',
  '   var t=document.createElement("div");t.className="ot";var l=document.createElement("span");l.textContent=o.label;t.appendChild(l);',
  '   if(st.detail){var d=document.createElement("small");d.textContent=st.detail;t.appendChild(d)}',
  '   if(off&&st.reason){var w=document.createElement("small");w.className="why";w.textContent=st.reason;t.appendChild(w)}',
  '   r.appendChild(t);if(off)r.setAttribute("aria-disabled","true");',
  '   r.onclick=function(){if(off)return;var prev=state[key];state[key]=o.value;',
  '    rows.forEach(function(it){it.el.className="opt"+(state[key]===it.val?" on":"")+(it.off?" off":"")});',
  '    onPick(o,prev)};',
  '   rows.push({el:r,val:o.value,off:off});sb.appendChild(r)})})}',
  'function showSheet(title,showFooter){$("sheetTitle").textContent=title;sf.style.display=showFooter?"block":"none";sb.scrollTop=0;document.body.classList.add("lock");ov.className="ov open"}',
  'function openSheet(title,key,pickId,secs,useStatus){sb.innerHTML="";onConfirm=null;',
  ' renderSections(secs,S,key,useStatus,function(o){$(pickId).textContent=o.label;closeSheet()});showSheet(title,false)}',
  'function norm(s){return String(s||"").toLowerCase().replace(/[_\\-]+/g," ").trim()}',
  'function matchComplication(desc){var cb=D.complicationBounds||{};var nd=norm(desc);if(!nd)return null;',
  ' var best=null,bestLen=0;var keys=Object.keys(cb);',
  ' for(var i=0;i<keys.length;i++){var k=keys[i],nk=norm(k);if(!nk)continue;',
  '  if(nd===nk)return cb[k];',
  '  if(nd.indexOf(nk)!==-1&&nk.length>bestLen){best=cb[k];bestLen=nk.length}}',
  ' if(best)return best;',
  ' var words=nd.split(/[^a-z0-9]+/);',
  ' for(var i=0;i<keys.length;i++){var k=keys[i],nk=norm(k);',
  '  for(var j=0;j<words.length;j++){if(words[j]&&nk.indexOf(words[j])!==-1&&words[j].length>bestLen){best=cb[k];bestLen=words[j].length}}}',
  ' return best}',
  'function boundCfg(opt){var n=Number(opt);',
  ' if(n>=12&&n<=16){var st=D.status[n]||{};return matchComplication(st.detail)||{min:0,max:100,editable:false}}',
  ' return D.bounds[String(opt)]||{min:0,max:100,editable:false}}',
  'function makeBoundRow(labelText,onChange){var row=document.createElement("div");row.className="row";',
  ' var lb=document.createElement("label");lb.textContent=labelText;',
  ' var inp=document.createElement("input");inp.type="number";inp.inputMode="numeric";',
  ' inp.oninput=function(){var v=parseInt(inp.value,10);if(!isNaN(v))onChange(v)};',
  ' row.appendChild(lb);row.appendChild(inp);sb.appendChild(row);return inp}',
  'function openIndicatorSheet(ind){sb.innerHTML="";var q=ind.id,okey=q+"_Option",minKey=q+"_Min",maxKey=q+"_Max",ckey=q+"_Colour";',
  ' var draft={};draft[okey]=S[okey];draft[minKey]=S[minKey];draft[maxKey]=S[maxKey];if(ind.hasColor)draft[ckey]=S[ckey];',
  ' if(ind.hasColor){var ch=document.createElement("div");ch.className="sec";ch.textContent="Colour";sb.appendChild(ch);',
  '  var g=document.createElement("div");g.className="grid";',
  '  function syncGrid(){var cur=String(draft[ckey]).toLowerCase();Array.prototype.forEach.call(g.children,function(b){b.className="c"+(b.dataset.c.toLowerCase()===cur?" on":"")})}',
  '  D.palette.forEach(function(c){var b=document.createElement("div");b.className="c";b.style.background="#"+c;b.dataset.c=c;',
  '   b.onclick=function(){draft[ckey]=c;syncGrid()};g.appendChild(b)});',
  '  syncGrid();sb.appendChild(g)}',
  ' var bh=document.createElement("div");bh.className="sec";bh.textContent="Bounds";sb.appendChild(bh);',
  ' var minInp=makeBoundRow("Minimum",function(v){draft[minKey]=v});',
  ' var maxInp=makeBoundRow("Maximum",function(v){draft[maxKey]=v});',
  ' function syncBounds(){var b=boundCfg(draft[okey]);',
  '  if(draft[minKey]===undefined||!b.editable)draft[minKey]=b.min;',
  '  if(draft[maxKey]===undefined||!b.editable)draft[maxKey]=b.max;',
  '  minInp.value=draft[minKey];maxInp.value=draft[maxKey];',
  '  minInp.disabled=!b.editable;maxInp.disabled=!b.editable}',
  ' syncBounds();',
  ' var secs=ind.allowUnset?[{title:"Display",options:[{label:"Unset",value:-1}]}].concat(D.sections):D.sections;',
  ' renderSections(secs,draft,okey,true,function(o,prev){if(o.value!==prev){var b=boundCfg(o.value);draft[minKey]=b.min;draft[maxKey]=b.max}syncBounds()},function(){refreshComplications(q,function(){S[okey]=draft[okey];S[minKey]=draft[minKey];S[maxKey]=draft[maxKey];if(ind.hasColor)S[ckey]=draft[ckey]})});',
  ' onConfirm=function(){S[okey]=draft[okey];S[minKey]=draft[minKey];S[maxKey]=draft[maxKey];if(ind.hasColor)S[ckey]=draft[ckey];paint();closeSheet()};',
  ' showSheet(ind.label,true)}',
  'var MAX_BOTTOM=4;',
  'function openBottomSheet(ind){sb.innerHTML="";var draft=Array.isArray(S.Bottom_Options)?S.Bottom_Options.slice(0,MAX_BOTTOM):[];',
  ' var selHead=document.createElement("div");selHead.className="sec";sb.appendChild(selHead);',
  ' var pillsWrap=document.createElement("div");sb.appendChild(pillsWrap);',
  ' var rows=[];',
  ' function syncBottomUI(){selHead.textContent="Selected ("+draft.length+" / "+MAX_BOTTOM+")";pillsWrap.innerHTML="";',
  '  if(!draft.length){pillsWrap.className="pills-empty";pillsWrap.textContent="No indicators selected (bottom banner hidden)"}',
  '  else{pillsWrap.className="pills";draft.forEach(function(val,idx){var p=document.createElement("span");p.className="pill";',
  '   var tx=document.createElement("span");tx.textContent=label(D.sections,val);p.appendChild(tx);',
  '   var rm=document.createElement("button");rm.type="button";rm.textContent="\\u2715";rm.setAttribute("aria-label","Remove");',
  '   rm.onclick=function(){draft.splice(idx,1);syncBottomUI()};p.appendChild(rm);pillsWrap.appendChild(p)})}',
  '  var full=draft.length>=MAX_BOTTOM;',
  '  rows.forEach(function(it){var on=draft.indexOf(it.val)!==-1,off=it.off||(full&&!on);',
  '   it.el.className="opt"+(on?" on":"")+(off?" off":"");',
  '   if(off)it.el.setAttribute("aria-disabled","true");else it.el.removeAttribute("aria-disabled")})}',
  ' D.sections.forEach(function(s){makeSecHeader(s,function(){refreshComplications(ind.id,function(){S.Bottom_Options=draft.slice();S.Bottom_Option=draft.length?draft[0]:-1})});',
  '  if(s.subtitle){var sub=document.createElement("div");sub.className="sec-sub";sub.textContent=s.subtitle;sb.appendChild(sub)}',
  '  s.options.forEach(function(o){if(o.hidden)return;var st=(D.status&&D.status[o.value])||{},off=st.enabled===false;',
  '   var r=document.createElement("div");var t=document.createElement("div");t.className="ot";',
  '   var l=document.createElement("span");l.textContent=o.label;t.appendChild(l);',
  '   if(st.detail){var d=document.createElement("small");d.textContent=st.detail;t.appendChild(d)}',
  '   if(off&&st.reason){var w=document.createElement("small");w.className="why";w.textContent=st.reason;t.appendChild(w)}',
  '   r.appendChild(t);',
  '   r.onclick=function(){if(off)return;var idx=draft.indexOf(o.value);',
  '    if(idx!==-1){draft.splice(idx,1)}else if(draft.length<MAX_BOTTOM){draft.push(o.value)}else{return}',
  '    syncBottomUI()};',
  '   rows.push({el:r,val:o.value,off:off});sb.appendChild(r)})});',
  ' syncBottomUI();',
  ' onConfirm=function(){S.Bottom_Options=draft.slice();S.Bottom_Option=draft.length?draft[0]:-1;paint();closeSheet()};',
  ' showSheet(ind.label,true)}',
  '$("sheetConfirm").onclick=function(){if(onConfirm)onConfirm()};',
  '$("sheetClose").onclick=closeSheet;',
  'ov.onclick=function(e){if(e.target===ov)closeSheet()};',
  'document.addEventListener("keydown",function(e){if(e.key==="Escape")closeSheet()});',
  'if(!Array.isArray(S.Bottom_Options)){var bo=parseInt(S.Bottom_Option,10);S.Bottom_Options=(!isNaN(bo)&&bo>=0)?[bo]:[]}',
  'D.indicators.forEach(function(ind){if(ind.hasColor){var key=ind.id+"_Option";S[key]=parseInt(S[key],10);if(isNaN(S[key]))S[key]=0}',
  ' $(ind.id+"_card").onclick=function(){if(!ind.hasColor)openBottomSheet(ind);else openIndicatorSheet(ind)}});',
  'S.WeatherUpdateInterval=parseInt(S.WeatherUpdateInterval,10);$("WeatherUpdateInterval_pick").textContent=label(D.intervalSections,S.WeatherUpdateInterval);$("WeatherUpdateInterval_pick").onclick=function(){openSheet("Update interval","WeatherUpdateInterval","WeatherUpdateInterval_pick",D.intervalSections,false)};',
  'var w=$("IndicatorWidth"),wv=$("IndicatorWidthVal");w.value=S.IndicatorWidth;wv.textContent=w.value;',
  'w.oninput=function(){S.IndicatorWidth=parseInt(w.value,10);wv.textContent=w.value;paint()};',
  'function paint(){var sw=String(Math.max(2,Math.min(8,Math.round((parseInt(S.IndicatorWidth,10)||5)*0.6))));',
  ' D.indicators.forEach(function(ind){if(!ind.hasColor){var opts=S.Bottom_Options||[];$(ind.id+"_val").textContent=opts.length?opts.map(function(v){return label(D.sections,v)}).join(" \\u00b7 "):"Unset";return}',
  '  $(ind.id+"_val").textContent=label(D.sections,S[ind.id+"_Option"]);',
  '  var arc=$(ind.id+"_arc");arc.setAttribute("stroke","#"+S[ind.id+"_Colour"]);arc.setAttribute("stroke-width",sw)})}',
  'paint();apply();',
  'if(D.reopen){D.indicators.forEach(function(ind){if(ind.id===D.reopen){if(!ind.hasColor)openBottomSheet(ind);else openIndicatorSheet(ind)}})}',
  '$("save").onclick=function(){document.location="pebblejs://close#"+encodeURIComponent(JSON.stringify(S))};'
].join('\n');

function esc(s) {
  return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;');
}

var TOGGLES = [
  ['DarkTheme', 'Dark Theme'],
  ['QuietTimeIndicator', 'Show quiet-time indicator (right)'],
  ['DisconnectIndicator', 'Show disconnection indicator (left)'],
  ['OutlinedArcs', 'Outlined arc borders'],
  ['ShowIndicatorText', 'Show indicator text'],
  ['AnimateIndicators', 'Animate indicators'],
  ['STANDALONE_BATTERY_INDICATOR', 'Battery line'],
  ['DOT_BATTERY_INDICATOR', 'Battery dots'],
  ['WeatherUseCelsius', 'Use Celsius']
];
function toggleRow(id) {
  var label = TOGGLES.filter(function(t) { return t[0] === id; })[0][1];
  return `
    <div class="row">
      <label for="${id}">${label}</label>
      <span class="sw"><input type="checkbox" id="${id}"><i></i></span>
    </div>`;
}

function build(settings, pluginStatus, reopenId) {
  var palette = [];
  if (cfg.isColorWatch) {
    cfg.colorLayout.forEach(function(r) { r.forEach(function(c) { if (c) palette.push(c); }); });
  } else {
    palette = ['000000', 'FFFFFF'];
  }

  var arcIndicators = cfg.indicators.filter(function(ind) { return ind.hasColor; });
  var bottomInd = cfg.indicators.filter(function(ind) { return !ind.hasColor; })[0];

  var quadHtml = `
    <div class="qgrid">
      ${arcIndicators.map(function(ind) {
        return `
      <button type="button" class="qcard ${ind.cardClass}" id="${ind.id}_card">
        <svg class="arc" viewBox="0 0 36 36" aria-hidden="true">
          <path d="M6 30A24 24 0 0 1 30 6" fill="none" stroke="var(--line)" stroke-width="5" stroke-linecap="round"/>
          <path id="${ind.id}_arc" d="M6 30A24 24 0 0 1 30 6" fill="none" stroke-width="5" stroke-linecap="round"/>
        </svg>
        <div class="qi">
          <span class="qn">${ind.label}</span>
          <span class="ql" id="${ind.id}_val"></span>
        </div>
      </button>`;
      }).join('')}
    </div>
    <button type="button" class="bcard" id="${bottomInd.id}_card">
      <span class="qn">${bottomInd.label}</span>
      <span class="ql" id="${bottomInd.id}_val"></span>
    </button>`;

  var data = {
    settings: settings,
    reopen: reopenId || null,
    toggles: TOGGLES.map(function(t) { return t[0]; }),
    indicators: cfg.indicators,
    palette: palette,
    status: pluginStatus || {},
    bounds: cfg.indicatorBounds,
    complicationBounds: cfg.complicationBounds,
    sections: cfg.indicatorSections,
    intervalSections: [
      { options: [{ label: '15 minutes', value: 15 }, { label: '30 minutes', value: 30 }, { label: '60 minutes', value: 60 }] }
    ]
  };
  var json = JSON.stringify(data).replace(/</g, '\\u003c');

  var body = `
  <h1>ARCs</h1>
  <div class="card">
    <h2>Theme</h2>
    ${toggleRow('DarkTheme')}
  </div>
  <div class="card">
    <h2>Indicators</h2>
    ${toggleRow('OutlinedArcs')}
    ${toggleRow('AnimateIndicators')}
    ${toggleRow('ShowIndicatorText')}
    <div class="row">
      <label for="IndicatorWidth">Indicator Width</label>
      <input type="range" id="IndicatorWidth" min="1" max="20" step="1">
      <span class="val" id="IndicatorWidthVal"></span>
    </div>
    ${quadHtml}
  </div>
  <div class="card">
    <h2>Watch Battery Indicator</h2>
    ${toggleRow('STANDALONE_BATTERY_INDICATOR')}
    <div class="hint">
      Draw a line under the date which shows the watch battery percentage
    </div>
    ${toggleRow('DOT_BATTERY_INDICATOR')}
    <div class="hint">
      Use the dots at the bottom of the watchface to display the battery percentage<br>
      - ${cfg.batteryDots.map(esc).join('<br>\n      - ')}
    </div>
  </div>
  <div class="card">
    <h2>Statuses</h2>
    <div class="hint">Show status indicators on the watchface edges</div>
    ${toggleRow('QuietTimeIndicator')}
    ${toggleRow('DisconnectIndicator')}
  </div>
  <div class="card">
    <h2>Weather (Codes)</h2>
    <div class="hint">
      ${cfg.abbreviations.map(esc).join('<br>\n      ')}
    </div>
  </div>
  <div class="card">
    <h2>Weather (Legacy)</h2>
    <div class="hint">Get weather but not from pebble plugins. Uses GPS to fetch current weather from Open-Meteo. Select "Temperature" or "Weather" in the Weather section in an indicator to display this weather data.</div>
    <div class="row">
      <label>Update interval</label>
      <button type="button" class="pick" id="WeatherUpdateInterval_pick"></button>
    </div>
    ${toggleRow('WeatherUseCelsius')}
  </div>
  <div class="ov" id="ov">
    <div class="sheet" role="dialog" aria-modal="true" aria-labelledby="sheetTitle">
      <div class="st">
        <span id="sheetTitle"></span>
        <button type="button" class="x" id="sheetClose" aria-label="Close">\u2715</button>
      </div>
      <div class="sb" id="sheetBody"></div>
      <div class="sf" id="sheetFooter"><button type="button" id="sheetConfirm">Confirm</button></div>
    </div>
  </div>
  <div class="bar">
    <button id="save">Save</button>
  </div>`;

  return `<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
  <title>ARCs</title>
  <style>${CSS}</style>
</head>
<body>
${body}
  <script>window.__DATA__=${json};${SCRIPT}</script>
</body>
</html>`;
}

module.exports = { build: build };
