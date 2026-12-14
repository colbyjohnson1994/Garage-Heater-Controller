#ifndef CONFIG_H
#define CONFIG_H

#include <EEPROM.h>
#include "global.h"
#include "helpers.h"

// Config write/read implementations
void WriteConfig()
{
  Serial.println("Writing Config");
  EEPROM.write(0, 'C');
  EEPROM.write(1, 'F');
  EEPROM.write(2, 'G');

  EEPROM.write(16, config.dhcp);
  EEPROM.write(17, config.daylight);
  EEPROMWritelong(22, config.timezone);

  EEPROM.write(32, config.IP[0]);
  EEPROM.write(33, config.IP[1]);
  EEPROM.write(34, config.IP[2]);
  EEPROM.write(35, config.IP[3]);
  EEPROM.write(36, config.Netmask[0]);
  EEPROM.write(37, config.Netmask[1]);
  EEPROM.write(38, config.Netmask[2]);
  EEPROM.write(39, config.Netmask[3]);
  EEPROM.write(40, config.Gateway[0]);
  EEPROM.write(41, config.Gateway[1]);
  EEPROM.write(42, config.Gateway[2]);
  EEPROM.write(43, config.Gateway[3]);

  WriteStringToEEPROM(64, config.ssid);
  WriteStringToEEPROM(96, config.password);
  WriteStringToEEPROM(128, config.ntpServerName);

  EEPROM.write(300, config.AutoTurnOn);
  EEPROM.write(301, config.AutoTurnOff);
  EEPROM.write(302, config.TurnOnHour);
  EEPROM.write(303, config.TurnOnMinute);
  EEPROM.write(304, config.TurnOffHour);
  EEPROM.write(305, config.TurnOffMinute);
  EEPROM.write(306, config.HeatSP);
  EEPROM.write(307, config.HeatHist);
  EEPROM.write(308, config.HeatStatus);
  EEPROM.write(309, config.AdminEnabled);
  EEPROM.write(310, config.scheduleEnabled);
  EEPROMWritefloat(311, config.latitude);
  EEPROMWritefloat(315, config.longitude);
  for (int d = 0; d < 7; d++)
    EEPROMWritelong(400 + d * 4, config.scheduleHours[d]);
  EEPROMWritelong(428, config.loginHash);
  WriteStringToEEPROM(432, config.loginUser);
  WriteStringToEEPROM(320, config.DeviceName);
  WriteStringToEEPROM(460, config.zipCode);
  WriteStringToEEPROM(480, config.locationName);
  EEPROMWritelong(200, config.runtimeTotal);
  EEPROMWritefloat(214, config.heaterKW);
  EEPROMWritefloat(218, config.pricePerKWh);
  EEPROM.write(204, config.mqttEnabled);
  EEPROM.write(205, config.mqttPort & 0xFF);
  EEPROM.write(206, (config.mqttPort >> 8) & 0xFF);

  EEPROM.commit();
}

boolean ReadConfig()
{
  Serial.println("Reading Configuration");
  if (EEPROM.read(0) == 'C' && EEPROM.read(1) == 'F' && EEPROM.read(2) == 'G')
  {
    Serial.println("Configuration Found!");
    config.dhcp = EEPROM.read(16);
    config.daylight = EEPROM.read(17);
    config.timezone = EEPROMReadlong(22);

    config.IP[0] = EEPROM.read(32);
    config.IP[1] = EEPROM.read(33);
    config.IP[2] = EEPROM.read(34);
    config.IP[3] = EEPROM.read(35);
    config.Netmask[0] = EEPROM.read(36);
    config.Netmask[1] = EEPROM.read(37);
    config.Netmask[2] = EEPROM.read(38);
    config.Netmask[3] = EEPROM.read(39);
    config.Gateway[0] = EEPROM.read(40);
    config.Gateway[1] = EEPROM.read(41);
    config.Gateway[2] = EEPROM.read(42);
    config.Gateway[3] = EEPROM.read(43);

    config.ssid = ReadStringFromEEPROM(64);
    config.password = ReadStringFromEEPROM(96);
    config.ntpServerName = ReadStringFromEEPROM(128);

    config.AutoTurnOn = EEPROM.read(300);
    config.AutoTurnOff = EEPROM.read(301);
    config.TurnOnHour = EEPROM.read(302);
    config.TurnOnMinute = EEPROM.read(303);
    config.TurnOffHour = EEPROM.read(304);
    config.TurnOffMinute = EEPROM.read(305);
    config.HeatSP = EEPROM.read(306);
    config.HeatHist = EEPROM.read(307);
    config.HeatStatus = EEPROM.read(308);
    config.AdminEnabled = EEPROM.read(309);
    config.scheduleEnabled = EEPROM.read(310);
    config.latitude = EEPROMReadfloat(311);
    config.longitude = EEPROMReadfloat(315);
    for (int d = 0; d < 7; d++)
      config.scheduleHours[d] = EEPROMReadlong(400 + d * 4);
    config.loginHash = EEPROMReadlong(428);
    config.loginUser = ReadStringFromEEPROM(432);
    if (config.loginUser.length() == 0) config.loginUser = "admin";
    config.zipCode = ReadStringFromEEPROM(460);
    config.locationName = ReadStringFromEEPROM(480);
    config.runtimeTotal = EEPROMReadlong(200);
    config.heaterKW = EEPROMReadfloat(214);
    config.pricePerKWh = EEPROMReadfloat(218);
    if (config.heaterKW < 0.1 || config.heaterKW > 50) config.heaterKW = 5.0;
    if (config.pricePerKWh < 0 || config.pricePerKWh > 5) config.pricePerKWh = 0.12;
    config.mqttEnabled = EEPROM.read(204);
    config.mqttPort = EEPROM.read(205) | (EEPROM.read(206) << 8);
    if (config.mqttPort == 0 || config.mqttPort == 0xFFFF) config.mqttPort = 1883;
    if (config.loginHash == 0 || config.loginHash == 0xFFFFFFFF)
    {
      config.loginUser = "admin";
      config.loginHash = simpleHash("heater");
      Serial.println("Login credentials reset to defaults");
    }
    Serial.printf("Login user='%s' hash=%lu\n", config.loginUser.c_str(), config.loginHash);
    config.DeviceName = ReadStringFromEEPROM(320);
    return true;
  }
  else
  {
    Serial.println("Configuration NOT FOUND!!!!");
    return false;
  }
}

void ConfigureWifi()
{
  Serial.println("Configuring Wifi");
  if (config.ssid != "")
  {
    Serial.println("Connecting to " + config.ssid);
    WiFi.begin(config.ssid.c_str(), config.password.c_str());
    if (!config.dhcp)
    {
      WiFi.config(IPAddress(config.IP[0], config.IP[1], config.IP[2], config.IP[3]),
                  IPAddress(config.Gateway[0], config.Gateway[1], config.Gateway[2], config.Gateway[3]),
                  IPAddress(config.Netmask[0], config.Netmask[1], config.Netmask[2], config.Netmask[3]));
    }
  }
}

#endif