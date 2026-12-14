#ifndef HANDLERS_H
#define HANDLERS_H

#include <ESP8266WebServer.h>
#include <ArduinoJson.h>
#include "global.h"
#include "helpers.h"

// Forward declaration for PAGE_MQTT (defined in Page_MQTT.h)
extern const char PAGE_MQTT[];

// Forward declarations for functions defined in main.cpp
void send_status_json();
void toggleHeaterState();
void set_setpoint();
void send_info_json();
void send_weather_json();
void send_history_json();
void send_runtime_json();
void send_backup_json();
void handle_restore();
void handle_reboot();

// MQTT handlers
extern WiFiClient mqttWifiClient;
extern PubSubClient mqtt;

// Global variables from main.cpp
extern unsigned int Rs;
extern double Vcc;
extern char serialLog[];
extern size_t serialLogPos;
#define HISTORY_SIZE 288
extern float historyIndoor[HISTORY_SIZE];
extern float historyOutdoor[HISTORY_SIZE];
extern uint32_t historyTime[HISTORY_SIZE];
extern uint16_t historyCount;
extern uint16_t historyHead;
extern uint16_t runtimeHourly[24];
extern float tempRate;
extern float avgHeatRate;
extern uint16_t heatRateSamples;
extern uint32_t shutdownAt;

// Functions from main.cpp
void serialLogPrintln(const String& s);

void send_mqtt_html()
{
  if (server.args() > 0)
  {
    config.mqttEnabled = server.hasArg("enabled");
    if (server.hasArg("broker")) config.mqttBroker = server.arg("broker");
    if (server.hasArg("port")) config.mqttPort = server.arg("port").toInt();
    if (server.hasArg("user")) config.mqttUser = server.arg("user");
    if (server.hasArg("pass") && server.arg("pass").length() > 0) config.mqttPass = server.arg("pass");
    if (server.hasArg("topic")) config.mqttTopic = server.arg("topic");
    WriteConfig();
    if (config.mqttEnabled && config.mqttBroker.length() > 0)
    {
      mqtt.setServer(config.mqttBroker.c_str(), config.mqttPort);
      mqtt.disconnect();
    }
    server.sendHeader("Location", "/mqtt.html", true);
    server.send(302, "text/plain", "");
    return;
  }
  server.send(200, "text/html", PAGE_MQTT);
}

void send_mqtt_json()
{
  String json = "{";
  json += "\"enabled\":" + String(config.mqttEnabled ? "true" : "false") + ",";
  json += "\"broker\":\"" + config.mqttBroker + "\",";
  json += "\"port\":" + String(config.mqttPort) + ",";
  json += "\"user\":\"" + config.mqttUser + "\",";
  json += "\"topic\":\"" + config.mqttTopic + "\",";
  json += "\"connected\":" + String(mqtt.connected() ? "true" : "false");
  json += "}";
  server.send(200, "application/json", json);
}

void mqttCallback(char* topic, byte* payload, unsigned int length)
{
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();
  Serial.println("MQTT: " + msg);
  if (msg == "on" || msg == "1") config.HeatStatus = true;
  else if (msg == "off" || msg == "0") config.HeatStatus = false;
  else if (msg.startsWith("sp:"))
  {
    int sp = msg.substring(3).toInt();
    if (sp >= 35 && sp <= 80) config.HeatSP = sp;
  }
  WriteConfig();
}

void mqttPublish()
{
  if (!mqtt.connected()) return;
  String j = "{\"temp\":" + String(Temp_Avg, 1);
  j += ",\"sp\":" + String(config.HeatSP);
  j += ",\"enabled\":" + String(config.HeatStatus ? "true" : "false");
  j += ",\"relay\":" + String(config.RelayState ? "true" : "false");
  j += ",\"runtime\":" + String(runtimeToday);
  j += ",\"rate\":" + String(tempRate, 2);
  j += "}";
  mqtt.publish(config.mqttTopic.c_str(), j.c_str());
}

double Thermister(int val)
{
  double V_NTC = (double)val / 1024.0;
  double R_NTC = (Rs * V_NTC) / (Vcc - V_NTC);
  R_NTC = log(R_NTC);
  double Temp = 1.0 / (0.001129148 + (0.000234125 + (0.0000000876741 * R_NTC * R_NTC)) * R_NTC);
  Temp = Temp - 273.15;
  return Temp;
}

void send_runtime_json()
{
  float todayKWh = (runtimeToday / 3600.0) * config.heaterKW;
  float totalKWh = (runtimeTotal / 3600.0) * config.heaterKW;
  float todayCost = todayKWh * config.pricePerKWh;
  float totalCost = totalKWh * config.pricePerKWh;

  String json = "{\"today\":" + String(runtimeToday);
  json += ",\"total\":" + String(runtimeTotal);
  json += ",\"todayCost\":" + String(todayCost, 2);
  json += ",\"totalCost\":" + String(totalCost, 2);
  json += ",\"heaterKW\":" + String(config.heaterKW, 1);
  json += ",\"priceKWh\":" + String(config.pricePerKWh, 2);
  json += ",\"hourly\":[";
  for (int i = 0; i < 24; i++)
  {
    if (i) json += ",";
    json += String(runtimeHourly[i]);
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void send_backup_json()
{
  String json = "{";
  json += "\"ssid\":\"" + config.ssid + "\",";
  json += "\"HeatSP\":" + String(config.HeatSP) + ",";
  json += "\"HeatHist\":" + String(config.HeatHist) + ",";
  json += "\"HeatStatus\":" + String(config.HeatStatus ? "true" : "false") + ",";
  json += "\"scheduleEnabled\":" + String(config.scheduleEnabled ? "true" : "false") + ",";
  json += "\"latitude\":" + String(config.latitude, 4) + ",";
  json += "\"longitude\":" + String(config.longitude, 4) + ",";
  json += "\"zipCode\":\"" + config.zipCode + "\",";
  json += "\"locationName\":\"" + config.locationName + "\",";
  json += "\"mqttBroker\":\"" + config.mqttBroker + "\",";
  json += "\"mqttPort\":" + String(config.mqttPort) + ",";
  json += "\"mqttTopic\":\"" + config.mqttTopic + "\",";
  json += "\"mqttEnabled\":" + String(config.mqttEnabled ? "true" : "false");
  json += "}";
  server.send(200, "application/json", json);
}

void handle_restore()
{
  if (!server.hasArg("plain")) { server.send(400, "application/json", "{\"ok\":false}"); return; }
  String body = server.arg("plain");
  DynamicJsonDocument doc(1024);
  if (deserializeJson(doc, body))
  {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"parse\"}");
    return;
  }
  if (doc.containsKey("HeatSP")) config.HeatSP = doc["HeatSP"];
  if (doc.containsKey("HeatHist")) config.HeatHist = doc["HeatHist"];
  if (doc.containsKey("HeatStatus")) config.HeatStatus = doc["HeatStatus"];
  if (doc.containsKey("scheduleEnabled")) config.scheduleEnabled = doc["scheduleEnabled"];
  if (doc.containsKey("latitude")) config.latitude = doc["latitude"];
  if (doc.containsKey("longitude")) config.longitude = doc["longitude"];
  if (doc.containsKey("zipCode")) config.zipCode = doc["zipCode"].as<String>();
  if (doc.containsKey("locationName")) config.locationName = doc["locationName"].as<String>();
  if (doc.containsKey("mqttBroker")) config.mqttBroker = doc["mqttBroker"].as<String>();
  if (doc.containsKey("mqttPort")) config.mqttPort = doc["mqttPort"];
  if (doc.containsKey("mqttTopic")) config.mqttTopic = doc["mqttTopic"].as<String>();
  if (doc.containsKey("mqttEnabled")) config.mqttEnabled = doc["mqttEnabled"];
  WriteConfig();
  server.send(200, "application/json", "{\"ok\":true}");
  delay(500);
  ESP.restart();
}

void handle_reboot()
{
  server.send(200, "application/json", "{\"ok\":true}");
  delay(500);
  ESP.restart();
}

void send_history_json()
{
  String json = "{\"indoor\":[";
  for (uint16_t i = 0; i < historyCount; i++)
  {
    uint16_t idx = (historyHead - historyCount + i + HISTORY_SIZE) % HISTORY_SIZE;
    if (i > 0) json += ",";
    json += String(historyIndoor[idx], 1);
  }
  json += "],\"outdoor\":[";
  for (uint16_t i = 0; i < historyCount; i++)
  {
    uint16_t idx = (historyHead - historyCount + i + HISTORY_SIZE) % HISTORY_SIZE;
    if (i > 0) json += ",";
    if (isnan(historyOutdoor[idx]))
      json += "null";
    else
      json += String(historyOutdoor[idx], 1);
  }
  json += "],\"times\":[";
  // Find most recent valid timestamp to anchor calculations
  uint32_t anchorTime = 0;
  int16_t anchorIdx = -1;
  for (int16_t i = historyCount - 1; i >= 0; i--)
  {
    uint16_t idx = (historyHead - historyCount + i + HISTORY_SIZE) % HISTORY_SIZE;
    if (historyTime[idx] > 100000)
    {
      anchorTime = historyTime[idx];
      anchorIdx = i;
      break;
    }
  }
  for (uint16_t i = 0; i < historyCount; i++)
  {
    if (i > 0) json += ",";
    uint32_t t = 0;
    if (anchorIdx >= 0)
    {
      // Calculate time based on position relative to anchor (5 min intervals)
      int16_t offset = i - anchorIdx;
      t = anchorTime + (offset * 300);
    }
    else
    {
      // No valid anchor, try stored time
      uint16_t idx = (historyHead - historyCount + i + HISTORY_SIZE) % HISTORY_SIZE;
      t = historyTime[idx];
    }
    if (t > 100000)
    {
      time_t tt = t;
      struct tm *ti = localtime(&tt);
      char buf[6];
      sprintf(buf, "%02d:%02d", ti->tm_hour, ti->tm_min);
      json += "\"" + String(buf) + "\"";
    }
    else
    {
      json += "null";
    }
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void send_info_json()
{
  unsigned long sec = millis() / 1000;
  unsigned long days = sec / 86400;
  unsigned long hours = (sec % 86400) / 3600;
  unsigned long mins = (sec % 3600) / 60;
  char uptimeBuf[32];
  snprintf(uptimeBuf, sizeof(uptimeBuf), "%lud %02luh %02lum", days, hours, mins);

  String json = "{";
  json += "\"version\":\"" + String(FIRMWARE_VERSION) + "\",";
  json += "\"mac\":\"" + GetMacAddress() + "\",";
  json += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
  json += "\"heap\":" + String(ESP.getFreeHeap()) + ",";
  json += "\"uptime\":\"" + String(uptimeBuf) + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

void toggleHeaterState()
{
  config.HeatStatus = !config.HeatStatus;
  WriteConfig();
  send_status_json();
  if (mqtt.connected()) mqttPublish();
}

void set_setpoint()
{
  if (server.hasArg("sp"))
  {
    int sp = server.arg("sp").toInt();
    if (sp >= 35 && sp <= 80) config.HeatSP = sp;
    if (server.hasArg("hist"))
    {
      int h = server.arg("hist").toInt();
      if (h >= 1 && h <= 10) config.HeatHist = h;
    }
    WriteConfig();
  }
  send_status_json();
}

void send_status_json()
{
  time_t now = time(nullptr);
  String timeStr = "--:--";
  if (now > 100000) {
    struct tm *ti = localtime(&now);
    
    // Format time as "9:26 PM MST"
    char buf[32];
    int hour12 = ti->tm_hour % 12;
    if (hour12 == 0) hour12 = 12;
    const char* ampm = ti->tm_hour < 12 ? "AM" : "PM";
    
    // Format date as "Wednesday July 4th, 2026"
    static const char* dayNames[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    static const char* monthNames[] = {"January", "February", "March", "April", "May", "June", 
                                        "July", "August", "September", "October", "November", "December"};
    
    int day = ti->tm_mday;
    const char* ordinalSuffix = (day % 10 == 1 && day % 100 != 11) ? "st" :
                                 (day % 10 == 2 && day % 100 != 12) ? "nd" :
                                 (day % 10 == 3 && day % 100 != 13) ? "rd" : "th";
    
    sprintf(buf, "%d:%02d %s", hour12, ti->tm_min, ampm);
    String timeLine = String(buf);
    if (config.timezoneAbbr.length() > 0) {
      timeLine += " " + config.timezoneAbbr;
    }
    
    sprintf(buf, "%s %s %d%s, %d", dayNames[ti->tm_wday], monthNames[ti->tm_mon], day, ordinalSuffix, ti->tm_year + 1900);
    String dateLine = String(buf);
    
    timeStr = timeLine + "<br>" + dateLine;
  }

  String json = "{";
  json += "\"temp\":" + String(Temp_Avg, 1) + ",";
  json += "\"sp\":" + String(config.HeatSP) + ",";
  json += "\"hist\":" + String(config.HeatHist) + ",";
  json += "\"enabled\":" + String(config.HeatStatus ? "true" : "false") + ",";
  json += "\"relay\":" + String(config.RelayState ? "true" : "false") + ",";
  json += "\"schedule\":" + String(config.scheduleEnabled ? "true" : "false") + ",";
  json += "\"outdoor\":" + String(weatherValid ? String(outdoorTemp, 1) : "null") + ",";
  json += "\"humidity\":" + String(outdoorHumidity) + ",";
  json += "\"condition\":\"" + outdoorCondition + "\",";
  json += "\"icon\":\"" + outdoorIcon + "\",";
  json += "\"time\":\"" + timeStr + "\",";
  json += "\"zip\":\"" + config.zipCode + "\",";
  json += "\"location\":\"" + config.locationName + "\",";
  json += "\"lat\":" + String(config.latitude, 4) + ",";
  json += "\"lon\":" + String(config.longitude, 4) + ",";
  json += "\"runtimeToday\":" + String(runtimeToday) + ",";
  // Estimated remaining runtime when heater is on
  // Prefer long-term average if we have enough samples
  int estMin = -1;
  float rateForEst = (heatRateSamples >= 3) ? avgHeatRate : tempRate;
  if (config.RelayState && rateForEst > 0.01)
  {
    float offTemp = config.HeatSP + config.HeatHist;
    float delta = offTemp - Temp_Avg;
    if (delta > 0)
      estMin = (int)(delta / rateForEst);
  }
  json += "\"estMin\":" + String(estMin) + ",";
  json += "\"rate\":" + String(tempRate, 2) + ",";
  json += "\"avgRate\":" + String(avgHeatRate, 2) + ",";
  json += "\"rateSamples\":" + String(heatRateSamples) + ",";
  int32_t remain = 0;
  if (shutdownAt > 0)
  {
    int32_t diff = (int32_t)(shutdownAt - millis());
    remain = (diff > 0) ? (diff / 1000) : 0;
  }
  json += "\"shutdownRemain\":" + String(remain);
  json += "}";
  server.send(200, "application/json", json);
}

void send_weather_json()
{
  String json = "{";
  json += "\"temp\":" + String(outdoorTemp, 1) + ",";
  json += "\"humidity\":" + String(outdoorHumidity) + ",";
  json += "\"condition\":\"" + outdoorCondition + "\",";
  json += "\"icon\":\"" + outdoorIcon + "\",";
  json += "\"valid\":" + String(weatherValid ? "true" : "false") + ",";
  json += "\"updated\":\"" + weatherLastUpdate + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

#endif