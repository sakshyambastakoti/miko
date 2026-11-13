#pragma once

#include <Arduino.h>

// Embedded single-page application for MIKO Studio
// Clean, self-contained, responsive, dark-mode cyberpunk pixel art theme.
// Works offline without internet/CDN in AP mode.

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>MIKO Studio</title>
<style>
:root {
  --bg-main: #0a0e14;
  --bg-card: #131920;
  --bg-hover: #1b2430;
  --accent: #00ff9d;
  --accent-glow: rgba(0, 255, 157, 0.35);
  --accent-cyan: #00e5ff;
  --accent-pink: #ff2a85;
  --text-main: #e6edf3;
  --text-dim: #8b949e;
  --border: #21262d;
  --pixel-off: #182029;
  --pixel-on: #00ff9d;
  --radius: 10px;
}
* { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, monospace; }
body { background: var(--bg-main); color: var(--text-main); min-height: 100vh; display: flex; flex-direction: column; overflow-x: hidden; }

/* Header */
header {
  background: var(--bg-card);
  border-bottom: 1px solid var(--border);
  padding: 12px 20px;
  display: flex;
  justify-content: space-between;
  align-items: center;
  position: sticky;
  top: 0;
  z-index: 100;
}
.brand { display: flex; align-items: center; gap: 10px; }
.logo-icon {
  width: 26px; height: 26px;
  background: var(--accent);
  box-shadow: 0 0 10px var(--accent-glow);
  border-radius: 4px;
  display: grid;
  grid-template-columns: repeat(2, 1fr);
  padding: 4px; gap: 2px;
}
.logo-icon div { background: #0a0e14; border-radius: 1px; }
.brand h1 { font-size: 1.25rem; font-weight: 800; letter-spacing: 2px; color: #fff; }
.brand span { color: var(--accent); }

.header-status { display: flex; align-items: center; gap: 12px; font-size: 0.8rem; }
.badge {
  display: inline-flex; align-items: center; gap: 6px;
  padding: 4px 10px; border-radius: 20px;
  background: #1b2430; border: 1px solid var(--border);
}
.dot { width: 8px; height: 8px; border-radius: 50%; background: #ff4757; }
.dot.online { background: var(--accent); box-shadow: 0 0 8px var(--accent); }

/* Navigation Tabs */
nav {
  display: flex; background: var(--bg-card);
  border-bottom: 1px solid var(--border);
  overflow-x: auto; scrollbar-width: none;
}
nav::-webkit-scrollbar { display: none; }
.nav-btn {
  padding: 14px 18px; border: none; background: none; color: var(--text-dim);
  font-size: 0.88rem; font-weight: 600; cursor: pointer; white-space: nowrap;
  border-bottom: 2px solid transparent; transition: all 0.2s;
}
.nav-btn:hover { color: var(--text-main); }
.nav-btn.active { color: var(--accent); border-bottom-color: var(--accent); }

/* Main Container */
main { flex: 1; max-width: 960px; width: 100%; margin: 0 auto; padding: 20px; }
.tab-content { display: none; }
.tab-content.active { display: block; animation: fadeIn 0.2s ease-in; }
@keyframes fadeIn { from { opacity: 0; transform: translateY(4px); } to { opacity: 1; transform: translateY(0); } }

/* Cards & Grid */
.card {
  background: var(--bg-card); border: 1px solid var(--border);
  border-radius: var(--radius); padding: 18px; margin-bottom: 18px;
}
.card h2 { font-size: 1.05rem; font-weight: 700; margin-bottom: 14px; display: flex; align-items: center; justify-content: space-between; }
.grid-2 { display: grid; grid-template-columns: repeat(auto-fit, minmax(280px, 1fr)); gap: 18px; }

/* 8x8 Matrix Canvas */
.matrix-container { display: flex; flex-direction: column; align-items: center; gap: 16px; margin: 10px 0; }
.matrix-grid {
  display: grid; grid-template-columns: repeat(8, 1fr);
  gap: 4px; padding: 12px; background: #000;
  border-radius: 12px; border: 2px solid #2d3748;
  box-shadow: 0 8px 24px rgba(0,0,0,0.6);
  touch-action: none; user-select: none;
}
.pixel {
  width: 34px; height: 34px; border-radius: 4px;
  background: var(--pixel-off); cursor: pointer; transition: background 0.08s;
  box-shadow: inset 0 0 2px rgba(255,255,255,0.05);
}
@media (max-width: 480px) {
  .pixel { width: 28px; height: 28px; gap: 3px; }
}
.pixel.on {
  background: var(--pixel-on);
  box-shadow: 0 0 10px var(--pixel-on), inset 0 0 4px #ffffff;
}

/* Toolbars & Controls */
.toolbar { display: flex; flex-wrap: wrap; gap: 8px; justify-content: center; }
.btn {
  background: var(--bg-hover); color: var(--text-main);
  border: 1px solid var(--border); padding: 8px 14px;
  border-radius: 6px; font-size: 0.85rem; font-weight: 600;
  cursor: pointer; transition: all 0.15s; display: inline-flex;
  align-items: center; gap: 6px;
}
.btn:hover { background: #283344; border-color: var(--accent); }
.btn-primary { background: var(--accent); color: #000; border: none; font-weight: 700; }
.btn-primary:hover { background: #05e58f; box-shadow: 0 0 12px var(--accent-glow); }
.btn-danger { background: #ff334b; color: #fff; border: none; }
.btn-danger:hover { background: #ff1a36; }

/* Sliders & Inputs */
.form-group { margin-bottom: 14px; }
.form-group label { display: block; font-size: 0.82rem; color: var(--text-dim); margin-bottom: 6px; }
.form-control {
  width: 100%; background: #0d1218; border: 1px solid var(--border);
  color: var(--text-main); padding: 9px 12px; border-radius: 6px; font-size: 0.9rem;
}
.form-control:focus { outline: none; border-color: var(--accent); }
.slider-group { display: flex; align-items: center; gap: 12px; }
.slider-group input[type="range"] { flex: 1; accent-color: var(--accent); }
.slider-val { width: 44px; text-align: right; font-weight: 600; color: var(--accent); }

/* Animation Timeline */
.timeline {
  display: flex; gap: 10px; overflow-x: auto; padding: 10px 4px;
  background: #090d12; border-radius: 8px; border: 1px solid var(--border);
  margin-bottom: 12px; min-height: 85px; align-items: center;
}
.frame-thumb {
  position: relative; border: 2px solid var(--border); border-radius: 6px;
  padding: 4px; cursor: pointer; background: #000; flex-shrink: 0;
  display: flex; flex-direction: column; align-items: center; gap: 2px;
}
.frame-thumb.active { border-color: var(--accent); box-shadow: 0 0 8px var(--accent-glow); }
.thumb-canvas { width: 40px; height: 40px; image-rendering: pixelated; }
.frame-num { font-size: 0.65rem; color: var(--text-dim); }

/* Library Cards */
.anim-grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(135px, 1fr)); gap: 12px; }
.anim-card {
  background: #0d1218; border: 1px solid var(--border); border-radius: 8px;
  padding: 12px; text-align: center; cursor: pointer; transition: all 0.15s;
}
.anim-card:hover { border-color: var(--accent); transform: translateY(-2px); }
.anim-card.active { border-color: var(--accent); background: rgba(0, 255, 157, 0.05); }
.anim-title { font-size: 0.8rem; font-weight: 600; margin-top: 8px; color: var(--text-main); }
.anim-cat { font-size: 0.7rem; color: var(--text-dim); }

/* Stats grid */
.stat-item {
  display: flex; justify-content: space-between; padding: 8px 0;
  border-bottom: 1px solid #1a222d; font-size: 0.85rem;
}
.stat-item:last-child { border-bottom: none; }
.stat-label { color: var(--text-dim); }
.stat-val { font-weight: 600; color: var(--accent-cyan); }

/* Progress bar */
.progress-bar {
  width: 100%; height: 12px; background: #0d1218; border-radius: 6px;
  overflow: hidden; border: 1px solid var(--border); margin: 12px 0;
}
.progress-fill { height: 100%; width: 0%; background: var(--accent); transition: width 0.2s; }
</style>
</head>
<body>

<header>
  <div class="brand">
    <div class="logo-icon"><div></div><div></div><div></div><div></div></div>
    <h1>MIKO<span>.OS</span></h1>
  </div>
  <div class="header-status">
    <div class="badge"><div id="wsDot" class="dot"></div><span id="wsStatus">Connecting...</span></div>
    <div class="badge">BAT: <b id="headBat" style="color:var(--accent);">--%</b></div>
  </div>
</header>

<nav>
  <button class="nav-btn active" onclick="switchTab('dashboard')">Dashboard</button>
  <button class="nav-btn" onclick="switchTab('editor')">Pixel Editor</button>
  <button class="nav-btn" onclick="switchTab('studio')">Animation Studio</button>
  <button class="nav-btn" onclick="switchTab('messages')">Message Center</button>
  <button class="nav-btn" onclick="switchTab('library')">Library</button>
  <button class="nav-btn" onclick="switchTab('settings')">Settings</button>
  <button class="nav-btn" onclick="switchTab('ota')">OTA Update</button>
</nav>

<main>
  <!-- TAB: DASHBOARD -->
  <section id="tab-dashboard" class="tab-content active">
    <div class="grid-2">
      <!-- Live Matrix Preview Card -->
      <div class="card" style="text-align:center;">
        <h2>Live Matrix Preview <span id="dashModeBadge" class="badge" style="font-size:0.75rem;">LIBRARY</span></h2>
        <div class="matrix-container">
          <div id="dashMatrix" class="matrix-grid"></div>
        </div>
        <div style="margin-top:10px; font-size:0.9rem; font-weight:600;" id="dashAnimName">Happy Miko</div>
        <div style="font-size:0.75rem; color:var(--text-dim); margin-bottom:14px;" id="dashFrameInfo">Frame: 1 / 4</div>
        <div class="toolbar">
          <button class="btn" onclick="apiControl({prev:true})">|&#9664; Prev</button>
          <button class="btn btn-primary" id="btnPlayPause" onclick="togglePlayPause()">&#10074;&#10074; Pause</button>
          <button class="btn" onclick="apiControl({next:true})">Next &#9654;|</button>
          <button class="btn btn-danger" onclick="apiControl({power:false})">&#9211; Off</button>
        </div>
      </div>

      <!-- Quick Controls & Telemetry -->
      <div>
        <div class="card">
          <h2>Display Controls</h2>
          <div class="form-group">
            <label>Matrix Brightness</label>
            <div class="slider-group">
              <input type="range" id="dashBrightness" min="0" max="15" value="5" oninput="setBrightness(this.value)">
              <div id="brightVal" class="slider-val">5</div>
            </div>
          </div>
          <div class="form-group">
            <label>Playback Speed</label>
            <div class="slider-group">
              <input type="range" id="dashSpeed" min="0.25" max="3.0" step="0.25" value="1.0" oninput="setSpeed(this.value)">
              <div id="speedVal" class="slider-val">1.0x</div>
            </div>
          </div>
          <div class="form-group" style="display:flex; gap:10px;">
            <button class="btn" style="flex:1;" onclick="setMode(0)">Library Mode</button>
            <button class="btn" style="flex:1;" onclick="setMode(3)">Random Mode</button>
          </div>
        </div>

        <div class="card">
          <h2>Device Telemetry</h2>
          <div class="stat-item"><span class="stat-label">Device Name:</span><span id="telName" class="stat-val">MIKO</span></div>
          <div class="stat-item"><span class="stat-label">Battery Voltage:</span><span id="telBat" class="stat-val">-- V (--%)</span></div>
          <div class="stat-item"><span class="stat-label">Wi-Fi Network:</span><span id="telSsid" class="stat-val">--</span></div>
          <div class="stat-item"><span class="stat-label">IP Address:</span><span id="telIp" class="stat-val">--</span></div>
          <div class="stat-item"><span class="stat-label">System Uptime:</span><span id="telUptime" class="stat-val">00:00:00</span></div>
          <div class="stat-item"><span class="stat-label">Free Heap RAM:</span><span id="telHeap" class="stat-val">-- KB</span></div>
        </div>
      </div>
    </div>
  </section>

  <!-- TAB: PIXEL EDITOR -->
  <section id="tab-editor" class="tab-content">
    <div class="card">
      <h2>Interactive Pixel Canvas 
        <span style="font-size:0.8rem; color:var(--text-dim); font-weight:normal;">Real-time sync to LED matrix</span>
      </h2>
      <div class="matrix-container">
        <div id="editorMatrix" class="matrix-grid"></div>
      </div>
      <div class="toolbar" style="margin-bottom:14px;">
        <button class="btn" onclick="editorClear()">Clear</button>
        <button class="btn" onclick="editorFill()">Fill</button>
        <button class="btn" onclick="editorInvert()">Invert</button>
        <button class="btn" onclick="editorShift(0, -1)">&uarr; Up</button>
        <button class="btn" onclick="editorShift(0, 1)">&darr; Down</button>
        <button class="btn" onclick="editorShift(-1, 0)">&larr; Left</button>
        <button class="btn" onclick="editorShift(1, 0)">&rarr; Right</button>
        <button class="btn" onclick="editorMirrorH()">Flip H</button>
        <button class="btn" onclick="editorMirrorV()">Flip V</button>
      </div>
      <div style="display:flex; gap:10px; justify-content:center; flex-wrap:wrap;">
        <button class="btn btn-primary" onclick="editorSendLive()">Instant Send to Device</button>
        <button class="btn" onclick="editorExportHex()">Copy C-Array Hex</button>
      </div>
      <div id="hexOutput" style="margin-top:12px; font-family:monospace; font-size:0.8rem; color:var(--accent); text-align:center;"></div>
    </div>
  </section>

  <!-- TAB: ANIMATION STUDIO -->
  <section id="tab-studio" class="tab-content">
    <div class="card">
      <h2>Frame-by-Frame Animation Timeline</h2>
      <div class="timeline" id="frameTimeline"></div>
      <div class="toolbar" style="margin-bottom:16px;">
        <button class="btn" onclick="studioAddFrame()">+ New Frame</button>
        <button class="btn" onclick="studioDuplicateFrame()">Duplicate</button>
        <button class="btn btn-danger" onclick="studioDeleteFrame()">Delete</button>
        <button class="btn" onclick="studioMoveFrame(-1)">&larr; Move Left</button>
        <button class="btn" onclick="studioMoveFrame(1)">Move Right &rarr;</button>
      </div>

      <div class="grid-2">
        <div class="matrix-container">
          <div style="font-size:0.8rem; color:var(--text-dim); margin-bottom:4px;">Editing Selected Frame</div>
          <div id="studioMatrix" class="matrix-grid"></div>
        </div>
        <div>
          <div class="form-group">
            <label>Animation Project Name</label>
            <input type="text" id="studioAnimName" class="form-control" value="MyAnimation" maxlength="24">
          </div>
          <div class="form-group">
            <label>Frame Duration (ms)</label>
            <input type="number" id="studioFrameDelay" class="form-control" value="200" min="20" max="2000" step="10" onchange="updateSelectedFrameDelay(this.value)">
          </div>
          <div style="display:flex; gap:10px; margin-top:20px;">
            <button class="btn btn-primary" style="flex:1;" onclick="studioSaveToDevice()">Save & Play on Device</button>
            <button class="btn" onclick="studioExportJson()">Export JSON</button>
          </div>
        </div>
      </div>
    </div>
  </section>

  <!-- TAB: MESSAGE CENTER -->
  <section id="tab-messages" class="tab-content">
    <div class="card">
      <h2>Scrolling Message Center</h2>
      <div class="form-group">
        <label>Custom Text Message</label>
        <input type="text" id="msgText" class="form-control" placeholder="Enter message to scroll..." value="HELLO FROM MIKO!" maxlength="80">
      </div>
      <div class="form-group">
        <label>Scroll Step Speed (ms per pixel)</label>
        <div class="slider-group">
          <input type="range" id="msgSpeed" min="25" max="150" value="65" oninput="document.getElementById('msgSpeedVal').innerText = this.value + ' ms'">
          <div id="msgSpeedVal" class="slider-val">65 ms</div>
        </div>
      </div>
      <div class="form-group">
        <label>Loop Count</label>
        <select id="msgLoops" class="form-control">
          <option value="-1">Infinite Loop</option>
          <option value="1">Play Once</option>
          <option value="3">Play 3 Times</option>
          <option value="5">Play 5 Times</option>
        </select>
      </div>
      <div style="margin-bottom:14px;">
        <label style="font-size:0.82rem; color:var(--text-dim); display:block; margin-bottom:6px;">Presets</label>
        <div class="toolbar" style="justify-content:flex-start;">
          <button class="btn" onclick="setMsgPreset('HELLO WORLD!')">Hello World</button>
          <button class="btn" onclick="setMsgPreset('I <3 YOU')">I &lt;3 You</button>
          <button class="btn" onclick="setMsgPreset('MIKO KEYCHAIN')">Miko Keychain</button>
          <button class="btn" onclick="setMsgPreset('BATTERY LOW')">Battery Low</button>
          <button class="btn" onclick="setMsgPreset('HACK THE PLANET')">Hack The Planet</button>
        </div>
      </div>
      <button class="btn btn-primary" style="width:100%; padding:12px;" onclick="sendScrollMessage()">Send to Matrix</button>
    </div>
  </section>

  <!-- TAB: LIBRARY -->
  <section id="tab-library" class="tab-content">
    <div class="card">
      <h2>Built-in Animations</h2>
      <div class="anim-grid" id="builtinLibrary"></div>
    </div>
    <div class="card">
      <h2>User Saved Animations</h2>
      <div class="anim-grid" id="customLibrary">
        <div style="grid-column:1/-1; color:var(--text-dim); text-align:center; padding:16px;">No custom animations saved yet. Create one in Animation Studio!</div>
      </div>
    </div>
  </section>

  <!-- TAB: SETTINGS -->
  <section id="tab-settings" class="tab-content">
    <div class="card">
      <h2>Device & Display Settings</h2>
      <div class="form-group">
        <label>Device Name</label>
        <input type="text" id="cfgDeviceName" class="form-control" value="MIKO">
      </div>
      <div class="form-group">
        <label>Display Hardware Rotation (Degrees)</label>
        <select id="cfgRotation" class="form-control">
          <option value="0">0° (Standard)</option>
          <option value="90">90° Clockwise</option>
          <option value="180">180° Inverted</option>
          <option value="270">270° Counter-Clockwise</option>
        </select>
      </div>
      <div class="form-group" style="display:flex; gap:20px;">
        <label><input type="checkbox" id="cfgFlipH"> Flip Horizontal</label>
        <label><input type="checkbox" id="cfgFlipV"> Flip Vertical</label>
      </div>
      <div class="form-group">
        <label>Auto-Sleep / Screen Saver (Seconds, 0 = Disabled)</label>
        <input type="number" id="cfgAutoSleep" class="form-control" value="0" min="0" max="3600">
      </div>
    </div>

    <div class="card">
      <h2>Wi-Fi Configuration</h2>
      <div class="form-group">
        <button class="btn" onclick="scanWifi()">Scan Nearby Wi-Fi</button>
        <select id="cfgWifiScanList" class="form-control" style="margin-top:8px; display:none;" onchange="document.getElementById('cfgWifiSsid').value = this.value;"></select>
      </div>
      <div class="form-group">
        <label>Wi-Fi Network Name (SSID)</label>
        <input type="text" id="cfgWifiSsid" class="form-control" placeholder="Your Wi-Fi SSID">
      </div>
      <div class="form-group">
        <label>Wi-Fi Password</label>
        <input type="password" id="cfgWifiPass" class="form-control" placeholder="Wi-Fi Password">
      </div>
      <div class="form-group">
        <label>Access Point (AP) Password (optional, min 8 chars)</label>
        <input type="password" id="cfgApPass" class="form-control" placeholder="Leave empty for open AP">
      </div>
      <div class="form-group">
        <label><input type="checkbox" id="cfgApAlwaysOn"> Keep AP Active Even When Connected to Wi-Fi</label>
      </div>
      <button class="btn btn-primary" onclick="saveSettings()">Save Configuration & Restart</button>
    </div>
  </section>

  <!-- TAB: OTA UPDATE -->
  <section id="tab-ota" class="tab-content">
    <div class="card">
      <h2>Over-The-Air (OTA) Firmware Manager</h2>
      <p style="font-size:0.85rem; color:var(--text-dim); margin-bottom:14px;">
        Upload a compiled firmware binary (.bin) to update MIKO wirelessly without a USB cable.
      </p>
      <div class="form-group">
        <input type="file" id="otaFile" accept=".bin" class="form-control">
      </div>
      <div class="progress-bar" id="otaProgress" style="display:none;">
        <div class="progress-fill" id="otaFill"></div>
      </div>
      <div id="otaStatus" style="font-size:0.85rem; font-weight:600; margin:10px 0;"></div>
      <button class="btn btn-primary" onclick="uploadOtaFirmware()">Upload & Install Firmware</button>
    </div>
  </section>
</main>

<script>
// Application State
let ws = null;
let currentTab = 'dashboard';
let deviceStatus = {};
let editorGrid = [0,0,0,0,0,0,0,0];
let studioFrames = [{ data: [0x3C,0x42,0xA5,0x81,0x81,0x99,0x42,0x3C], duration: 250 }];
let selectedFrameIdx = 0;
let isPlaying = true;

// Tab Switching
function switchTab(tabId) {
  currentTab = tabId;
  document.querySelectorAll('.tab-content').forEach(el => el.classList.remove('active'));
  document.querySelectorAll('.nav-btn').forEach(el => el.classList.remove('active'));
  document.getElementById('tab-' + tabId).classList.add('active');
  event.target.classList.add('active');

  if (tabId === 'library') loadLibraries();
  if (tabId === 'settings') loadSettings();
}

// WebSocket Connection
function initWebSocket() {
  const host = window.location.hostname || '192.168.4.1';
  const url = `ws://${host}:81/`;
  ws = new WebSocket(url);

  ws.onopen = () => {
    document.getElementById('wsDot').classList.add('online');
    document.getElementById('wsStatus').innerText = 'Connected';
    ws.send(JSON.stringify({ cmd: 'get_status' }));
  };

  ws.onclose = () => {
    document.getElementById('wsDot').classList.remove('online');
    document.getElementById('wsStatus').innerText = 'Disconnected';
    setTimeout(initWebSocket, 2000);
  };

  ws.onmessage = (evt) => {
    try {
      const data = JSON.parse(evt.data);
      if (data.type === 'status' || data.version) {
        handleStatusUpdate(data);
      }
    } catch(e) {}
  };
}

function handleStatusUpdate(st) {
  deviceStatus = st;
  // Header bat
  if (st.battery) {
    document.getElementById('headBat').innerText = st.battery.percent + '%';
    document.getElementById('telBat').innerText = `${st.battery.voltage}V (${st.battery.percent}%)`;
  }
  // Telemetry
  if (st.network) {
    document.getElementById('telSsid').innerText = st.network.ssid || 'AP Mode';
    document.getElementById('telIp').innerText = st.network.ip;
  }
  if (st.system) {
    document.getElementById('telUptime').innerText = st.system.uptimeStr;
    document.getElementById('telHeap').innerText = Math.round(st.system.freeHeap / 1024) + ' KB';
  }
  if (st.deviceName) document.getElementById('telName').innerText = st.deviceName;

  // Dashboard controls
  if (st.brightness !== undefined) {
    document.getElementById('dashBrightness').value = st.brightness;
    document.getElementById('brightVal').innerText = st.brightness;
  }
  if (st.speed !== undefined) {
    document.getElementById('dashSpeed').value = st.speed;
    document.getElementById('speedVal').innerText = st.speed + 'x';
  }
  if (st.modeName) document.getElementById('dashAnimName').innerText = st.modeName;
  if (st.frame !== undefined) {
    document.getElementById('dashFrameInfo').innerText = `Frame: ${st.frame + 1} / ${st.totalFrames}`;
  }

  // Dashboard Matrix Render
  if (st.matrixBuffer && currentTab === 'dashboard') {
    renderBufferToGrid('dashMatrix', st.matrixBuffer);
  }
}

// Matrix Grid Rendering Helper
function renderBufferToGrid(elemId, buf) {
  const container = document.getElementById(elemId);
  container.innerHTML = '';
  for (let r = 0; r < 8; r++) {
    for (let c = 0; c < 8; c++) {
      const p = document.createElement('div');
      p.className = 'pixel' + ((buf[r] & (1 << (7 - c))) ? ' on' : '');
      container.appendChild(p);
    }
  }
}

// REST Control Call
function apiControl(payload) {
  fetch('/api/control', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(payload)
  }).then(r => r.json()).then(handleStatusUpdate);
}

function setBrightness(val) {
  document.getElementById('brightVal').innerText = val;
  if (ws && ws.readyState === WebSocket.OPEN) {
    ws.send(JSON.stringify({ cmd: 'brightness', value: parseInt(val) }));
  } else {
    apiControl({ brightness: parseInt(val) });
  }
}

function setSpeed(val) {
  document.getElementById('speedVal').innerText = val + 'x';
  apiControl({ speed: parseFloat(val) });
}

function setMode(modeVal) {
  apiControl({ mode: modeVal });
}

function togglePlayPause() {
  isPlaying = !isPlaying;
  document.getElementById('btnPlayPause').innerHTML = isPlaying ? '&#10074;&#10074; Pause' : '&#9654; Play';
  apiControl({ pause: !isPlaying });
}

// PIXEL EDITOR
function initEditor() {
  const container = document.getElementById('editorMatrix');
  container.innerHTML = '';
  for (let r = 0; r < 8; r++) {
    for (let c = 0; c < 8; c++) {
      const p = document.createElement('div');
      p.className = 'pixel';
      p.dataset.r = r; p.dataset.c = c;
      p.onclick = () => togglePixel(r, c, p);
      container.appendChild(p);
    }
  }
}

function togglePixel(r, c, el) {
  editorGrid[r] ^= (1 << (7 - c));
  el.classList.toggle('on', (editorGrid[r] & (1 << (7 - c))) !== 0);
  editorSendLive();
}

function editorSendLive() {
  if (ws && ws.readyState === WebSocket.OPEN) {
    ws.send(JSON.stringify({ cmd: 'draw', buffer: editorGrid }));
  } else {
    fetch('/api/display/live', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ buffer: editorGrid })
    });
  }
}

function editorClear() {
  editorGrid = [0,0,0,0,0,0,0,0];
  refreshEditorUI();
  editorSendLive();
}

function editorFill() {
  editorGrid = [0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF];
  refreshEditorUI();
  editorSendLive();
}

function editorInvert() {
  editorGrid = editorGrid.map(b => (~b) & 0xFF);
  refreshEditorUI();
  editorSendLive();
}

function editorShift(dx, dy) {
  let temp = [0,0,0,0,0,0,0,0];
  for (let r = 0; r < 8; r++) {
    let nr = r + dy;
    if (nr < 0 || nr > 7) continue;
    if (dx > 0) temp[nr] = editorGrid[r] >> dx;
    else if (dx < 0) temp[nr] = (editorGrid[r] << (-dx)) & 0xFF;
    else temp[nr] = editorGrid[r];
  }
  editorGrid = temp;
  refreshEditorUI();
  editorSendLive();
}

function editorMirrorH() {
  for (let r = 0; r < 8; r++) {
    let b = editorGrid[r], rev = 0;
    for (let c = 0; c < 8; c++) {
      if (b & (1 << c)) rev |= (1 << (7 - c));
    }
    editorGrid[r] = rev;
  }
  refreshEditorUI();
  editorSendLive();
}

function editorMirrorV() {
  editorGrid.reverse();
  refreshEditorUI();
  editorSendLive();
}

function refreshEditorUI() {
  const container = document.getElementById('editorMatrix');
  let i = 0;
  for (let r = 0; r < 8; r++) {
    for (let c = 0; c < 8; c++) {
      container.children[i].classList.toggle('on', (editorGrid[r] & (1 << (7 - c))) !== 0);
      i++;
    }
  }
}

function editorExportHex() {
  const hex = editorGrid.map(b => '0x' + b.toString(16).padStart(2,'0').toUpperCase()).join(', ');
  const str = `{ ${hex} }`;
  document.getElementById('hexOutput').innerText = str;
  navigator.clipboard.writeText(str);
}

// ANIMATION STUDIO
function initStudio() {
  const container = document.getElementById('studioMatrix');
  container.innerHTML = '';
  for (let r = 0; r < 8; r++) {
    for (let c = 0; c < 8; c++) {
      const p = document.createElement('div');
      p.className = 'pixel';
      p.onclick = () => {
        studioFrames[selectedFrameIdx].data[r] ^= (1 << (7 - c));
        p.classList.toggle('on');
        renderTimeline();
      };
      container.appendChild(p);
    }
  }
  renderTimeline();
  loadStudioFrame(0);
}

function renderTimeline() {
  const t = document.getElementById('frameTimeline');
  t.innerHTML = '';
  studioFrames.forEach((f, idx) => {
    const thumb = document.createElement('div');
    thumb.className = 'frame-thumb' + (idx === selectedFrameIdx ? ' active' : '');
    thumb.onclick = () => loadStudioFrame(idx);

    const canvas = document.createElement('canvas');
    canvas.className = 'thumb-canvas';
    canvas.width = 8; canvas.height = 8;
    const ctx = canvas.getContext('2d');
    ctx.fillStyle = '#000'; ctx.fillRect(0,0,8,8);
    ctx.fillStyle = '#00ff9d';
    for (let r = 0; r < 8; r++) {
      for (let c = 0; c < 8; c++) {
        if (f.data[r] & (1 << (7 - c))) ctx.fillRect(c, r, 1, 1);
      }
    }
    thumb.appendChild(canvas);

    const num = document.createElement('span');
    num.className = 'frame-num';
    num.innerText = '#' + (idx + 1);
    thumb.appendChild(num);
    t.appendChild(thumb);
  });
}

function loadStudioFrame(idx) {
  selectedFrameIdx = idx;
  const f = studioFrames[idx];
  document.getElementById('studioFrameDelay').value = f.duration;

  const container = document.getElementById('studioMatrix');
  let i = 0;
  for (let r = 0; r < 8; r++) {
    for (let c = 0; c < 8; c++) {
      container.children[i].classList.toggle('on', (f.data[r] & (1 << (7 - c))) !== 0);
      i++;
    }
  }
  renderTimeline();
}

function studioAddFrame() {
  if (studioFrames.length >= 16) return alert('Maximum 16 frames reached');
  studioFrames.push({ data: [0,0,0,0,0,0,0,0], duration: 200 });
  loadStudioFrame(studioFrames.length - 1);
}

function studioDuplicateFrame() {
  if (studioFrames.length >= 16) return alert('Maximum 16 frames reached');
  const cur = studioFrames[selectedFrameIdx];
  studioFrames.splice(selectedFrameIdx + 1, 0, { data: [...cur.data], duration: cur.duration });
  loadStudioFrame(selectedFrameIdx + 1);
}

function studioDeleteFrame() {
  if (studioFrames.length <= 1) return alert('Animation must have at least 1 frame');
  studioFrames.splice(selectedFrameIdx, 1);
  loadStudioFrame(Math.max(0, selectedFrameIdx - 1));
}

function studioMoveFrame(dir) {
  const target = selectedFrameIdx + dir;
  if (target < 0 || target >= studioFrames.length) return;
  const temp = studioFrames[selectedFrameIdx];
  studioFrames[selectedFrameIdx] = studioFrames[target];
  studioFrames[target] = temp;
  loadStudioFrame(target);
}

function updateSelectedFrameDelay(val) {
  studioFrames[selectedFrameIdx].duration = parseInt(val);
}

function studioSaveToDevice() {
  const name = document.getElementById('studioAnimName').value.trim() || 'Custom';
  const id = name.toLowerCase().replace(/[^a-z0-9_]/g, '_');
  const payload = {
    id: id,
    name: name,
    frames: studioFrames
  };

  fetch('/api/animations/custom', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(payload)
  }).then(r => r.json()).then(res => {
    alert('Animation saved successfully!');
    apiControl({ mode: 1, customId: id });
  });
}

function studioExportJson() {
  const name = document.getElementById('studioAnimName').value.trim() || 'Custom';
  const data = JSON.stringify({ name: name, frames: studioFrames }, null, 2);
  const blob = new Blob([data], { type: 'application/json' });
  const a = document.createElement('a');
  a.href = URL.createObjectURL(blob);
  a.download = name + '.json';
  a.click();
}

// MESSAGE CENTER
function setMsgPreset(txt) {
  document.getElementById('msgText').value = txt;
}

function sendScrollMessage() {
  const text = document.getElementById('msgText').value;
  const speed = parseInt(document.getElementById('msgSpeed').value);
  const loops = parseInt(document.getElementById('msgLoops').value);

  fetch('/api/message', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ text: text, speed: speed, loops: loops })
  }).then(r => r.json()).then(res => {
    switchTab('dashboard');
  });
}

// LIBRARY
function loadLibraries() {
  // Built-in
  fetch('/api/animations/builtin').then(r => r.json()).then(list => {
    const bDiv = document.getElementById('builtinLibrary');
    bDiv.innerHTML = '';
    list.forEach(item => {
      const card = document.createElement('div');
      card.className = 'anim-card';
      card.onclick = () => apiControl({ animId: item.id, mode: 0 });
      card.innerHTML = `<div class="anim-title">${item.name}</div><div class="anim-cat">${item.category} &bull; ${item.frames} frames</div>`;
      bDiv.appendChild(card);
    });
  });

  // Custom
  fetch('/api/animations/custom').then(r => r.json()).then(list => {
    const cDiv = document.getElementById('customLibrary');
    if (!list || list.length === 0) {
      cDiv.innerHTML = '<div style="grid-column:1/-1; color:var(--text-dim); text-align:center; padding:16px;">No custom animations saved yet.</div>';
      return;
    }
    cDiv.innerHTML = '';
    list.forEach(item => {
      const card = document.createElement('div');
      card.className = 'anim-card';
      card.innerHTML = `
        <div class="anim-title">${item.name}</div>
        <div class="anim-cat">${item.frames.length} frames</div>
        <div style="display:flex; gap:6px; margin-top:8px;">
          <button class="btn btn-primary" style="flex:1; padding:4px;" onclick="apiControl({customId:'${item.id}', mode:1})">Play</button>
          <button class="btn btn-danger" style="padding:4px 8px;" onclick="deleteCustomAnim('${item.id}')">&times;</button>
        </div>`;
      cDiv.appendChild(card);
    });
  });
}

function deleteCustomAnim(id) {
  if (!confirm('Delete this custom animation?')) return;
  fetch('/api/animations/custom?id=' + id, { method: 'DELETE' })
    .then(r => r.json()).then(() => loadLibraries());
}

// SETTINGS
function loadSettings() {
  fetch('/api/config').then(r => r.json()).then(cfg => {
    document.getElementById('cfgDeviceName').value = cfg.deviceName || 'MIKO';
    document.getElementById('cfgRotation').value = cfg.rotation || 0;
    document.getElementById('cfgFlipH').checked = cfg.flipH || false;
    document.getElementById('cfgFlipV').checked = cfg.flipV || false;
    document.getElementById('cfgAutoSleep').value = cfg.autoSleep || 0;
    document.getElementById('cfgWifiSsid').value = cfg.wifiSsid || '';
    document.getElementById('cfgApPass').value = cfg.apPassword || '';
    document.getElementById('cfgApAlwaysOn').checked = cfg.apAlwaysOn || false;
  });
}

function scanWifi() {
  const sel = document.getElementById('cfgWifiScanList');
  sel.style.display = 'block';
  sel.innerHTML = '<option>Scanning...</option>';
  fetch('/api/wifi/scan').then(r => r.json()).then(list => {
    sel.innerHTML = '<option value="">-- Select Found Network --</option>';
    list.forEach(net => {
      sel.innerHTML += `<option value="${net.ssid}">${net.ssid} (${net.rssi} dBm)${net.secure ? ' [Encrypted]' : ''}</option>`;
    });
  });
}

function saveSettings() {
  const payload = {
    deviceName: document.getElementById('cfgDeviceName').value,
    rotation: parseInt(document.getElementById('cfgRotation').value),
    flipH: document.getElementById('cfgFlipH').checked,
    flipV: document.getElementById('cfgFlipV').checked,
    autoSleep: parseInt(document.getElementById('cfgAutoSleep').value),
    wifiSsid: document.getElementById('cfgWifiSsid').value,
    wifiPassword: document.getElementById('cfgWifiPass').value,
    apPassword: document.getElementById('cfgApPass').value,
    apAlwaysOn: document.getElementById('cfgApAlwaysOn').checked
  };

  fetch('/api/config', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(payload)
  }).then(r => r.json()).then(res => {
    alert('Settings saved! Device is restarting...');
    fetch('/api/restart', { method: 'POST' });
  });
}

// OTA UPDATE
function uploadOtaFirmware() {
  const fileInput = document.getElementById('otaFile');
  if (fileInput.files.length === 0) return alert('Please select a .bin firmware file');

  const file = fileInput.files[0];
  const formData = new FormData();
  formData.append('update', file);

  const prog = document.getElementById('otaProgress');
  const fill = document.getElementById('otaFill');
  const stat = document.getElementById('otaStatus');
  prog.style.display = 'block';
  stat.innerText = 'Uploading firmware...';

  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/update', true);

  xhr.upload.onprogress = (e) => {
    if (e.lengthComputable) {
      const pct = Math.round((e.loaded / e.total) * 100);
      fill.style.width = pct + '%';
      stat.innerText = `Uploading: ${pct}%`;
    }
  };

  xhr.onload = () => {
    if (xhr.status === 200) {
      fill.style.width = '100%';
      stat.innerText = 'Update successful! Rebooting device in 3 seconds...';
      setTimeout(() => location.reload(), 4000);
    } else {
      stat.innerText = 'Update failed: ' + xhr.responseText;
    }
  };

  xhr.onerror = () => { stat.innerText = 'Error occurred during OTA upload.'; };
  xhr.send(formData);
}

// Startup
window.onload = () => {
  initEditor();
  initStudio();
  initWebSocket();
  setInterval(() => {
    if (ws && ws.readyState === WebSocket.OPEN) {
      ws.send(JSON.stringify({ cmd: 'get_status' }));
    }
  }, 1000);
};
</script>
</body>
</html>
)rawliteral";

