# Garage Heater Controller Project Overview

This project is an ESP8266-based garage heater controller with a modern web UI, designed for managing home heating systems efficiently.

## Core Functionalities
- **Temperature Management:** Monitors indoor temperature using a thermistor and controls a relay based on user-defined setpoints and hysteresis.
- **Weather Integration:** Fetches real-time outdoor weather data (temperature, humidity, conditions) from the Open-Meteo API to provide context for heating needs.
- **Scheduling:** Features a weekly schedule allowing users to define specific hours of operation for each day of the week.
- **Runtime & Cost Tracking:** Tracks total and daily runtime of the heater. It calculates estimated costs based on user-provided power (kW) and electricity price per kWh.
- **Remote Control (MQTT):** Supports MQTT integration for remote monitoring and control, allowing commands like turning the heater on/off or setting temperature points via a broker.
- **Web Dashboard:** A responsive web interface provides real-time status updates, historical temperature charts, weather forecasts, and configuration pages for network settings, MQTT credentials, and device information.
- **OTA Updates:** Supports ArduinoOTA for seamless wireless firmware updates over the local network.

## Project Structure
- `src/main.cpp`: Main application logic, including server routes, heater control loops, and hardware initialization.
- `include/global.h`: Global configuration structures, constants, and shared variables.
- `include/helpers.h`: Utility functions for EEPROM management, string manipulation, and weather data processing.
- `include/Page_*.h`: HTML templates for various pages (Index, General, Network, Runtime, MQTT, Info).
- `include/Page_Style.css.h`: CSS styles for the web interface.
- `include/Page_Script.js.h`: JavaScript logic for dashboard interactions, charts, and API calls.
- `platformio.ini`: PlatformIO configuration for board settings, libraries, and OTA parameters.

## Key Hardware Components
- **ESP8266 (ESP12E/S):** The core microcontroller providing WiFi connectivity and web server capabilities.
- **Relay:** Controls the high-power garage heater.
- **Thermistor:** Provides indoor temperature readings via an analog input.
