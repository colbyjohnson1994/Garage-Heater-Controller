const char PAGE_Script_js[] PROGMEM = R"=====(
let chartData = { indoor: [], outdoor: [], times: [], min: 0, max: 0, pad: 30 };

function weatherIcon(code) {
  if (code === 0) return '☀️';
  if (code <= 3) return '⛅';
  if (code <= 48) return '🌫️';
  if (code <= 55) return '🌦️';
  if (code <= 65) return '🌧️';
  if (code <= 75) return '❄️';
  if (code <= 82) return '🌧️';
  if (code >= 95) return '⛈️';
  return '❓';
}

function formatCountdown(sec) {
  if (sec < 0) sec = 0;
  const h = Math.floor(sec / 3600);
  const m = Math.floor((sec % 3600) / 60);
  const s = sec % 60;
  if (h > 0) return h + ':' + String(m).padStart(2, '0') + ':' + String(s).padStart(2, '0');
  return m + ':' + String(s).padStart(2, '0');
}

function loadStatus() {
  fetch('/status')
    .then(r => r.json())
    .then(data => {
      // Update main temperature display
      const tempEl = document.getElementById('temp');
      if (tempEl) {
        const tempNum = parseFloat(data.temp);
        tempEl.textContent = isNaN(tempNum) ? '--' : tempNum.toFixed(1);
      }
      
      // Update setpoint and hysteresis
      const spEl = document.getElementById('sp');
      if (spEl) spEl.value = data.sp;
      
      const histEl = document.getElementById('hist');
      if (histEl) histEl.value = data.hist;
      
      // Update heater enabled toggle
      const enabledEl = document.getElementById('enabled');
      if (enabledEl) {
        enabledEl.checked = data.enabled;
        // Show/hide shutdown card based on heater state
        const shutdownCard = document.getElementById('shutdownCard');
        if (shutdownCard) {
          shutdownCard.style.display = data.enabled ? 'block' : 'none';
        }
      }
      
      // Update relay status
      const badge = document.getElementById('relayStatus');
      if (badge) {
        badge.textContent = data.relay ? 'HEATING' : 'IDLE';
        badge.className = 'status-badge ' + (data.relay ? 'status-on' : 'status-off');
      }
      
      // Update rate display
      // Update main temperature display
      const tempEl = document.getElementById('temp');
      if (tempEl) {
        const tempNum = parseFloat(data.temp);
        tempEl.textContent = isNaN(tempNum) ? '--' : tempNum.toFixed(1);
      }
      
      // Update setpoint and hysteresis
      const spEl = document.getElementById('sp');
      if (spEl) spEl.value = data.sp;
      
      const histEl = document.getElementById('hist');
      if (histEl) histEl.value = data.hist;
      
      // Update heater enabled toggle
      const enabledEl = document.getElementById('enabled');
      if (enabledEl) {
        const newEnabled = data.enabled ? 'checked' : '';
        enabledEl.checked = data.enabled;
        // Show/hide shutdown card based on heater state
        const shutdownCard = document.getElementById('shutdownCard');
        if (shutdownCard) {
          shutdownCard.style.display = newEnabled === 'checked' ? 'block' : 'none';
        }
      }
      
      // Update relay status
      const relayStatusEl = document.getElementById('relayStatus');
      if (relayStatusEl && data.relay) {
        relayStatusEl.className = 'status-badge ' + (data.relay ? 'status-on' : 'status-off');
        relayStatusEl.textContent = data.relay ? 'ON' : 'IDLE';
      }
      
      // Handle auto-shutdown display
      const shutdownActive = document.getElementById('shutdownActive');
      const shutdownIdle = document.getElementById('shutdownIdle');
      if (shutdownActive && shutdownIdle) {
        if (data.shutdown && data.shutdown > 0) {
          shutdownActive.style.display = 'block';
          shutdownIdle.style.display = 'none';
          // Convert seconds to countdown format
          const countdownEl = document.getElementById('shutdownCountdown');
          if (countdownEl) {
            countdownEl.textContent = formatCountdown(data.shutdown);
          }
        } else {
          shutdownActive.style.display = 'none';
          shutdownIdle.style.display = 'block';
        }
      }
      
      // Load weather data
      const toggle = document.getElementById('enabled');
      if (toggle) toggle.checked = data.enabled;
      const badge = document.getElementById('relayStatus');
      if (badge) {
        badge.textContent = data.relay ? 'HEATING' : 'IDLE';
        badge.className = 'status-badge ' + (data.relay ? 'status-on' : 'status-off');
      }
      const rateEl = document.getElementById('rate');
      if (rateEl && data.rate !== undefined) {
        const r = data.rate;
        const sign = r > 0 ? '+' : '';
        let txt = sign + r.toFixed(2) + ' °/min';
        if (data.avgRate && data.rateSamples >= 3)
          txt += ' (avg ' + data.avgRate.toFixed(2) + ')';
        rateEl.textContent = txt;
        rateEl.className = 'rate ' + (r > 0.05 ? 'up' : r < -0.05 ? 'down' : '');
      }
      const estEl = document.getElementById('estRuntime');
      if (estEl) {
        if (data.relay && data.estMin !== undefined && data.estMin >= 0) {
          if (data.estMin < 60)
            estEl.textContent = '~' + data.estMin + ' min remaining';
          else
            estEl.textContent = '~' + (data.estMin / 60).toFixed(1) + ' hr remaining';
          estEl.style.color = '#22c55e';
        } else {
          estEl.textContent = '';
        }
      }
      
      // Auto-shutdown countdown (only shown when heater is on)
      const activeEl = document.getElementById('shutdownActive');
      const idleEl = document.getElementById('shutdownIdle');
      const countEl = document.getElementById('shutdownCountdown');
      if (activeEl && idleEl && countEl) {
        if (data.shutdownRemain !== undefined && data.shutdownRemain > 0) {
          activeEl.style.display = 'block';
          idleEl.style.display = 'none';
          countEl.textContent = formatCountdown(data.shutdownRemain);
        } else {
          activeEl.style.display = 'none';
          idleEl.style.display = 'block';
        }
      }
      const outdoorEl = document.getElementById('outdoorTemp');
      if (outdoorEl && data.outdoor !== null) {
        outdoorEl.textContent = data.outdoor.toFixed(1) + '°F';
      }
      const condEl = document.getElementById('outdoorCond');
      if (condEl) condEl.textContent = data.condition || '--';
      const iconEl = document.getElementById('weatherIcon');
      if (iconEl) iconEl.textContent = data.icon || '❓';
      const humEl = document.getElementById('outdoorHum');
      if (humEl) humEl.textContent = (data.humidity || '--') + '%';
      
      // Display time with timezone
      const localTimeEl = document.getElementById('localTime');
      if (localTimeEl && data.time) {
        const timeTZ = data.timeTZ || '';
        const offset = data.timezoneOffset || 0;
        localTimeEl.textContent = data.time + ' ' + timeTZ;
      }
      const locEl = document.getElementById('locationInfo');
      if (locEl) {
        let parts = [];
        if (data.location) parts.push(data.location);
        if (data.zip) parts.push(data.zip);
        if (data.lat && data.lon) parts.push(data.lat.toFixed(2) + ', ' + data.lon.toFixed(2));
        if (data.timeTZ) parts.push('(' + data.timezoneOffset + 'h)'); // e.g., (-7h) or (+5h)
        locEl.textContent = parts.join(' · ') || '--';
      }
    })
    .catch(e => console.error(e));
}

function startShutdown(minutes) {
  fetch('/shutdown?min=' + minutes).then(() => loadStatus());
}

function cancelShutdown() {
  fetch('/shutdown?cancel=1').then(() => loadStatus());
}

function loadForecast() {
  fetch('/forecast.json').then(r => r.json()).then(d => {
    const el = document.getElementById('forecast');
    if (!el || !d.temps) return;
    let html = '<div style="display:flex; gap:12px; overflow-x:auto; padding:8px 0;">';
    d.temps.forEach((t, i) => {
      if (t === null) return;
      const h = d.hours[i];
      const icon = weatherIcon(d.codes ? d.codes[i] : 0);
      html += '<div style="text-align:center; min-width:50px;">';
      html += '<div style="font-size:0.75rem; color:#64748b;">' + h + ':00</div>';
      html += '<div style="font-size:1.2rem;">' + icon + '</div>';
      html += '<div style="font-weight:500;">' + t.toFixed(0) + '°</div>';
      html += '</div>';
    });
    html += '</div>';
    el.innerHTML = html;
  }).catch(()=>{});
}

function drawChart(indoor, outdoor, times, hoverIndex) {
  const canvas = document.getElementById('tempChart');
  if (!canvas || indoor.length === 0) return;
  const ctx = canvas.getContext('2d');
  const w = canvas.width;
  const h = canvas.height;
  ctx.clearRect(0, 0, w, h);

  const all = indoor.concat(outdoor.filter(v => v !== null));
  let min = Math.min(...all);
  let max = Math.max(...all);
  if (max - min < 5) { min -= 2; max += 2; }
  const pad = 30;

  chartData = { indoor, outdoor, times: times || [], min, max, pad };

  function y(v) {
    return h - pad - ((v - min) / (max - min)) * (h - pad * 2);
  }
  function x(i) {
    return pad + (i / (indoor.length - 1)) * (w - pad * 2);
  }

  // Grid lines
  ctx.strokeStyle = '#334155';
  ctx.lineWidth = 1;
  for (let i = 0; i <= 4; i++) {
    const yy = pad + (i / 4) * (h - pad * 2);
    ctx.beginPath();
    ctx.moveTo(pad, yy);
    ctx.lineTo(w - pad, yy);
    ctx.stroke();
  }

  // Indoor line
  ctx.strokeStyle = '#3b82f6';
  ctx.lineWidth = 2;
  ctx.beginPath();
  indoor.forEach((v, i) => {
    if (i === 0) ctx.moveTo(x(i), y(v));
    else ctx.lineTo(x(i), y(v));
  });
  ctx.stroke();

  // Outdoor line
  ctx.strokeStyle = '#f59e0b';
  ctx.beginPath();
  let started = false;
  outdoor.forEach((v, i) => {
    if (v === null) return;
    if (!started) { ctx.moveTo(x(i), y(v)); started = true; }
    else ctx.lineTo(x(i), y(v));
  });
  ctx.stroke();

  // X-axis time labels (show a few evenly spaced)
  if (times && times.length > 1) {
    ctx.fillStyle = '#94a3b8';
    ctx.font = '10px system-ui';
    ctx.textAlign = 'center';
    const labelCount = Math.min(5, times.length);
    for (let i = 0; i < labelCount; i++) {
      const idx = Math.round(i * (times.length - 1) / (labelCount - 1));
      if (times[idx]) ctx.fillText(times[idx], x(idx), h - 6);
    }
    ctx.textAlign = 'left';
  }

  // Hover highlight
  if (hoverIndex >= 0 && hoverIndex < indoor.length) {
    const hx = x(hoverIndex);
    ctx.strokeStyle = '#64748b';
    ctx.lineWidth = 1;
    ctx.setLineDash([4, 4]);
    ctx.beginPath();
    ctx.moveTo(hx, pad);
    ctx.lineTo(hx, h - pad);
    ctx.stroke();
    ctx.setLineDash([]);

    ctx.fillStyle = '#3b82f6';
    ctx.beginPath();
    ctx.arc(hx, y(indoor[hoverIndex]), 4, 0, Math.PI * 2);
    ctx.fill();
    if (outdoor[hoverIndex] !== null) {
      ctx.fillStyle = '#f59e0b';
      ctx.beginPath();
      ctx.arc(hx, y(outdoor[hoverIndex]), 4, 0, Math.PI * 2);
      ctx.fill();
    }

    const tip = document.getElementById('chartTip');
    if (tip) {
      let txt = '';
      if (times && times[hoverIndex]) txt += times[hoverIndex] + '  ';
      txt += 'In: ' + indoor[hoverIndex].toFixed(1) + '°';
      if (outdoor[hoverIndex] !== null) txt += '  Out: ' + outdoor[hoverIndex].toFixed(1) + '°';
      tip.textContent = txt;
      tip.style.display = 'block';
      const rect = canvas.getBoundingClientRect();
      tip.style.left = (rect.left + hx * (rect.width / w) + 10) + 'px';
      tip.style.top = (rect.top + 10) + 'px';
    }
  }

  ctx.fillStyle = '#94a3b8';
  ctx.font = '12px system-ui';
  ctx.fillText(max.toFixed(0) + '°', 4, pad + 4);
  ctx.fillText(min.toFixed(0) + '°', 4, h - pad);
}

function setupChartHover() {
  const canvas = document.getElementById('tempChart');
  if (!canvas || canvas._hoverSetup) return;
  canvas._hoverSetup = true;

  let tip = document.getElementById('chartTip');
  if (!tip) {
    tip = document.createElement('div');
    tip.id = 'chartTip';
    tip.style.cssText = 'position:fixed;background:#1e293b;color:#fff;padding:6px 10px;border-radius:6px;font-size:0.8rem;pointer-events:none;display:none;z-index:100;box-shadow:0 2px 8px rgba(0,0,0,0.4);';
    document.body.appendChild(tip);
  }

  canvas.addEventListener('mousemove', e => {
    const rect = canvas.getBoundingClientRect();
    const scaleX = canvas.width / rect.width;
    const mx = (e.clientX - rect.left) * scaleX;
    const pad = chartData.pad;
    const n = chartData.indoor.length;
    if (n < 2) return;
    const idx = Math.round(((mx - pad) / (canvas.width - pad * 2)) * (n - 1));
    if (idx >= 0 && idx < n) {
      drawChart(chartData.indoor, chartData.outdoor, chartData.times, idx);
    }
  });

  canvas.addEventListener('mouseleave', () => {
    const tip = document.getElementById('chartTip');
    if (tip) tip.style.display = 'none';
    drawChart(chartData.indoor, chartData.outdoor, chartData.times, -1);
  });
}

function loadHistory() {
  fetch('/history.json')
    .then(r => r.json())
    .then(d => {
      if (d.indoor && d.indoor.length > 1) {
        drawChart(d.indoor, d.outdoor || [], d.times || [], -1);
        setupChartHover();
      }
    })
    .catch(() => {});
}

function refreshWeather() {
  fetch('/weather/refresh').then(() => {
    setTimeout(() => { loadStatus(); loadForecast(); }, 1500);
  });
}

function toggleHeater() {
  fetch('/toggle').then(() => loadStatus());
}

function saveSetpoint() {
  const sp = document.getElementById('sp').value;
  const hist = document.getElementById('hist').value;
  fetch('/setpoint?sp=' + sp + '&hist=' + hist).then(() => loadStatus());
}

function initDashboard() {
  loadStatus();
  loadHistory();
  loadForecast();
  
  // Refresh weather on page load if weather data is available
  fetch('/status').then(r => r.json()).then(d => {
    if (d.outdoor !== null) {
      setTimeout(() => loadForecast(), 1000);
    }
  }).catch(()=>{});
  
  setInterval(loadStatus, 3000);
  setInterval(loadHistory, 60000);
  setInterval(loadForecast, 300000);
}
)=====";
