
#pragma once

// ============================================================
// HTML, CSS Y JAVASCRIPT COMPARTIDOS
// ============================================================

static const char PAGE_HEAD[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<style>
:root{--bg:#0b1220;--card:#111b2f;--line:#22304a;--blue:#38bdf8;--text:#f1f5f9;--muted:#8b9bb4}
*{box-sizing:border-box;margin:0}
[hidden]{display:none!important}
body{max-width:600px;margin:auto;padding:20px 16px 40px;font:15px/1.4 system-ui,-apple-system,"Segoe UI",sans-serif;background:var(--bg);color:var(--text)}
h1{font-size:20px;margin:8px 0 18px}
h2{display:flex;justify-content:space-between;align-items:center;margin-bottom:8px;color:var(--blue);font-size:15px}
a{color:var(--blue);text-decoration:none}
small,.note{color:var(--muted)}
.note{margin:8px 0}
.err{color:#f87171}
#updated{text-align:center}
section,form{padding:16px 18px;margin-bottom:14px;background:var(--card);border:1px solid var(--line);border-radius:14px}
p{display:flex;justify-content:space-between;gap:16px;padding:9px 0;border-bottom:1px solid var(--line)}
p:last-child{border:0}
b{text-align:right;overflow-wrap:anywhere}
.badge{padding:3px 10px;border-radius:99px;background:#243349;color:var(--muted);font-size:12px}
.ok{background:#22c55e2e;color:#4ade80}
.off{background:#ef44442e;color:#f87171}
button,.btn{display:block;width:100%;margin-top:12px;padding:11px 16px;border:0;border-radius:10px;background:#0284c7;color:white;font:inherit;font-weight:600;text-align:center;cursor:pointer}
button:disabled{opacity:.5}
.danger{background:#dc2626}
h2 button{width:auto;margin:0;padding:5px 12px;font-size:13px}
input:not([type=checkbox]){width:100%;padding:11px 12px;border:1px solid var(--line);border-radius:10px;background:#0d1627;color:var(--text);font:inherit}
label{display:block;margin-top:8px;color:var(--muted);font-size:13px}
#networks button{display:flex;justify-content:space-between;align-items:center;gap:12px;margin-top:8px;background:#0d1627;border:1px solid var(--line);text-align:left}
#networks .sel{border-color:var(--blue)}
</style>
<script>
const $=id=>document.getElementById(id);

async function api(url,options={}){
  const res=await fetch(url,{cache:'no-store',signal:AbortSignal.timeout(5000),...options});
  const data=await res.json().catch(()=>({}));
  if(!res.ok)throw Object.assign(new Error(data.error||'Error '+res.status),{http:true});
  return data;
}

const sleep=ms=>new Promise(r=>setTimeout(r,ms));

function signalLevel(rssi){
  return rssi>=-55?5:rssi>=-67?4:rssi>=-75?3:rssi>-90?2:1;
}

function signalText(rssi){
  return ['Débil','Regular','Buena','Muy buena','Excelente'][signalLevel(rssi)-1];
}

const signalColors=['#f87171','#fb923c','#facc15','#a3e635','#4ade80'];

function signalBars(container,rssi){
  const level=signalLevel(rssi);
  [...container.children].forEach((bar,i)=>{
    bar.style.background=i<level?signalColors[level-1]:'#263449';
  });
}
</script>
</head>
)rawliteral";

// ============================================================
// PANEL PRINCIPAL
// ============================================================

static const char INDEX_PAGE[] PROGMEM = R"rawliteral(
<title>ESP32 Network Manager</title>
</head>
<body>

<h1>ESP32 Network Manager</h1>

<section>
<h2>Punto de acceso</h2>
<p>SSID <b id="apssid"></b></p>
<p>IP <b id="apip"></b></p>
<p>MAC <b id="apmac"></b></p>
<p>Clientes <b><span id="clients"></span> / <span id="maxclients"></span></b></p>
<p>NAT <b><span class="badge" id="nat">--</span></b></p>
</section>

<section>
<h2>Router principal <span class="badge" id="sta">--</span></h2>

<div id="online" hidden>
<p>Red <b id="ssid"></b></p>
<p>IP <b id="ip"></b></p>
<p>Gateway <b id="gateway"></b></p>
<p>Canal <b id="channel"></b></p>

<div style="padding:10px 0">
<p style="border:0;padding:0 0 8px;align-items:center">Señal WiFi
<b style="display:flex;align-items:center;gap:8px"><small id="dbm"></small><span class="badge" id="signal"></span></b></p>
<div id="signalBar" style="display:flex;gap:4px;height:9px">
<span style="flex:1;background:#263449;border-radius:5px"></span>
<span style="flex:1;background:#263449;border-radius:5px"></span>
<span style="flex:1;background:#263449;border-radius:5px"></span>
<span style="flex:1;background:#263449;border-radius:5px"></span>
<span style="flex:1;background:#263449;border-radius:5px"></span>
</div>
</div>
</div>

<div class="note" id="offline" hidden>Sin conexión a un router.</div>
<button class="danger" id="disconnect" hidden>Desconectar</button>
<a class="btn" id="connect" href="/wifi" hidden>Conectar a una red</a>
</section>

<section>
<h2>Dispositivo ESP32</h2>
<p>Modelo <b id="model"></b></p>
<p>CPU <b><span id="cpu"></span> núcleos a <span id="freq"></span> MHz</b></p>
<p>RAM libre <b><span id="heap"></span> KB</b></p>
<p>Flash <b><span id="flash"></span> MB</b></p>
<p>Tiempo activo <b id="uptime"></b></p>
<p>MAC <b id="mac"></b></p>
</section>

<div class="note" id="updated"></div>

<script>
async function load(){
  try{
    const d=await api('/api/status');

    for(const key in d)
      if($(key))$(key).textContent=d[key];

    const online=d.sta==='CONECTADO';

    $('sta').className='badge '+(online?'ok':'off');
    $('nat').className='badge '+(d.nat==='ACTIVO'?'ok':'');

    const color=signalColors[signalLevel(d.rssi)-1];
    $('signal').textContent=signalText(d.rssi);
    $('signal').style.cssText='background:'+color+'2e;color:'+color;
    $('dbm').textContent=d.rssi+' dBm';
    signalBars($('signalBar'),d.rssi);

    $('online').hidden=$('disconnect').hidden=!online;
    $('offline').hidden=$('connect').hidden=online;

    $('updated').textContent='Actualizado a las '+new Date().toLocaleTimeString();
  }catch(e){
    $('updated').textContent='Sin comunicación con el ESP32';
  }
}

$('disconnect').onclick=async()=>{
  if(!confirm('¿Desconectar del router y olvidar la red?'))return;
  await api('/api/wifi/disconnect',{method:'POST'}).catch(()=>{});
  load();
};

load();
setInterval(load,3000);
</script>

</body>
</html>
)rawliteral";

// ============================================================
// CONFIGURACIÓN WIFI
// ============================================================

static const char WIFI_PAGE[] PROGMEM = R"rawliteral(
<title>Conectar a WiFi · ESP32</title>
</head>
<body>

<a href="/">← Volver</a>
<h1>Conectar a WiFi</h1>

<section>
<h2>Redes disponibles <button id="scan">Buscar</button></h2>
<div class="note" id="info"></div>
<div id="networks"></div>
</section>

<form id="connectForm" hidden>
<h2 id="chosen"></h2>

<div id="pw">
<input type="password" id="password" placeholder="Contraseña (8 a 63 caracteres)" maxlength="63" autocomplete="new-password">
<label><input type="checkbox" id="show"> Mostrar contraseña</label>
</div>

<div class="note" id="msg"></div>
<button id="btnConnect">Conectar</button>
</form>

<script>
let selected=null,busy=false;

function say(text,error=false){
  $('msg').textContent=text;
  $('msg').className='note'+(error?' err':'');
}

// Elimina redes duplicadas y ordena por señal.
function showNetworks(list){
  const best=new Map();

  for(const n of list){
    const old=best.get(n.ssid);
    if(n.ssid&&(!old||n.rssi>old.rssi))best.set(n.ssid,n);
  }

  const networks=[...best.values()].sort((a,b)=>b.rssi-a.rssi);

  $('info').textContent=networks.length?
    networks.length+' redes encontradas':'No se encontraron redes.';

  $('networks').replaceChildren();

  for(const n of networks){
    const button=document.createElement('button');
    const name=document.createElement('span');
    const details=document.createElement('small');

    name.textContent=n.ssid+(n.encryption?' 🔒':'');
    details.style.cssText='display:flex;align-items:center;gap:8px';
    details.textContent=n.rssi+' dBm';

    for(let i=0;i<5;i++){
      const bar=document.createElement('span');
      bar.style.cssText='width:5px;height:12px;border-radius:3px;background:'+
        (i<signalLevel(n.rssi)?signalColors[signalLevel(n.rssi)-1]:'#263449');
      details.append(bar);
    }

    button.append(name,details);
    button.onclick=()=>selectNetwork(n,button);
    $('networks').append(button);
  }
}

function selectNetwork(n,button){
  if(busy)return;

  selected=n;

  document.querySelectorAll('#networks button').forEach(b=>
    b.classList.toggle('sel',b===button)
  );

  $('chosen').textContent=n.ssid;
  $('pw').hidden=!n.encryption;
  $('password').value='';
  $('password').type='password';
  $('show').checked=false;
  say('');
  $('connectForm').hidden=false;
}

// Escaneo de redes.
async function scan(){
  if(busy)return;

  busy=$('scan').disabled=true;
  $('connectForm').hidden=true;
  $('networks').replaceChildren();
  $('info').textContent='Buscando redes...';

  try{
    await api('/api/wifi/scan?start=1');

    for(let i=0;i<20;i++){
      await sleep(1000);
      const data=await api('/api/wifi/scan');

      if(data.status==='completed'){
        showNetworks(data.networks);
        return;
      }
    }

    $('info').textContent='Tiempo de espera agotado.';
  }catch(e){
    $('info').textContent='Error al buscar redes.';
  }finally{
    busy=$('scan').disabled=false;
  }
}

// Conexión al router.
async function connectTo(ssid,password){
  busy=$('btnConnect').disabled=true;
  say('Conectando a '+ssid+'...');

  try{
    await api('/api/wifi/connect',{
      method:'POST',
      headers:{'Content-Type':'application/json'},
      body:JSON.stringify({ssid,password})
    });
  }catch(e){
    if(e.http){
      busy=$('btnConnect').disabled=false;
      say(e.message,true);
      return;
    }
  }

  let reached=false;

  for(let i=0;i<17;i++){
    await sleep(1500);

    try{
      const status=await api('/api/status');
      reached=true;

      if(status.sta==='CONECTADO'&&status.ssid===ssid){
        location.href='/';
        return;
      }
    }catch(e){}
  }

  if(reached){
    await api('/api/wifi/disconnect',{method:'POST'}).catch(()=>{});
    say('No se pudo conectar. Verifica la contraseña.',true);
  }else{
    say('Se perdió la comunicación con el ESP32. Reconéctate a su red y revisa el panel.',true);
  }

  busy=$('btnConnect').disabled=false;
}

$('scan').onclick=scan;

$('show').onchange=()=>{
  $('password').type=$('show').checked?'text':'password';
};

$('connectForm').onsubmit=e=>{
  e.preventDefault();

  const password=selected.encryption?$ ('password').value:'';

  if(selected.encryption&&(password.length<8||password.length>63)){
    say('La contraseña debe tener entre 8 y 63 caracteres.',true);
    return;
  }

  connectTo(selected.ssid,password);
};

scan();
</script>

</body>
</html>
)rawliteral";
