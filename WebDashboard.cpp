#include "WebDashboard.h"
#include "NexusState.h"
#include "StorageManager.h"
#include "PersonalityManager.h"
#include "TimerManager.h"
#include "DisplayManager.h"
#include "FeedManager.h"
#include <ArduinoJson.h>

extern NexusState nexus;
extern PersonalityManager personality;
extern TimerManager timers;
extern StorageManager storage;
extern DisplayManager displayManager;
extern FeedManager feeds;
extern void handleRemoteGesture(uint8_t gestureCode);

static const char DASHBOARD_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>NEXUS V2 Control Studio</title>
<style>
  :root{--bg:#0b0f17;--card:#141b29;--yel:#facc15;--blu:#22d3ee;--txt:#f1f5f9;--mut:#94a3b8}
  *{box-sizing:border-box;font-family:system-ui,-apple-system,sans-serif}
  body{margin:0;background:var(--bg);color:var(--txt);padding:16px}
  .wrap{max-width:920px;margin:0 auto}
  header{display:flex;justify-content:space-between;align-items:center;padding:12px 16px;background:var(--card);border-radius:14px;border:1px solid #243047;margin-bottom:16px}
  .brand{display:flex;align-items:center;gap:10px;font-weight:800;font-size:20px;color:var(--yel)}
  .badges span[hidden]{display:none}
  .badges span{font-size:12px;padding:4px 10px;border-radius:99px;background:#1e293b;color:var(--blu);margin-left:6px}
  .grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:14px}
  .card{background:var(--card);border:1px solid #243047;border-radius:14px;padding:16px}
  h3{margin:0 0 12px;font-size:14px;letter-spacing:.06em;text-transform:uppercase;color:var(--yel)}
  .oled-box{background:#000;border:2px solid #334155;border-radius:10px;padding:8px;text-align:center;margin-bottom:10px}
  .oled-y{background:rgba(250,204,21,.15);color:var(--yel);font-family:monospace;font-size:13px;padding:4px;border-bottom:1px solid #334155}
  .oled-b{color:var(--blu);font-family:monospace;font-size:22px;padding:14px 4px;font-weight:700}
  .row{display:flex;flex-wrap:wrap;gap:8px;margin-top:8px}
  button{background:#1e293b;color:var(--txt);border:1px solid #334155;padding:9px 12px;border-radius:8px;cursor:pointer;font-weight:600;font-size:13px}
  button:hover{border-color:var(--blu)}
  button.yel{background:var(--yel);color:#090d16;border:none}
  button.blu{background:var(--blu);color:#090d16;border:none}
  input,select{width:100%;background:#0f172a;color:var(--txt);border:1px solid #334155;padding:9px 10px;border-radius:8px;margin-top:6px}
  .preset-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
  .stat{font-size:13px;color:var(--mut);line-height:1.6}
</style>
</head>
<body>
<div class="wrap">
  <header>
    <div class="brand">&#x2B21; NEXUS V2</div>
    <div class="badges"><span id="bWifi">Wi-Fi</span><span id="bBt">BT</span></div>
  </header>

  <div class="grid">
    <div class="card">
      <h3>Live OLED Mirror & Remote</h3>
      <div class="oled-box">
        <div class="oled-y" id="mTop">PANEL: STATUS</div>
        <div class="oled-b" id="mBot">-_-</div>
      </div>
      <div class="row">
        <button class="blu" onclick="api('/api/remote?g=0')">Single Tap</button>
        <button onclick="api('/api/remote?g=2')">Hold (Menu)</button>
        <button onclick="api('/api/panel?next=1')">Swap Panel</button>
      </div>
    </div>

    <div class="card">
      <h3>Instant Message & Push</h3>
      <input id="msgIn" maxlength="100" placeholder="Send scrolling message to OLED...">
      <div class="row">
        <button class="yel" onclick="sendMsg()">Push to OLED</button>
        <button onclick="quickMsg('BREAK TIME')">Break Time</button>
        <button onclick="quickMsg('FOCUS MODE')">Focus Mode</button>
        <button onclick="quickMsg('CALL ALERT')">Call Alert</button>
      </div>
    </div>

    <div class="card">
      <h3>Face Presets & Default Expr</h3>
      <div class="preset-grid">
        <button onclick="setPreset('NORMAL')">Normal</button>
        <button onclick="setPreset('CAT')">Cat</button>
        <button onclick="setPreset('TIGER')">Tiger</button>
        <button onclick="setPreset('PANDA')">Panda</button>
        <button class="yel" onclick="setPreset('TIME')">Time Only</button>
        <button onclick="setPreset('CUSTOM')">Custom</button>
      </div>
      <select id="defExpr">
        <option value="CALM">Default Expr: CALM</option>
        <option value="HAPPY">Default Expr: HAPPY</option>
        <option value="PLAYFUL">Default Expr: PLAYFUL</option>
        <option value="SLEEPY">Default Expr: SLEEPY</option>
        <option value="SURPRISED">Default Expr: SURPRISED</option>
        <option value="ANGRY">Default Expr: ANGRY</option>
        <option value="THINKING">Default Expr: THINKING</option>
      </select>
      <div class="row">
        <button class="blu" onclick="api('/api/expression?v='+defExpr.value)">Apply Default Expr</button>
      </div>
    </div>

    <div class="card">
      <h3>Custom Face (128x48 Blue Zone)</h3>
      <input id="faceFile" type="file" accept="image/*">
      <div class="row">
        <button class="blu" onclick="uploadFace()">Upload & Set Default</button>
        <button onclick="api('/api/default-face')">Restore Built-in</button>
      </div>
      <div class="stat" id="upMsg"></div>
      <canvas id="cv" width="128" height="48" style="display:none"></canvas>
    </div>

    <div class="card">
      <h3>Live Feeds & Focus Timer</h3>
      <div class="stat" id="feedInfo">Loading feeds...</div>
      <div class="row">
        <button onclick="api('/api/feeds/refresh')">Refresh APIs</button>
        <button class="yel" onclick="api('/api/pomodoro')">Pomodoro 25m</button>
        <button onclick="api('/api/pause')">Pause/Resume</button>
        <button onclick="api('/api/stop')">Stop</button>
      </div>
    </div>

    <div class="card">
      <h3>Hardware & Connectivity</h3>
      <label class="stat">Brightness: <span id="brVal">80</span>%</label>
      <input type="range" id="br" min="10" max="100" value="80" onchange="saveCfg()">
      <div class="row">
        <button onclick="toggleNight()">Toggle Night Mode</button>
        <button onclick="api('/api/factory-reset')">Factory Reset</button>
      </div>
      <form method="POST" action="/wifi" style="margin-top:10px">
        <input name="ssid" placeholder="Wi-Fi SSID" required>
        <input name="pass" type="password" placeholder="Wi-Fi Password">
        <button class="blu" style="width:100%;margin-top:8px">Save Wi-Fi</button>
      </form>
    </div>
  </div>
</div>

<script>
let nightState = false;
async function api(u){ await fetch(u); refresh(); }
function quickMsg(t){ document.getElementById('msgIn').value=t; sendMsg(); }
async function sendMsg(){
  const v = document.getElementById('msgIn').value.trim();
  if(!v) return;
  await fetch('/api/message?text=' + encodeURIComponent(v));
  refresh();
}
async function setPreset(p){
  const ex = document.getElementById('defExpr').value;
  await fetch('/api/preset?p=' + p + '&expr=' + ex);
  refresh();
}
async function saveCfg(){
  const b = document.getElementById('br').value;
  document.getElementById('brVal').textContent = b;
  await fetch('/api/settings?bright=' + b + '&night=' + (nightState?1:0));
}
async function toggleNight(){
  nightState = !nightState;
  await saveCfg();
  refresh();
}
async function uploadFace(){
  const f = document.getElementById('faceFile').files[0];
  const msg = document.getElementById('upMsg');
  if(!f){ msg.textContent='Select an image first'; return; }
  const img = new Image(), url = URL.createObjectURL(f);
  img.onload = async () => {
    const c = document.getElementById('cv'), ctx = c.getContext('2d');
    ctx.fillStyle = '#000'; ctx.fillRect(0,0,128,48);
    const sc = Math.min(128/img.width, 48/img.height);
    const w = img.width*sc, h = img.height*sc;
    ctx.drawImage(img, (128-w)/2, (48-h)/2, w, h);
    const d = ctx.getImageData(0,0,128,48).data;
    const bin = new Uint8Array(768);
    for(let y=0;y<48;y++){
      for(let x=0;x<128;x++){
        const i=(y*128+x)*4;
        const lum=(d[i]*299 + d[i+1]*587 + d[i+2]*114)/1000;
        if(lum>=128) bin[y*16 + (x>>3)] |= (0x80 >> (x&7));
      }
    }
    const fd = new FormData();
    fd.append('face', new Blob([bin],{type:'application/octet-stream'}), 'face48.bin');
    const r = await fetch('/api/face', {method:'POST', body:fd});
    msg.textContent = await r.text();
    URL.revokeObjectURL(url);
    refresh();
  };
  img.src = url;
}
async function refresh(){
  try{
    const r = await fetch('/api/status');
    const j = await r.json();
    const wifiBadge = document.getElementById('bWifi');
    const btBadge = document.getElementById('bBt');
    wifiBadge.hidden = !j.wifi;
    btBadge.hidden = !j.bt;
    wifiBadge.textContent = 'Wi-Fi: ' + j.ip;
    btBadge.textContent = 'Bluetooth';
    document.getElementById('mTop').textContent = j.msgActive ? ('MSG: ' + j.msg) : (j.weather + ' | ' + j.date + ' ' + j.clock);
    document.getElementById('mBot').textContent = (j.preset === 'TIME') ? (j.clock + ':' + j.sec) : (j.preset + ' (' + j.expr + ')');
    document.getElementById('feedInfo').textContent = j.btc + ' | ' + j.aqi + ' | Timer: ' + j.timer;
    nightState = j.night;
  }catch(e){}
}
setInterval(refresh, 2500);
refresh();
</script>
</body>
</html>)HTML";

void WebDashboard::begin(ConnectivityManager& c) {
  connectivity_ = &c;

  // Serve dashboard on both common entry URLs; prevent stale Android browser cache.
  auto sendDashboard = [this]() {
    server_.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    server_.sendHeader("Pragma", "no-cache");
    server_.sendHeader("Expires", "0");
    server_.sendHeader("Connection", "close");
    server_.send_P(200, PSTR("text/html; charset=utf-8"), DASHBOARD_HTML);
  };
  server_.on("/", HTTP_GET, sendDashboard);
  server_.on("/index.html", HTTP_GET, sendDashboard);
  server_.on("/favicon.ico", HTTP_GET, [this]() {
    server_.send(204, "image/x-icon", "");
  });
  server_.on("/health", HTTP_GET, [this]() {
    server_.send(200, "text/plain; charset=utf-8", "NEXUS DASHBOARD ONLINE");
  });

  server_.on("/api/status", HTTP_GET, [this]() {
    JsonDocument doc;
    doc["wifi"] = connectivity_->connected();
    doc["ip"] = connectivity_->ipAddress();
    doc["bt"] = nexus.bluetoothReady;
    doc["preset"] = PersonalityManager::presetName(nexus.activePreset);
    doc["expr"] = PersonalityManager::name(nexus.expression);
    doc["clock"] = nexus.clockText;
    doc["sec"] = nexus.secondsText;
    doc["date"] = nexus.dateText;
    doc["weather"] = nexus.weatherTemp + " " + nexus.weatherCond;
    doc["btc"] = nexus.btcPrice;
    doc["aqi"] = nexus.aqiValue;
    doc["timer"] = nexus.timerText;
    doc["msgActive"] = nexus.msgActive;
    doc["msg"] = nexus.msgText;
    doc["night"] = nexus.settings.nightMode;

    String json;
    serializeJson(doc, json);
    server_.send(200, "application/json", json);
  });

  server_.on("/api/preset", HTTP_GET, [this]() {
    String p = server_.arg("p");
    String ex = server_.arg("expr");
    if (personality.setPreset(nexus, p, ex)) {
      if (p.equalsIgnoreCase("NORMAL")) displayManager.useDefaultFace();
      storage.saveSession(nexus);
      server_.send(200, "text/plain", "Preset saved");
    } else {
      server_.send(400, "text/plain", "Invalid preset");
    }
  });

  server_.on("/api/expression", HTTP_GET, [this]() {
    String v = server_.arg("v");
    if (personality.setByName(nexus, v)) {
      storage.saveSession(nexus);
      server_.send(200, "text/plain", "Default expression saved");
    } else {
      server_.send(400, "text/plain", "Invalid expression");
    }
  });

  server_.on("/api/message", HTTP_GET, [this]() {
    String text = server_.arg("text");
    displayManager.triggerInstantMessage(nexus, text);
    server_.send(200, "text/plain", "Message pushed to OLED");
  });

  server_.on("/api/remote", HTTP_GET, [this]() {
    uint8_t g = (uint8_t)server_.arg("g").toInt();
    handleRemoteGesture(g);
    server_.send(200, "text/plain", "Gesture executed");
  });

  server_.on("/api/panel", HTTP_GET, [this]() {
    nexus.topPanel = static_cast<TopPanelId>((nexus.topPanel + 1) % TOP_PANEL_COUNT);
    nexus.lastPanelSwitchAt = millis();
    nexus.dirty = true;
    server_.send(200, "text/plain", "Panel swapped");
  });

  server_.on("/api/face", HTTP_POST, [this]() {
    server_.send(200, "text/plain", displayManager.hasCustomFace() ? "Custom 128x48 face set as default" : "Upload error");
  }, [this]() {
    HTTPUpload& up = server_.upload();
    static uint8_t buf[768];
    static size_t pos = 0;
    if (up.status == UPLOAD_FILE_START) pos = 0;
    else if (up.status == UPLOAD_FILE_WRITE) {
      if (pos + up.currentSize <= sizeof(buf)) {
        memcpy(buf + pos, up.buf, up.currentSize);
        pos += up.currentSize;
      }
    } else if (up.status == UPLOAD_FILE_END && pos == sizeof(buf)) {
      if (displayManager.saveCustomFace(buf, pos)) {
        nexus.activePreset = PRESET_CUSTOM;
        storage.saveSession(nexus);
        nexus.dirty = true;
      }
    }
  });

  server_.on("/api/default-face", HTTP_GET, [this]() {
    displayManager.useDefaultFace();
    personality.setPresetId(nexus, PRESET_NORMAL, EXPR_CALM);
    storage.saveSession(nexus);
    server_.send(200, "text/plain", "Default face restored");
  });

  server_.on("/api/feeds/refresh", HTTP_GET, [this]() {
    feeds.forceRefresh(nexus);
    server_.send(200, "text/plain", "Feeds updated");
  });

  server_.on("/api/settings", HTTP_GET, [this]() {
    if (server_.hasArg("bright")) nexus.settings.brightness = constrain(server_.arg("bright").toInt(), 10, 100);
    if (server_.hasArg("night")) nexus.settings.nightMode = (server_.arg("night").toInt() != 0);
    displayManager.applyHardwareSettings(nexus.settings);
    storage.saveSettings(nexus.settings);
    nexus.dirty = true;
    server_.send(200, "text/plain", "Settings saved");
  });

  server_.on("/api/factory-reset", HTTP_GET, [this]() {
    displayManager.useDefaultFace();
    storage.resetFactory(nexus);
    displayManager.applyHardwareSettings(nexus.settings);
    server_.send(200, "text/plain", "Factory reset complete");
  });

  server_.on("/api/pomodoro", HTTP_GET, [this]() { timers.startPomodoro(); nexus.dirty = true; server_.send(200, "text/plain", "Pomodoro started"); });
  server_.on("/api/pause", HTTP_GET, [this]() { timers.pauseResume(); nexus.dirty = true; server_.send(200, "text/plain", "Toggled"); });
  server_.on("/api/stop", HTTP_GET, [this]() { timers.stop(); nexus.dirty = true; server_.send(200, "text/plain", "Stopped"); });

  server_.on("/wifi", HTTP_POST, [this]() {
    String ssid = server_.arg("ssid"), pass = server_.arg("pass");
    if (ssid.isEmpty() || ssid.length() > 32) {
      server_.send(400, "text/plain", "Invalid SSID");
      return;
    }
    connectivity_->saveCredentials(ssid, pass);
    server_.send(200, "text/plain", "Wi-Fi saved; reconnecting...");
  });

  server_.onNotFound([this]() {
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(404, "text/plain; charset=utf-8",
                 "NEXUS: page not found. Open http://192.168.4.1/ or /index.html");
  });

  server_.begin();
}

void WebDashboard::update() { server_.handleClient(); }
