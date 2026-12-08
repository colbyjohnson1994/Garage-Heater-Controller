const char PAGE_Index[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#1e293b">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<title>Garage Heater</title>
<link rel="icon" href="/favicon.svg" type="image/svg+xml">
<link rel="manifest" href="/manifest.json">
<link rel="stylesheet" href="/style.css">
</head>
<body>
<div class="topnav">
  <a href="/">Dashboard</a>
  <a href="/schedule.html">Schedule</a>
  <a href="/runtime.html">Runtime</a>
  <a href="/config.html">Network</a>
  <a href="/mqtt.html">MQTT</a>
  <a href="/info.html">Info</a>
</div>
<div class="container">
  <h1>🔥 Garage Heater</h1>
  <div style="text-align:center; font-size:1.4rem; color:#94a3b8; margin-bottom:16px;" id="localTime">--:--</div>

  <!-- Main Controls Section (Top) -->
  <div class="card" style="background:#0f172a;">
    <div class="row" style="justify-content:space-between;">
      <div>
        <label><strong>Heater Status</strong></label>
        <label class="switch">
          <input type="checkbox" id="enabled" onchange="toggleHeater()">
          <span class="slider"></span>
        </label>
      </div>
      <div style="text-align:right;">
        <div style="display:flex; justify-content:space-between; align-items:center; width:100%; margin-bottom:6px;">
          <div><strong>Current Temperature</strong></div>
          <div class="temp-big" id="temp">--<span class="temp-unit">°F</span></div>
        </div>
        <div style="font-size:0.85rem; color:#94a3b8;" id="rate">-- °/min</div>
        <div style="font-size:0.85rem; color:#22c55e; margin-top:4px;" id="estRuntime" style="display:none;"></div>
      </div>
    </div>
    
    <div style="margin-top:16px; border-top:1px solid #334155; padding-top:12px;">
      <div class="row" style="justify-content:space-between;">
        <div>
          <label><strong>Setpoint</strong></label>
          <input type="number" id="sp" min="35" max="80" value="50">
          <span style="font-size:0.7rem; color:#64748b;">°F</span>
        </div>
        <div>
          <label><strong>Hysteresis</strong></label>
          <input type="number" id="hist" min="1" max="10" value="4">
          <span style="font-size:0.7rem; color:#64748b;">°F</span>
        </div>
        <div>
          <label><strong>Status</strong></label>
          <span id="relayStatus" class="status-badge status-off">IDLE</span>
        </div>
      </div>
      <div style="display:flex; align-items:center; gap:8px; margin-top:8px;">
        <button class="btn" onclick="saveSetpoint()">Save Setpoint</button>
      </div>
    </div>
  </div>

  <!-- Weather Section -->
  <div class="card">
    <div style="display:flex; justify-content:space-between; align-items:center;">
      <div style="flex:1; margin-right:8px;">
        <div style="color:#94a3b8; font-size:0.9rem; margin-bottom:6px;">OUTDOOR WEATHER</div>
        <div style="font-size:2rem; font-weight:600;" id="outdoorTemp">--°F</div>
        <div style="display:flex; align-items:center; gap:8px; margin-top:4px;">
          <span id="weatherIcon" style="font-size:1.8rem;">❓</span>
          <span id="outdoorCond" style="color:#94a3b8; font-size:1.05rem;">--</span>
        </div>
        <div style="color:#64748b; font-size:0.8rem; margin-top:6px;" id="locationInfo">--</div>
      </div>
      <div style="min-width:120px;">
        <div style="font-size:1.2rem;" id="outdoorHum">--%</div>
        <div style="color:#94a3b8; font-size:0.85rem;">Humidity</div>
        <button class="btn btn-secondary" style="margin-top:10px; padding:6px 12px; font-size:0.85rem;" onclick="refreshWeather()">Refresh</button>
      </div>
    </div>
    <div id="forecast" style="margin-top:12px; font-size:0.8rem; color:#94a3b8;"></div>
  </div>

  <!-- Temperature History Section -->
  <div class="card">
    <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom:8px;">
      <div style="color:#94a3b8; font-size:0.9rem;">TEMPERATURE HISTORY (24h)</div>
      <div style="font-size:0.8rem;">
        <span style="color:#3b82f6;">● Indoor</span>
        <span style="color:#f59e0b; margin-left:12px;">● Outdoor</span>
      </div>
    </div>
    <canvas id="tempChart" width="640" height="200" style="width:100%; height:200px; background:#0f172a; border-radius:8px;"></canvas>
  </div>

  <!-- Auto Shutdown Section (Contextual - only shown when heater is on) -->
  <div class="card" id="shutdownCard" style="display:none;">
    <div style="color:#94a3b8; font-size:0.9rem; margin-bottom:8px;">AUTO SHUTDOWN</div>
    <div id="shutdownActive" style="text-align:center;">
      <div style="font-size:1.6rem; font-weight:600; color:#f59e0b;" id="shutdownCountdown">--:--</div>
      <div style="color:#94a3b8; font-size:0.85rem; margin:4px 0 12px;">remaining</div>
      <button class="btn btn-secondary" onclick="cancelShutdown()">Cancel</button>
    </div>
    <div id="shutdownIdle">
      <div style="display:flex; gap:8px; flex-wrap:wrap; justify-content:center;">
        <button class="btn btn-secondary" style="padding:8px 14px;" onclick="startShutdown(15)">15 min</button>
        <button class="btn btn-secondary" style="padding:8px 14px;" onclick="startShutdown(30)">30 min</button>
        <button class="btn btn-secondary" style="padding:8px 14px;" onclick="startShutdown(60)">1 hr</button>
        <button class="btn btn-secondary" style="padding:8px 14px;" onclick="startShutdown(120)">2 hr</button>
        <button class="btn btn-secondary" style="padding:8px 14px;" onclick="startShutdown(240)">4 hr</button>
      </div>
    </div>
  </div>

</div>
<script src="/script.js"></script>
<script>
initDashboard();
if ('serviceWorker' in navigator) {
  navigator.serviceWorker.register('/sw.js').catch(()=>{});
}
</script>
</body>
</html>
)=====";
