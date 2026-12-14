#ifndef WEATHER_H
#define WEATHER_H

#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>
#include "global.h"
#include "helpers.h"

// Functions from main.cpp
void serialLogPrintln(const String& s);

void fetchWeather()
{
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClient client;
  HTTPClient http;
  String url = "http://api.open-meteo.com/v1/forecast?latitude=" + String(config.latitude, 4) +
               "&longitude=" + String(config.longitude, 4) +
               "&current=temperature_2m,relative_humidity_2m,weather_code" +
               "&hourly=temperature_2m,weather_code&forecast_hours=12&temperature_unit=fahrenheit" +
               "&timezone=auto";

  Serial.println("Fetching weather: " + url);
  serialLogPrintln("Fetching weather: " + url);
  http.begin(client, url);
  int httpCode = http.GET();

  if (httpCode == 200)
  {
    String payload = http.getString();
    DynamicJsonDocument doc(3072);
    DeserializationError error = deserializeJson(doc, payload);
    if (!error)
    {
      outdoorTemp = doc["current"]["temperature_2m"] | 0.0;
      outdoorHumidity = doc["current"]["relative_humidity_2m"] | 0;
      int code = doc["current"]["weather_code"] | 0;
      outdoorCondition = weatherCodeToString(code);
      outdoorIcon = weatherCodeToIcon(code);
      
      // Extract timezone from Open-Meteo response and convert to abbreviation
      const char* tzName = doc["timezone"] | "";
      if (strlen(tzName) > 0) {
        String tzStr = String(tzName);
        
        // Map common US timezones to their abbreviations
        if (tzStr == "America/Denver") config.timezoneAbbr = "MST";
        else if (tzStr == "America/Phoenix") config.timezoneAbbr = "MST"; // Arizona doesn't observe DST
        else if (tzStr == "America/Los_Angeles") config.timezoneAbbr = "PST";
        else if (tzStr == "America/Chicago") config.timezoneAbbr = "CST";
        else if (tzStr == "America/New_York") config.timezoneAbbr = "EST";
        else if (tzStr.indexOf("Denver") >= 0 || tzStr.indexOf("Mountain") >= 0) config.timezoneAbbr = "MST";
        else if (tzStr.indexOf("Pacific") >= 0) config.timezoneAbbr = "PST";
        else if (tzStr.indexOf("Central") >= 0) config.timezoneAbbr = "CST";
        else if (tzStr.indexOf("Eastern") >= 0) config.timezoneAbbr = "EST";
        else {
          // Fallback: extract from GMT offset or use as-is
          const char* tzAbbr = doc["timezone_abbreviation"] | "";
          if (strlen(tzAbbr) > 0) {
            String abbrStr = String(tzAbbr);
            config.timezoneAbbr = abbrStr;
          } else {
            config.timezoneAbbr = "UTC";
          }
        }
      }
      
      weatherValid = true;
      time_t now = time(nullptr);
      weatherLastUpdate = String(ctime(&now));
      weatherLastUpdate.trim();

      // Hourly forecast (times are now in local timezone via timezone=auto)
      JsonArray hourly = doc["hourly"]["temperature_2m"];
      JsonArray times = doc["hourly"]["time"];
      JsonArray codes = doc["hourly"]["weather_code"];
      if (hourly.size() >= FORECAST_HOURS)
      {
        for (int i = 0; i < FORECAST_HOURS; i++)
        {
          forecastTemp[i] = hourly[i] | 0.0;
          forecastCode[i] = codes[i] | 0;
          String t = times[i] | "";
          int h = t.length() >= 13 ? t.substring(11, 13).toInt() : i;
          forecastHour[i] = h;
        }
        forecastValid = true;
      }
      Serial.printf("Weather: %.1f F, %d%%, %s\n", outdoorTemp, outdoorHumidity, outdoorCondition.c_str());
    }
  }
  else
  {
    Serial.printf("Weather HTTP error: %d\n", httpCode);
    weatherValid = false;
  }
  http.end();
}

#endif