/*
  ESP_WebConfig - Modernized Garage Heater Controller
  Original based on John Lassen's ESP_WebConfig
  Updated with modern UI, outdoor weather (Open-Meteo), and scheduling
*/

#include "secrets.h"
#include <math.h>
#include <string.h>
#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include <ESP8266WebServer.h>
#include <ArduinoJson.h>
#include <EEPROM.h>
#include <time.h>
#include <ArduinoOTA.h>
#include <PubSubClient.h>
#include "helpers.h"
#include "global.h"
#include "Config.h"
#include "Weather.h"
#include "Handlers.h"

#include "Page_Index.h"
#include "Page_General.h"
#include "Page_Network.h"
#include "Page_Information.h"
#include "Page_Login.h"
#include "Page_Runtime.h"
#include "Page_MQTT.h"
#include "Page_Style.css.h"
#include "Page_Script.js.h"
#include "Page_Favicon.h"
#include "Page_PWA.h"

// FIRMWARE_VERSION is set via build_flags in platformio.ini

unsigned int Rs = 150000;
double Vcc = 3.3;

WiFiClient mqttWifiClient;
PubSubClient mqtt(mqttWifiClient);

// Serial log buffer for web terminal
#define SERIAL_LOG_SIZE 4096
char serialLog[SERIAL_LOG_SIZE];
size_t serialLogPos = 0;

// Temperature history (5-minute samples, 24 hours = 288 points)
#define HISTORY_SIZE 288
#define HISTORY_INTERVAL 300000  // 5 minutes in ms
float historyIndoor[HISTORY_SIZE];
float historyOutdoor[HISTORY_SIZE];
uint32_t historyTime[HISTORY_SIZE];  // epoch seconds for each sample
uint16_t historyCount = 0;
uint16_t historyHead = 0;
uint32_t time_history = 0;

// Runtime hourly (seconds on per hour today)
uint16_t runtimeHourly[24] = {0};
uint32_t time_mqtt = 0;

// Temperature rate of change (samples every 10 seconds, 6 samples = 1 minute)
#define RATE_SAMPLES 6
float rateSamples[RATE_SAMPLES];
uint8_t rateIndex = 0;
uint8_t rateCount = 0;
uint32_t time_rate = 0;
float tempRate = 0; // degrees per minute (short-term)
float avgHeatRate = 0.5; // long-term average °F/min when heating
uint16_t heatRateSamples = 0;
uint32_t time_avgRate = 0;
float lastAvgTemp = 0;

// Auto-shutdown timer (millis when to shut off, 0 = inactive)
uint32_t shutdownAt = 0;

void serialLogPrint(const String& s)
{
  for (size_t i = 0; i < s.length(); i++)
  {
    serialLog[serialLogPos] = s[i];
    serialLogPos = (serialLogPos + 1) % SERIAL_LOG_SIZE;
  }
  if (serialLogPos == 0 || s.endsWith("\n"))
    serialLog[serialLogPos] = '\0';
}

void serialLogPrintln(const String& s)
{
  serialLogPrint(s);
  serialLogPrint("\n");
}

void setup()
{
  EEPROM.begin(512);
  Serial.begin(115200);
  delay(500);
  Serial.println("Starting ESP8266 Garage Heater");
  serialLogPrintln("Starting ESP8266 Garage Heater");

  if (!ReadConfig())
  {
    // DEFAULT CONFIG
    config.ssid = "";
    config.password = "";
    config.dhcp = true;
    config.IP[0] = 192; config.IP[1] = 168; config.IP[2] = 1; config.IP[3] = 100;
    config.Netmask[0] = 255; config.Netmask[1] = 255; config.Netmask[2] = 255; config.Netmask[3] = 0;
    config.Gateway[0] = 192; config.Gateway[1] = 168; config.Gateway[2] = 1; config.Gateway[3] = 1;
    config.ntpServerName = "pool.ntp.org";
    config.timezone = -7; // MDT example
    config.daylight = true;
    config.DeviceName = "Garage Heater";
    config.AutoTurnOff = false;
    config.AutoTurnOn = false;
    config.TurnOffHour = 22;
    config.TurnOffMinute = 0;
    config.TurnOnHour = 6;
    config.TurnOnMinute = 0;
    config.HeatSP = 50;
    config.HeatHist = 4;
    config.HeatStatus = false;
    config.AdminEnabled = false;
    config.zipCode = "57701";
    config.locationName = "Rapid City, SD";
    config.latitude = 44.0805; // Rapid City default
    config.longitude = -103.2310;
    config.scheduleEnabled = false;
    for (int d = 0; d < 7; d++) config.scheduleHours[d] = 0x00FFFFFF; // all hours on by default
    config.loginUser = "admin";
    config.loginHash = simpleHash("heater");
    config.mqttBroker = "";
    config.mqttPort = 1883;
    config.mqttUser = "";
    config.mqttPass = "";
    config.mqttTopic = "garage/heater";
    config.mqttEnabled = false;
    config.runtimeTotal = 0;
    config.heaterKW = 5.0;
    config.pricePerKWh = 0.12;
    WriteConfig();
    Serial.println("Default config applied");
    delay(1000);
  }

  // Validate runtime (garbage EEPROM reads as huge values)
  if (config.runtimeTotal > 315360000) // > 10 years of seconds
  {
    config.runtimeTotal = 0;
    Serial.println("Runtime total reset (was uninitialized)");
  }
  runtimeTotal = config.runtimeTotal;

  // Load long-term heating rate from EEPROM
  float savedRate = EEPROMReadfloat(208);
  uint16_t savedSamples = EEPROM.read(212) | (EEPROM.read(213) << 8);
  if (savedRate > 0.05 && savedRate < 5.0 && savedSamples > 0 && savedSamples < 200)
  {
    avgHeatRate = savedRate;
    heatRateSamples = savedSamples;
    Serial.printf("Loaded avg heat rate: %.2f °F/min (%u samples)\n", avgHeatRate, heatRateSamples);
  }

  // Force hardcoded WiFi so OTA works even if EEPROM SSID is empty
  if (String(WIFI_SSID) != "YOUR_SSID_HERE")
  {
    config.ssid = WIFI_SSID;
    config.password = WIFI_PASSWORD;
    Serial.println("Using hardcoded WiFi: " + config.ssid);
  }

  // WiFi: AP-only if no SSID saved (more reliable), otherwise AP+STA
  if (config.ssid == "")
  {
    WiFi.mode(WIFI_AP);
    Serial.println("No SSID saved — AP mode only");
  }
  else
  {
    WiFi.mode(WIFI_AP_STA);
  }
  WiFi.softAPConfig(IPAddress(192,168,4,1), IPAddress(192,168,4,1), IPAddress(255,255,255,0));
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  delay(100);
  Serial.println("AP IP: " + WiFi.softAPIP().toString());
  Serial.println("SSID stored: '" + config.ssid + "'");
  ConfigureWifi();

  // ArduinoOTA (local network only)
  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() {
    Serial.println("OTA Start");
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("\nOTA End");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("OTA Progress: %u%%\r", (progress / (total / 100)));
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("OTA Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
    else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
    else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
    else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
    else if (error == OTA_END_ERROR) Serial.println("End Failed");
  });
  ArduinoOTA.begin();
  Serial.println("ArduinoOTA ready");

  // NTP - set timezone offset in seconds from UTC
  // For MST (UTC-7), use -7 * 3600 = -25200
  // The second parameter is for DST adjustment, but we'll handle that separately if needed
  configTime(config.timezone * 3600, 0, config.ntpServerName.c_str(), "time.nist.gov");

  // MQTT
  if (config.mqttEnabled && config.mqttBroker.length() > 0)
  {
    mqtt.setServer(config.mqttBroker.c_str(), config.mqttPort);
    mqtt.setCallback(mqttCallback);
    Serial.println("MQTT configured: " + config.mqttBroker);
  }

  // Routes
  server.on("/login", handleLogin);
  server.on("/logout", handleLogout);
  server.on("/changepass", handleChangePassword);
  server.on("/ping", []() { server.send(200, "text/plain", "pong"); });
  server.on("/style.css", []() { server.send(200, "text/css", PAGE_Style_css); });
  server.on("/script.js", []() { server.send(200, "text/javascript", PAGE_Script_js); });
  server.on("/favicon.svg", []() { server.send(200, "image/svg+xml", PAGE_Favicon_svg); });
  server.on("/manifest.json", []() { server.send(200, "application/manifest+json", PAGE_Manifest_json); });
  server.on("/sw.js", []() { server.send(200, "application/javascript", PAGE_ServiceWorker_js); });

  server.on("/", []() { if (requireAuth()) server.send(200, "text/html", PAGE_Index); });
  server.on("/status", []() { if (requireAuth()) send_status_json(); });
  server.on("/toggle", []() { if (requireAuth()) toggleHeaterState(); });
  server.on("/setpoint", []() { if (requireAuth()) set_setpoint(); });
  server.on("/schedule.html", []() { if (requireAuth()) send_schedule_html(); });
  server.on("/schedule.json", []() { if (requireAuth()) send_schedule_json(); });
  server.on("/config.html", []() { if (requireAuth()) send_network_configuration_html(); });
  server.on("/scan", []() { if (requireAuth()) send_scan_json(); });
  server.on("/geocode", []() { if (requireAuth()) send_geocode_json(); });
  server.on("/mqtt.html", []() { if (requireAuth()) send_mqtt_html(); });
  server.on("/mqtt.json", []() { if (requireAuth()) send_mqtt_json(); });
  server.on("/info.html", []() { if (requireAuth()) server.send(200, "text/html", PAGE_Information); });
  server.on("/info.json", []() { if (requireAuth()) send_info_json(); });
  server.on("/history.json", []() { if (requireAuth()) send_history_json(); });
  server.on("/runtime.html", []() { if (requireAuth()) server.send(200, "text/html", PAGE_Runtime); });
  server.on("/runtime.json", []() { if (requireAuth()) send_runtime_json(); });
  server.on("/cost", []() {
    if (!requireAuth()) return;
    if (server.hasArg("kw")) config.heaterKW = server.arg("kw").toFloat();
    if (server.hasArg("price")) config.pricePerKWh = server.arg("price").toFloat();
    WriteConfig();
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/shutdown", []() {
    if (!requireAuth()) return;
    if (server.hasArg("cancel"))
    {
      shutdownAt = 0;
      Serial.println("Auto-shutdown cancelled");
    }
    else if (server.hasArg("min"))
    {
      int mins = server.arg("min").toInt();
      if (mins > 0 && mins <= 480)
      {
        shutdownAt = millis() + (mins * 60000UL);
        Serial.printf("Auto-shutdown set for %d minutes\n", mins);
      }
    }
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/forecast.json", []() { if (requireAuth()) {
    String j = "{\"temps\":[";
    for (int i = 0; i < FORECAST_HOURS; i++) {
      if (i) j += ",";
      j += forecastValid ? String(forecastTemp[i], 1) : "null";
    }
    j += "],\"hours\":[";
    for (int i = 0; i < FORECAST_HOURS; i++) {
      if (i) j += ",";
      j += String(forecastHour[i]);
    }
    j += "],\"codes\":[";
    for (int i = 0; i < FORECAST_HOURS; i++) {
      if (i) j += ",";
      j += String(forecastCode[i]);
    }
    j += "]}";
    server.send(200, "application/json", j);
  }});
  server.on("/backup.json", []() { if (requireAuth()) send_backup_json(); });
  server.on("/restore", HTTP_POST, []() { if (requireAuth()) handle_restore(); });
  server.on("/reboot", []() { if (requireAuth()) handle_reboot(); });
  server.on("/serial", []() {
    if (!requireAuth()) return;
    String out;
    if (serialLogPos > 0 && serialLog[serialLogPos] == '\0')
    {
      out = String(serialLog);
    }
    else
    {
      out.reserve(SERIAL_LOG_SIZE);
      for (size_t i = 0; i < SERIAL_LOG_SIZE; i++)
      {
        size_t idx = (serialLogPos + i) % SERIAL_LOG_SIZE;
        if (serialLog[idx] == '\0') continue;
        out += serialLog[idx];
      }
    }
    server.send(200, "text/plain", out);
  });
  server.on("/admin/values", []() { if (requireAuth()) send_network_configuration_values_html(); });
  server.on("/admin/connectionstate", []() { if (requireAuth()) send_connection_state_values_html(); });
  server.on("/admin/infovalues", []() { if (requireAuth()) send_information_values_html(); });
  server.on("/admin/generalvalues", []() { if (requireAuth()) send_general_configuration_values_html(); });
  server.on("/weather", []() { if (requireAuth()) send_weather_json(); });
  server.on("/weather/refresh", []() { if (requireAuth()) { manual_weather_trigger = true; server.send(200, "application/json", "{\"ok\":true}"); } });

  server.onNotFound([]() { server.send(404, "text/html", "Page not Found"); });
  const char* headerKeys[] = {"Cookie"};
  size_t headerKeysSize = sizeof(headerKeys) / sizeof(char*);
  server.collectHeaders(headerKeys, headerKeysSize);

  server.begin();
  Serial.println("HTTP server started");
  serialLogPrintln("HTTP server started");

  time_read = millis();
  time_logic = millis();
  time_weather = millis();
  time_history = millis();
  time_mqtt = millis();
  time_rate = millis();

  digitalWrite(16, LOW);
  pinMode(16, INPUT);
  pinMode(relayPin, INPUT);
  digitalWrite(relayPin, LOW);
  pinMode(0, INPUT);
  pinMode(BUILTIN_LED, OUTPUT);
  digitalWrite(BUILTIN_LED, HIGH);
}

void loop()
{
  // WiFi reconnect logic
  if (!firstConnect && WiFi.status() == WL_CONNECTED)
  {
    Serial.println("Local IP: " + WiFi.localIP().toString());
    serialLogPrintln("Local IP: " + WiFi.localIP().toString());
    manual_weather_trigger = true;
    firstConnect = true;
  }
  else if (WiFi.status() == WL_DISCONNECTED || WiFi.status() == WL_CONNECTION_LOST || WiFi.status() == WL_CONNECT_FAILED)
  {
    if (firstConnect) time_reconnect = millis();
    firstConnect = false;
  }
  else
  {
    time_reconnect = millis();
  }

  if ((millis() - time_reconnect) > 5000 && config.ssid != "" && retryCount < 10)
  {
    Serial.println("Attempting to re-connect to " + config.ssid);
    WiFi.begin(config.ssid.c_str(), config.password.c_str());
    time_reconnect = millis();
    retryCount++;
  }

  server.handleClient();
  ArduinoOTA.handle();

  // MQTT
  if (config.mqttEnabled && config.mqttBroker.length() > 0)
  {
    if (!mqtt.connected() && WiFi.status() == WL_CONNECTED)
    {
      String clientId = "garage-" + String(ESP.getChipId(), HEX);
      if (config.mqttUser.length() > 0)
        mqtt.connect(clientId.c_str(), config.mqttUser.c_str(), config.mqttPass.c_str());
      else
        mqtt.connect(clientId.c_str());
      if (mqtt.connected())
      {
        mqtt.subscribe((config.mqttTopic + "/set").c_str());
        Serial.println("MQTT connected");
      }
    }
    mqtt.loop();
    if ((millis() - time_mqtt) > 60000 && mqtt.connected())
    {
      time_mqtt = millis();
      mqttPublish();
    }
  }

  // GPIO0 long press reset
  if (digitalRead(0) == LOW)
  {
    if (!GPIO0Pushed)
    {
      time_gpio0 = millis();
      GPIO0Pushed = true;
    }
    if ((millis() - time_gpio0) > 5000)
    {
      Serial.println("Admin Reset");
      config.ssid = "";
      config.password = "";
      config.HeatSP = 50;
      config.HeatHist = 4;
      config.HeatStatus = false;
      config.scheduleEnabled = false;
      config.loginUser = "admin";
      config.loginHash = simpleHash("heater");
      config.sessionToken = "";
      WriteConfig();
      delay(1000);
      ESP.restart();
    }
  }
  else
  {
    GPIO0Pushed = false;
  }

  // Temperature reading
  if ((millis() - time_read) > TEMP_READ)
  {
    time_read = millis();
    uint16_t val = analogRead(A0);
    yield();
    delay(2);
    Temp_Hist[TEMP_ITER] = Thermister(val) * 9.0 / 5.0 + 32.0;
    TEMP_ITER++;
    if (TEMP_ITER >= AVG_SIZE) TEMP_ITER = 0;

    double sum = 0;
    for (int i = 0; i < AVG_SIZE; i++) sum += Temp_Hist[i];
    Temp_Avg = sum / AVG_SIZE;
    logicReady = true;
  }

  // Rate sampling (every 10 seconds)
  if ((millis() - time_rate) > 10000 && logicReady)
  {
    time_rate = millis();
    rateSamples[rateIndex] = Temp_Avg;
    rateIndex = (rateIndex + 1) % RATE_SAMPLES;
    if (rateCount < RATE_SAMPLES) rateCount++;

    if (rateCount >= 2)
    {
      // Calculate slope over available samples (each sample is 10 seconds apart)
      float oldest = rateSamples[(rateIndex - rateCount + RATE_SAMPLES) % RATE_SAMPLES];
      float newest = rateSamples[(rateIndex - 1 + RATE_SAMPLES) % RATE_SAMPLES];
      float minutes = (rateCount - 1) * 10.0 / 60.0;
      tempRate = (newest - oldest) / minutes;
    }
  }

  // Long-term heating rate averaging (every 5 minutes while heating)
  if (config.RelayState && (millis() - time_avgRate) > 300000)
  {
    time_avgRate = millis();
    if (lastAvgTemp > 0)
    {
      float delta = Temp_Avg - lastAvgTemp;
      float rate = delta / 5.0; // °F per minute over 5 minutes
      if (rate > 0.05 && rate < 5.0) // sanity check
      {
        if (heatRateSamples == 0)
          avgHeatRate = rate;
        else
          avgHeatRate = (avgHeatRate * heatRateSamples + rate) / (heatRateSamples + 1);
        if (heatRateSamples < 100) heatRateSamples++;
        // Persist every 5 samples
        if (heatRateSamples % 5 == 0)
        {
          EEPROMWritefloat(208, avgHeatRate);
          EEPROM.write(212, heatRateSamples & 0xFF);
          EEPROM.write(213, (heatRateSamples >> 8) & 0xFF);
          EEPROM.commit();
        }
      }
    }
    lastAvgTemp = Temp_Avg;
  }
  else if (!config.RelayState)
  {
    lastAvgTemp = 0;
    time_avgRate = millis();
  }

  // History sampling (every 5 minutes)
  if ((millis() - time_history) > HISTORY_INTERVAL && logicReady)
  {
    time_history = millis();
    historyIndoor[historyHead] = Temp_Avg;
    historyOutdoor[historyHead] = weatherValid ? outdoorTemp : NAN;
    time_t now = time(nullptr);
    historyTime[historyHead] = (now > 100000) ? now : 0;
    historyHead = (historyHead + 1) % HISTORY_SIZE;
    if (historyCount < HISTORY_SIZE) historyCount++;
  }

  // Control logic with schedule
  if (((millis() - time_logic) > LOGIC_CHANGE) && logicReady)
  {
    time_logic = millis();

    bool scheduleAllows = true;
    if (config.scheduleEnabled)
    {
      time_t now = time(nullptr);
      if (now > 100000)
      {
        struct tm *timeinfo = localtime(&now);
        int dow = timeinfo->tm_wday; // 0=Sunday
        int hour = timeinfo->tm_hour;
        if (dow >= 0 && dow < 7 && hour >= 0 && hour < 24)
          scheduleAllows = (config.scheduleHours[dow] & (1UL << hour)) != 0;
      }
    }

    if (config.HeatStatus && scheduleAllows)
    {
      if (Temp_Avg > (config.HeatSP + config.HeatHist))
      {
        config.RelayState = false;
      }
      else if (Temp_Avg < config.HeatSP)
      {
        config.RelayState = true;
      }
    }
    else
    {
      config.RelayState = false;
    }
  }

  // Auto-shutdown timer
  if (shutdownAt > 0 && millis() >= shutdownAt)
  {
    Serial.println("Auto-shutdown triggered");
    config.HeatStatus = false;
    config.RelayState = false;
    shutdownAt = 0;
    WriteConfig();
  }

  // Runtime tracking
  time_t now = time(nullptr);
  if (now > 100000)
  {
    struct tm *ti = localtime(&now);
    int today = ti->tm_yday;
    if (runtimeDayStart != today)
    {
      // New day - reset today counters
      runtimeToday = 0;
      memset(runtimeHourly, 0, sizeof(runtimeHourly));
      runtimeDayStart = today;
    }
  }

  // Accumulate runtime continuously while heater is on
  if (config.RelayState)
  {
    if (!runtimeWasOn)
    {
      runtimeLastOn = millis();
      runtimeWasOn = true;
    }
    else
    {
      uint32_t elapsed = (millis() - runtimeLastOn) / 1000;
      if (elapsed >= 10) // accumulate every 10 seconds
      {
        runtimeToday += elapsed;
        runtimeTotal += elapsed;
        runtimeLastOn = millis();
        if (now > 100000)
        {
          struct tm *ti = localtime(&now);
          if (ti->tm_hour >= 0 && ti->tm_hour < 24)
            runtimeHourly[ti->tm_hour] += elapsed;
        }
        // Persist total periodically
        if (runtimeToday % 60 < 10)
          config.runtimeTotal = runtimeTotal;
      }
    }
  }
  else if (runtimeWasOn)
  {
    // Final accumulation when turning off
    uint32_t elapsed = (millis() - runtimeLastOn) / 1000;
    runtimeToday += elapsed;
    runtimeTotal += elapsed;
    if (now > 100000)
    {
      struct tm *ti = localtime(&now);
      if (ti->tm_hour >= 0 && ti->tm_hour < 24)
        runtimeHourly[ti->tm_hour] += elapsed;
    }
    runtimeWasOn = false;
    config.runtimeTotal = runtimeTotal;
  }

  // Relay control
  if (config.RelayState)
    pinMode(relayPin, OUTPUT);
  else
    pinMode(relayPin, INPUT);

  // Weather update
  if ((manual_weather_trigger || ((millis() - time_weather) > WEATHER_UPDATE)) && WiFi.status() == WL_CONNECTED)
  {
    manual_weather_trigger = false;
    fetchWeather();
    time_weather = millis();
  }

  delay(10);
}


