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
  <div style="text-align:center; font-size:1.2rem; color:#94a3b8; margin-bottom:16px;" id="localTime">--</div>

  <div class="card">
    <div style="text-align:center; color:#94a3b8; font-size:0.9rem;">INDOOR TEMPERATURE</div>
    <div class="temp-big"><span id="temp">--</span><span class="temp-unit">°F</span></div>
    <div class="rate" id="rate">-- °/min</div>
    <div class="rate" id="estRuntime" style="font-size:0.95rem; margin-top:4px;"></div>
    <div style="text-align:center;">
      <span id="relayStatus" class="status-badge status-off">IDLE</span>
    </div>

    <hr style="border:none; border-top:1px solid #334155; margin:20px 0;">

    <div class="row" style="justify-content:center; gap:24px;">
      <div>
        <label>HEATER ENABLED</label>
        <button id="enabled" class="power-btn power-off" onclick="toggleHeater()" title="Toggle heater">
          <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round">
            <path d="M18.36 6.64A9 9 0 0 1 20.49 15a9 9 0 1 1-16.98-3.72"/>
            <line x1="12" y1="2" x2="12" y2="12"/>
          </svg>
        </button>
      </div>

      <div>
        <label>Setpoint (°F)</label>
        <div style="display:flex; align-items:center; gap:8px;">
          <button class="btn btn-secondary" onclick="adjustSetpoint(-1)" style="padding:8px 12px; font-size:1.2rem; min-width:40px;">−</button>
          <input type="number" id="sp" min="35" max="80" value="50" style="width:70px; text-align:center;">
          <button class="btn btn-secondary" onclick="adjustSetpoint(1)" style="padding:8px 12px; font-size:1.2rem; min-width:40px;">+</button>
        </div>
      </div>

      <div>
        <label>Hysteresis (°F)</label>
        <input type="number" id="hist" min="1" max="10" value="4">
      </div>

      <button class="btn" onclick="saveSetpoint()" style="align-self:flex-end;">Save</button>
    </div>
  </div>

  <div class="card" id="shutdownCard">
    <div style="color:#94a3b8; font-size:0.9rem; margin-bottom:8px;">AUTO SHUTDOWN</div>
    <div id="shutdownActive" style="display:none; text-align:center;">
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

  <div class="card">
    <div style="display:flex; justify-content:space-between; align-items:center;">
      <div>
        <div style="color:#94a3b8; font-size:0.9rem;">OUTDOOR WEATHER</div>
        <div style="font-size:2rem; font-weight:600;" id="outdoorTemp">--°F</div>
        <div style="display:flex; align-items:center; gap:8px; margin-top:4px;">
          <span id="weatherIcon" style="font-size:1.8rem;">❓</span>
          <span id="outdoorCond" style="color:#94a3b8; font-size:1.05rem;">--</span>
        </div>
        <div style="color:#64748b; font-size:0.8rem; margin-top:6px;" id="locationInfo">--</div>
      </div>
      <div style="text-align:right;">
        <div style="font-size:1.2rem;" id="outdoorHum">--%</div>
        <div style="color:#94a3b8; font-size:0.85rem;">Humidity</div>
        <button class="btn btn-secondary" style="margin-top:10px; padding:6px 12px; font-size:0.85rem;" onclick="refreshWeather()">Refresh</button>
      </div>
    </div>
    <div id="forecast" style="margin-top:12px; font-size:0.8rem; color:#94a3b8;"></div>
  </div>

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
