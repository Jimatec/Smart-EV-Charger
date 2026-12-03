#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <ArduinoOTA.h>
#include <ArduinoHA.h>
#include <ModbusMaster.h>
#include <EEPROM.h>
#include <WiFiManager.h>
#include <PubSubClient.h>
#include <stdarg.h>
#include <math.h>

// =====================================================
// MODE DEBUG
// true  = debug USB, Modbus desactive
// false = mode normal, Modbus actif sur RX/TX
// =====================================================
#define DEBUG_USB false

// =====================================================
// CONSTANTES
// =====================================================
#define EEPROM_SIZE 512
#define ADDR_CONFIG 0
#define CONFIG_MARKER 0x45   // config EEPROM compatible version reapply

static const uint8_t PIN_RS485_DE = D5;   // DE + RE ensemble

const char* OTA_HOSTNAME = "wemos-ekepc2";
const uint16_t MQTT_PORT = 1883;
const char* MQTT_TOPIC_CMD = "maison/ve/consigne_amps";

// =====================================================
// CONFIGURATION PERSISTANTE
// =====================================================
struct Config {
  char mqttHost[20];
  char mqttUser[32];
  char mqttPassword[32];
  char deviceName[32];
  char modbusIdStr[8];

  char ipMode[8];      // "dhcp" ou "static"
  char localIP[16];
  char gateway[16];
  char subnet[16];
  char dns1[16];

  float savedTargetCurrentA;

  uint8_t marker;
};

Config config;
IPAddress mqttIP;

// =====================================================
// OBJETS
// =====================================================
WiFiClient netClientHA;
WiFiClient netClientCmd;
HADevice device;
HAMqtt mqtt(netClientHA, device);
PubSubClient mqttCmd(netClientCmd);

ModbusMaster node;
ESP8266WebServer server(80);
ESP8266HTTPUpdateServer httpUpdater;

// =====================================================
// ENTITES HOME ASSISTANT
// =====================================================
HASensorNumber sensorStateRaw("ekepc2_state_raw");
HASensorNumber sensorRcmuRaw("ekepc2_rcmu_raw");
HASensorNumber sensorRfidRaw("ekepc2_rfid_raw");
HASensorNumber sensorLockRaw("ekepc2_lock_raw");
HASensorNumber sensorCurrent("ekepc2_current");
HASensorNumber sensorVoltage("ekepc2_voltage");
HASensorNumber sensorPower("ekepc2_power");
HASensorNumber sensorPwm("ekepc2_pwm");
HASensorNumber sensorSwVersion("ekepc2_sw_version");

HASensorNumber sensorTargetCurrent("ekepc2_target_current");
HASensorNumber sensorAppliedCurrent("ekepc2_applied_current");
HASensorNumber sensorPwmCmd("ekepc2_pwm_cmd");
HASensorNumber sensorPwmRotary("ekepc2_pwm_rotary");

HASensor sensorStateText("ekepc2_state_text");
HASensor sensorDebug("ekepc2_debug");
HABinarySensor sensorCommOk("ekepc2_comm_ok");

// =====================================================
// TIMERS
// =====================================================
unsigned long lastPollMs = 0;
const unsigned long POLL_INTERVAL_MS = 5000;

unsigned long lastDebugHeartbeatMs = 0;
unsigned long lastMqttReconnectMs = 0;
unsigned long lastWriteMs = 0;
unsigned long lastWifiRetryMs = 0;

const unsigned long MQTT_RECONNECT_INTERVAL_MS = 5000;
const unsigned long WRITE_MIN_INTERVAL_MS = 3000;
const unsigned long WIFI_RETRY_INTERVAL_MS = 10000;

// Reapplication automatique apres boot / retour communication
bool previousCommOk = false;
bool lastHaAvailability = false;
unsigned long bootApplyMs = 0;
const unsigned long BOOT_REAPPLY_DELAY_MS = 8000;

// =====================================================
// VARIABLES LUES
// =====================================================
uint16_t reg109_pwm_cmd     = 0;
uint16_t reg140_sw_version  = 0;
uint16_t reg141_state       = 0;
uint16_t reg143_rcmu        = 0;
uint16_t reg144_rfid        = 0;
uint16_t reg145_lock        = 0;
uint16_t reg147_current     = 0;
uint16_t reg148_voltage     = 0;
uint16_t reg149_power       = 0;
uint16_t reg151_pwm_rotary  = 0;
uint16_t reg152_pwm         = 0;

// Registres diagnostic compteur externe / DLB
uint16_t reg91_meter_type   = 0;
uint16_t reg92_meter_baud   = 0;
uint16_t reg93_meter_addr   = 0;
uint16_t reg94_power_reg    = 0;
uint16_t reg95_current_reg  = 0;
uint16_t reg96_dlb_mode     = 0;

uint16_t reg159_meter_v_l1  = 0;
uint16_t reg160_meter_v_l2  = 0;
uint16_t reg161_meter_v_l3  = 0;
uint16_t reg162_meter_i     = 0;
uint16_t reg163_meter_power = 0;
uint16_t reg164_energy_hi   = 0;
uint16_t reg165_energy_lo   = 0;
uint16_t reg166_dlb_current = 0;

bool comm_ok = false;
uint8_t modbusSlaveId = 255;
bool haReady = false;

// =====================================================
// VARIABLES COMMANDE VE
// =====================================================
float targetCurrentA = 32.0f;
float lastAppliedCurrentA = -1.0f;
uint16_t lastAppliedPwmRaw = 5333;
bool pendingApply = false;

// =====================================================
// PROTOTYPES
// =====================================================
void saveConfig();

// =====================================================
// DEBUG
// =====================================================
void debugPrint(const char* msg) {
#if DEBUG_USB
  Serial.println(msg);
#else
  if (haReady) {
    sensorDebug.setValue(msg);
  }
#endif
}

void debugPrintf(const char* fmt, ...) {
  char buffer[180];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buffer, sizeof(buffer), fmt, args);
  va_end(args);

#if DEBUG_USB
  Serial.println(buffer);
#else
  if (haReady) {
    sensorDebug.setValue(buffer);
  }
#endif
}

// =====================================================
// OUTILS
// =====================================================
bool parseIP(const char* str, IPAddress& ip) {
  return ip.fromString(str);
}

void safeCopy(char* dest, const String& src, size_t size) {
  strlcpy(dest, src.c_str(), size);
}

float clampCurrent(float amps) {
  if (amps < 6.0f) amps = 6.0f;
  if (amps > 32.0f) amps = 32.0f;
  return amps;
}

uint16_t ampsToPwmRaw(float amps) {
  amps = clampCurrent(amps);
  float duty = amps / 0.6f; // IEC 61851 pour 6A a 51A
  if (duty < 0.0f) duty = 0.0f;
  if (duty > 100.0f) duty = 100.0f;
  return (uint16_t)(duty * 100.0f + 0.5f); // ex: 25.00% -> 2500
}

bool isStaticIPMode() {
  return strcmp(config.ipMode, "static") == 0;
}

bool getStaticNetConfig(IPAddress& ip, IPAddress& gw, IPAddress& mask, IPAddress& dns) {
  if (!isStaticIPMode()) {
    return false;
  }

  return parseIP(config.localIP, ip) &&
         parseIP(config.gateway, gw) &&
         parseIP(config.subnet, mask) &&
         parseIP(config.dns1, dns);
}

void saveTargetCurrent(float amps) {
  amps = clampCurrent(amps);

  if (fabs(config.savedTargetCurrentA - amps) < 0.05f) {
    return;
  }

  config.savedTargetCurrentA = amps;
  saveConfig();
  debugPrintf("Consigne sauvegardee %.1fA", amps);
}

// =====================================================
// CONFIG EEPROM
// =====================================================
void loadConfig() {
  EEPROM.get(ADDR_CONFIG, config);

  if (config.marker != CONFIG_MARKER) {
    memset(&config, 0, sizeof(config));

    strlcpy(config.mqttHost, "192.0.2.10", sizeof(config.mqttHost));
    strlcpy(config.mqttUser, "", sizeof(config.mqttUser));
    strlcpy(config.mqttPassword, "", sizeof(config.mqttPassword));
    strlcpy(config.deviceName, "EKEPC2 Wemos", sizeof(config.deviceName));
    strlcpy(config.modbusIdStr, "255", sizeof(config.modbusIdStr));

    strlcpy(config.ipMode, "dhcp", sizeof(config.ipMode));
    strlcpy(config.localIP, "192.0.2.20", sizeof(config.localIP));
    strlcpy(config.gateway, "192.0.2.1", sizeof(config.gateway));
    strlcpy(config.subnet, "255.255.255.0", sizeof(config.subnet));
    strlcpy(config.dns1, "192.0.2.1", sizeof(config.dns1));

    config.savedTargetCurrentA = 32.0f;

    config.marker = CONFIG_MARKER;
    EEPROM.put(ADDR_CONFIG, config);
    EEPROM.commit();

    debugPrint("Config par defaut chargee");
  }
}

void saveConfig() {
  config.marker = CONFIG_MARKER;
  EEPROM.put(ADDR_CONFIG, config);
  EEPROM.commit();
  debugPrint("Configuration sauvegardee");
}

void resetConfig() {
  debugPrint("Reset config WiFi + MQTT + device + reseau");

  WiFiManager wm;
  wm.resetSettings();

  memset(&config, 0, sizeof(config));
  config.marker = 0;
  EEPROM.put(ADDR_CONFIG, config);
  EEPROM.commit();
}

// =====================================================
// WIFI MANAGER
// =====================================================
void connectWifiWithPortal() {
  WiFiManager wm;
  bool shouldSaveConfig = false;

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(true);

  WiFiManagerParameter custom_mqtt_host("mqtt_host", "MQTT host", config.mqttHost, 20);
  WiFiManagerParameter custom_mqtt_user("mqtt_user", "MQTT user", config.mqttUser, 32);
  WiFiManagerParameter custom_mqtt_password("mqtt_password", "MQTT password", config.mqttPassword, 32);
  WiFiManagerParameter custom_device_name("device_name", "Nom equipement", config.deviceName, 32);
  WiFiManagerParameter custom_modbus_id("modbus_id", "Adresse Modbus", config.modbusIdStr, 8);

  WiFiManagerParameter custom_ip_mode("ip_mode", "Mode IP (dhcp/static)", config.ipMode, 8);
  WiFiManagerParameter custom_local_ip("local_ip", "IP locale", config.localIP, 16);
  WiFiManagerParameter custom_gateway("gateway", "Passerelle", config.gateway, 16);
  WiFiManagerParameter custom_subnet("subnet", "Masque", config.subnet, 16);
  WiFiManagerParameter custom_dns1("dns1", "DNS", config.dns1, 16);

  wm.addParameter(&custom_mqtt_host);
  wm.addParameter(&custom_mqtt_user);
  wm.addParameter(&custom_mqtt_password);
  wm.addParameter(&custom_device_name);
  wm.addParameter(&custom_modbus_id);

  wm.addParameter(&custom_ip_mode);
  wm.addParameter(&custom_local_ip);
  wm.addParameter(&custom_gateway);
  wm.addParameter(&custom_subnet);
  wm.addParameter(&custom_dns1);

  wm.setSaveConfigCallback([&shouldSaveConfig]() {
    shouldSaveConfig = true;
  });

  wm.setConfigPortalTimeout(180);

  if (strcmp(config.ipMode, "static") == 0) {
    IPAddress ip, gw, mask, dns;
    if (getStaticNetConfig(ip, gw, mask, dns)) {
      wm.setSTAStaticIPConfig(ip, gw, mask, dns);
      debugPrintf("WiFiManager IP statique %s", ip.toString().c_str());
    } else {
      debugPrint("Config IP statique invalide, bascule DHCP");
    }
  }

  debugPrint("Connexion WiFi / portail...");
  bool ok = wm.autoConnect("EKEPC2-Setup");

  if (!ok) {
    debugPrint("Timeout portail, reboot");
    delay(1000);
    ESP.restart();
  }

  strlcpy(config.mqttHost, custom_mqtt_host.getValue(), sizeof(config.mqttHost));
  strlcpy(config.mqttUser, custom_mqtt_user.getValue(), sizeof(config.mqttUser));
  strlcpy(config.mqttPassword, custom_mqtt_password.getValue(), sizeof(config.mqttPassword));
  strlcpy(config.deviceName, custom_device_name.getValue(), sizeof(config.deviceName));
  strlcpy(config.modbusIdStr, custom_modbus_id.getValue(), sizeof(config.modbusIdStr));

  strlcpy(config.ipMode, custom_ip_mode.getValue(), sizeof(config.ipMode));
  strlcpy(config.localIP, custom_local_ip.getValue(), sizeof(config.localIP));
  strlcpy(config.gateway, custom_gateway.getValue(), sizeof(config.gateway));
  strlcpy(config.subnet, custom_subnet.getValue(), sizeof(config.subnet));
  strlcpy(config.dns1, custom_dns1.getValue(), sizeof(config.dns1));

  if (shouldSaveConfig) {
    saveConfig();
  }

  debugPrintf("WiFi connecte, IP=%s", WiFi.localIP().toString().c_str());
  debugPrintf("Mode IP=%s", config.ipMode);
  debugPrintf("MQTT host=%s", config.mqttHost);
  debugPrintf("Device=%s", config.deviceName);
  debugPrintf("Modbus ID=%s", config.modbusIdStr);
}

// =====================================================
// OTA
// =====================================================
void setupOTA() {
  ArduinoOTA.setHostname(OTA_HOSTNAME);

  ArduinoOTA.onStart([]() {
    debugPrint("OTA start");
  });

  ArduinoOTA.onEnd([]() {
    debugPrint("OTA end");
  });

  ArduinoOTA.onError([](ota_error_t error) {
    debugPrintf("OTA error=%u", error);
  });

  ArduinoOTA.begin();
  debugPrint("OTA ready");
}

// =====================================================
// ETAT TEXTE
// =====================================================
const char* stateToText(uint16_t state) {
  switch (state) {
    case 1:  return "ready";
    case 2:  return "rfid_waiting";
    case 3:  return "vehicle_connected";
    case 4:  return "vehicle_connected";
    case 5:  return "charging";
    case 6:  return "ventilation_required";
    case 7:  return "cp_pe_short";
    case 8:  return "rcmu_fault";
    case 9:  return "diode_short";
    case 10: return "pp_disconnected";
    case 11: return "lock_fault";
    case 12: return "rfid_fault";
    case 13: return "circuit_overload_dlb";
    default: return "unknown";
  }
}

// =====================================================
// CONVERSIONS
// =====================================================
float currentFromRaw(uint16_t raw) {
  return raw / 10.0f;
}

float voltageFromRaw(uint16_t raw) {
  return raw / 10.0f;
}

float powerFromRaw(uint16_t raw) {
  return raw;
}

float pwmFromRaw(uint16_t raw) {
  float v = raw / 100.0f;
  if (v < 0.0f) v = 0.0f;
  if (v > 100.0f) v = 100.0f;
  return v;
}

uint32_t energyRaw32() {
  return ((uint32_t)reg164_energy_hi << 16) | reg165_energy_lo;
}

// =====================================================
// RS485
// =====================================================
void preTransmission() {
  digitalWrite(PIN_RS485_DE, HIGH);
}

void postTransmission() {
  digitalWrite(PIN_RS485_DE, LOW);
}

// =====================================================
// MODBUS LECTURE
// =====================================================
bool readReg(uint16_t reg, uint16_t &value) {
#if DEBUG_USB
  (void)reg;
  (void)value;
  return false;
#else
  uint8_t result = node.readHoldingRegisters(reg, 1);
  if (result == node.ku8MBSuccess) {
    value = node.getResponseBuffer(0);
    return true;
  } else {
    debugPrintf("Modbus KO reg=%u code=%u", reg, result);
    return false;
  }
#endif
}

bool readAll() {
#if DEBUG_USB
  debugPrint("DEBUG_USB actif: Modbus desactive");
  return false;
#else
  bool ok = true;

  ok &= readReg(109, reg109_pwm_cmd);
  delay(30);
  ok &= readReg(140, reg140_sw_version);
  delay(30);
  ok &= readReg(141, reg141_state);
  delay(30);
  ok &= readReg(143, reg143_rcmu);
  delay(30);
  ok &= readReg(144, reg144_rfid);
  delay(30);
  ok &= readReg(145, reg145_lock);
  delay(30);
  ok &= readReg(147, reg147_current);
  delay(30);
  ok &= readReg(148, reg148_voltage);
  delay(30);
  ok &= readReg(149, reg149_power);
  delay(30);
  ok &= readReg(151, reg151_pwm_rotary);
  delay(30);
  ok &= readReg(152, reg152_pwm);

  // Diagnostic configuration compteur externe / DLB : registres 91 a 96
  delay(30);
  ok &= readReg(91, reg91_meter_type);
  delay(30);
  ok &= readReg(92, reg92_meter_baud);
  delay(30);
  ok &= readReg(93, reg93_meter_addr);
  delay(30);
  ok &= readReg(94, reg94_power_reg);
  delay(30);
  ok &= readReg(95, reg95_current_reg);
  delay(30);
  ok &= readReg(96, reg96_dlb_mode);

  // Diagnostic registres compteur externe / DLB : registres 159 a 166
  delay(30);
  ok &= readReg(159, reg159_meter_v_l1);
  delay(30);
  ok &= readReg(160, reg160_meter_v_l2);
  delay(30);
  ok &= readReg(161, reg161_meter_v_l3);
  delay(30);
  ok &= readReg(162, reg162_meter_i);
  delay(30);
  ok &= readReg(163, reg163_meter_power);
  delay(30);
  ok &= readReg(164, reg164_energy_hi);
  delay(30);
  ok &= readReg(165, reg165_energy_lo);
  delay(30);
  ok &= readReg(166, reg166_dlb_current);

  return ok;
#endif
}

// =====================================================
// MODBUS ECRITURE
// =====================================================
bool writeReg(uint16_t reg, uint16_t value) {
#if DEBUG_USB
  debugPrintf("WRITE reg=%u value=%u", reg, value);
  return true;
#else
  uint8_t result = node.writeSingleRegister(reg, value);
  if (result == node.ku8MBSuccess) {
    debugPrintf("WRITE OK reg=%u value=%u", reg, value);
    return true;
  } else {
    debugPrintf("WRITE KO reg=%u value=%u code=%u", reg, value, result);
    return false;
  }
#endif
}

bool setEvCurrentLimit(float amps) {
  amps = clampCurrent(amps);
  uint16_t pwmRaw = ampsToPwmRaw(amps);

  bool ok = writeReg(109, pwmRaw);

  if (ok) {
    lastAppliedCurrentA = amps;
    lastAppliedPwmRaw = pwmRaw;
    debugPrintf("Consigne appliquee %.1fA => PWMraw=%u", amps, pwmRaw);
  }

  return ok;
}

// =====================================================
// MQTT COMMANDE
// =====================================================
void mqttCmdCallback(char* topic, byte* payload, unsigned int length) {
  char msg[32];
  if (length >= sizeof(msg)) {
    length = sizeof(msg) - 1;
  }

  memcpy(msg, payload, length);
  msg[length] = '\0';

  float amps = atof(msg);
  if (amps <= 0.0f) {
    debugPrintf("MQTT cmd invalide topic=%s payload=%s", topic, msg);
    return;
  }

  amps = clampCurrent(amps);
  targetCurrentA = amps;
  saveTargetCurrent(targetCurrentA);
  pendingApply = true;

  debugPrintf("MQTT cmd recue %.1fA", targetCurrentA);
}

void setupMqttCmd() {
  mqttCmd.setServer(mqttIP, MQTT_PORT);
  mqttCmd.setCallback(mqttCmdCallback);
}

void reconnectMqttCmdIfNeeded() {
  if (mqttCmd.connected()) {
    return;
  }

  unsigned long now = millis();
  if (now - lastMqttReconnectMs < MQTT_RECONNECT_INTERVAL_MS) {
    return;
  }
  lastMqttReconnectMs = now;

  String clientId = String(config.deviceName) + "-cmd";
  bool ok;

  if (strlen(config.mqttUser) > 0) {
    ok = mqttCmd.connect(clientId.c_str(), config.mqttUser, config.mqttPassword);
  } else {
    ok = mqttCmd.connect(clientId.c_str());
  }

  if (ok) {
    mqttCmd.subscribe(MQTT_TOPIC_CMD);
    debugPrintf("MQTT CMD connecte, sub=%s", MQTT_TOPIC_CMD);
  } else {
    debugPrintf("MQTT CMD echec rc=%d", mqttCmd.state());
  }
}

// =====================================================
// HOME ASSISTANT
// =====================================================
void setupHAEntities() {
  sensorSwVersion.setName("EKEPC2 Software Version");
  sensorSwVersion.setIcon("mdi:information");

  sensorStateRaw.setName("EKEPC2 State Raw");
  sensorStateRaw.setIcon("mdi:ev-station");

  sensorStateText.setName("EKEPC2 State");
  sensorStateText.setIcon("mdi:car-electric");

  sensorRcmuRaw.setName("EKEPC2 RCMU Raw");
  sensorRcmuRaw.setIcon("mdi:shield-alert");

  sensorRfidRaw.setName("EKEPC2 RFID Raw");
  sensorRfidRaw.setIcon("mdi:card-account-details");

  sensorLockRaw.setName("EKEPC2 Lock Raw");
  sensorLockRaw.setIcon("mdi:lock");

  sensorCurrent.setName("EKEPC2 Current");
  sensorCurrent.setUnitOfMeasurement("A");
  sensorCurrent.setIcon("mdi:current-ac");

  sensorVoltage.setName("EKEPC2 Voltage");
  sensorVoltage.setUnitOfMeasurement("V");
  sensorVoltage.setIcon("mdi:sine-wave");

  sensorPower.setName("EKEPC2 Power");
  sensorPower.setUnitOfMeasurement("W");
  sensorPower.setIcon("mdi:flash");

  sensorPwm.setName("EKEPC2 Output PWM");
  sensorPwm.setUnitOfMeasurement("%");
  sensorPwm.setIcon("mdi:pulse");

  sensorPwmCmd.setName("EKEPC2 PWM Command");
  sensorPwmCmd.setUnitOfMeasurement("%");
  sensorPwmCmd.setIcon("mdi:tune");

  sensorPwmRotary.setName("EKEPC2 PWM Rotary");
  sensorPwmRotary.setUnitOfMeasurement("%");
  sensorPwmRotary.setIcon("mdi:rotate-right");

  sensorTargetCurrent.setName("EKEPC2 Target Current");
  sensorTargetCurrent.setUnitOfMeasurement("A");
  sensorTargetCurrent.setIcon("mdi:target");

  sensorAppliedCurrent.setName("EKEPC2 Applied Current");
  sensorAppliedCurrent.setUnitOfMeasurement("A");
  sensorAppliedCurrent.setIcon("mdi:current-ac");

  sensorDebug.setName("EKEPC2 Debug");
  sensorDebug.setIcon("mdi:bug");

  sensorCommOk.setName("EKEPC2 Communication");
  sensorCommOk.setIcon("mdi:lan-connect");
}

void updateHAAvailability(bool available) {
#if DEBUG_USB
  (void)available;
#else
  if (!haReady) {
    return;
  }

  if (available != lastHaAvailability) {
    device.setAvailability(available);
    lastHaAvailability = available;
    debugPrintf("Disponibilite HA=%s", available ? "online" : "offline");
  }
#endif
}

void publishToHA() {
  sensorSwVersion.setValue((int32_t)reg140_sw_version);
  sensorStateRaw.setValue((int32_t)reg141_state);
  sensorStateText.setValue(stateToText(reg141_state));

  sensorRcmuRaw.setValue((int32_t)reg143_rcmu);
  sensorRfidRaw.setValue((int32_t)reg144_rfid);
  sensorLockRaw.setValue((int32_t)reg145_lock);

  sensorCurrent.setValue(currentFromRaw(reg147_current));
  sensorVoltage.setValue(voltageFromRaw(reg148_voltage));
  sensorPower.setValue(powerFromRaw(reg149_power));
  sensorPwm.setValue(pwmFromRaw(reg152_pwm));
  sensorPwmCmd.setValue(pwmFromRaw(reg109_pwm_cmd));
  sensorPwmRotary.setValue(pwmFromRaw(reg151_pwm_rotary));

  sensorTargetCurrent.setValue(targetCurrentA);

  if (lastAppliedCurrentA >= 0.0f) {
    sensorAppliedCurrent.setValue(lastAppliedCurrentA);
  }

  sensorCommOk.setState(comm_ok);
}

// =====================================================
// RECONFIG MQTT
// =====================================================
void reconnectMqttFromConfig() {
  if (!parseIP(config.mqttHost, mqttIP)) {
    debugPrint("IP MQTT invalide apres sauvegarde web");
    return;
  }

  int mbid = atoi(config.modbusIdStr);
  if (mbid < 1 || mbid > 255) {
    mbid = 255;
  }
  modbusSlaveId = (uint8_t)mbid;

  device.setName(config.deviceName);
  mqtt.begin(mqttIP, config.mqttUser, config.mqttPassword);
  lastHaAvailability = false;
  updateHAAvailability(comm_ok);

  mqttCmd.disconnect();
  setupMqttCmd();

  debugPrintf("MQTT reconfigure host=%s", config.mqttHost);
  debugPrintf("Nom equipement=%s", config.deviceName);
  debugPrintf("Adresse Modbus=%u", modbusSlaveId);
}

// =====================================================
// INTERFACE WEB
// =====================================================
String htmlHeader(const String& title) {
  String s;
  s += "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  s += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
  s += "<title>" + title + "</title>";
  s += "<style>";
  s += "body{font-family:Arial,sans-serif;max-width:760px;margin:20px auto;padding:12px;background:#f3f3f3;}";
  s += ".box{background:#fff;padding:20px;border-radius:12px;box-shadow:0 2px 8px rgba(0,0,0,.08);}";
  s += "h1{font-size:22px;margin-top:0;} h2{font-size:18px;margin-top:24px;}";
  s += "label{display:block;margin-top:12px;font-weight:bold;}";
  s += "input,select{width:100%;padding:10px;margin-top:4px;box-sizing:border-box;border:1px solid #ccc;border-radius:8px;}";
  s += "button,a.btn{display:inline-block;margin-top:18px;padding:10px 16px;border:none;border-radius:8px;background:#007bff;color:white;text-decoration:none;cursor:pointer;}";
  s += ".btn2{background:#555;margin-left:8px;}";
  s += ".info{background:#eef6ff;padding:10px;border-radius:8px;margin:10px 0;}";
  s += "</style></head><body><div class='box'>";
  return s;
}

String htmlFooter() {
  return "</div></body></html>";
}

String currentStatusText() {
#if DEBUG_USB
  return "Mode debug USB actif";
#else
  if (comm_ok) return "Communication Modbus OK";
  return "Communication Modbus KO ou non encore validee";
#endif
}

void handleRoot() {
  String page = htmlHeader("EKEPC2 - Configuration");

  page += "<h1>Configuration EKEPC2</h1>";
  page += "<div class='info'>";
  page += "IP locale: <b>" + WiFi.localIP().toString() + "</b><br>";
  page += "Mode IP: <b>" + String(config.ipMode) + "</b><br>";
  page += "MQTT: <b>" + String(config.mqttHost) + "</b><br>";
  page += "Nom: <b>" + String(config.deviceName) + "</b><br>";
  page += "Modbus ID: <b>" + String(config.modbusIdStr) + "</b><br>";
  page += "Etat com: <b>" + currentStatusText() + "</b><br>";
  page += "Etat EVSE: <b>" + String(stateToText(reg141_state)) + " (" + String(reg141_state) + ")</b><br>";
  page += "PWM commande reg109: <b>" + String(reg109_pwm_cmd) + " / " + String(pwmFromRaw(reg109_pwm_cmd), 2) + " %</b><br>";
  page += "PWM rotacteur reg151: <b>" + String(reg151_pwm_rotary) + " / " + String(pwmFromRaw(reg151_pwm_rotary), 2) + " %</b><br>";
  page += "PWM sortie reg152: <b>" + String(reg152_pwm) + " / " + String(pwmFromRaw(reg152_pwm), 2) + " %</b><br>";
  page += "Consigne cible: <b>" + String(targetCurrentA, 1) + " A</b><br>";
  page += "Consigne appliquee: <b>" + String(lastAppliedCurrentA, 1) + " A</b><br>";
  page += "Consigne sauvegardee: <b>" + String(config.savedTargetCurrentA, 1) + " A</b><br>";
  page += "PWM applique brut: <b>" + String(lastAppliedPwmRaw) + "</b><br>";
  page += "Reapplication auto: <b>boot + retour Modbus + verification reg109</b><br>";
  page += "Topic cmd: <b>" + String(MQTT_TOPIC_CMD) + "</b><br>";
  page += "MQTT CMD: <b>" + String(mqttCmd.connected() ? "connecte" : "deconnecte") + "</b><br>";
  page += "OTA web: <b><a href='/update'>/update</a></b>";
  page += "</div>";

  page += "<h2>Diagnostic configuration compteur / DLB - registres 91 a 96</h2>";
  page += "<div class='info'>";
  page += "Reg91 (brut): <b>" + String(reg91_meter_type) + "</b><br>";
  page += "Reg92 (brut): <b>" + String(reg92_meter_baud) + "</b><br>";
  page += "Reg93 (brut): <b>" + String(reg93_meter_addr) + "</b><br>";
  page += "Reg94 registre puissance compteur (brut): <b>" + String(reg94_power_reg) + "</b><br>";
  page += "Reg95 registre courant compteur (brut): <b>" + String(reg95_current_reg) + "</b><br>";
  page += "Reg96 configuration / mode DLB (brut): <b>" + String(reg96_dlb_mode) + "</b><br>";
  page += "<small>Lecture seule de diagnostic : le sketch ne modifie aucun de ces registres.</small>";
  page += "</div>";

  page += "<h2>Diagnostic registres 159 a 166</h2>";
  page += "<div class='info'>";
  page += "Reg159 tension compteur L1 (brut): <b>" + String(reg159_meter_v_l1) + "</b><br>";
  page += "Reg160 tension compteur L2 (brut): <b>" + String(reg160_meter_v_l2) + "</b><br>";
  page += "Reg161 tension compteur L3 (brut): <b>" + String(reg161_meter_v_l3) + "</b><br>";
  page += "Reg162 courant compteur (brut): <b>" + String(reg162_meter_i) + "</b><br>";
  page += "Reg163 puissance totale compteur (brut): <b>" + String(reg163_meter_power) + "</b><br>";
  page += "Reg164 energie mot haut (brut): <b>" + String(reg164_energy_hi) + "</b><br>";
  page += "Reg165 energie mot bas (brut): <b>" + String(reg165_energy_lo) + "</b><br>";
  page += "Reg164-165 energie 32 bits combinee (brut): <b>" + String(energyRaw32()) + "</b><br>";
  page += "Reg166 courant compteur DLB (brut): <b>" + String(reg166_dlb_current) + "</b><br>";
  page += "<small>Valeurs volontairement affichees en brut pour diagnostic.</small>";
  page += "</div>";

  page += "<form method='POST' action='/save'>";

  page += "<h2>MQTT</h2>";
  page += "<label>Adresse IP MQTT</label>";
  page += "<input name='mqttHost' value='" + String(config.mqttHost) + "'>";

  page += "<label>Utilisateur MQTT</label>";
  page += "<input name='mqttUser' value='" + String(config.mqttUser) + "'>";

  page += "<label>Mot de passe MQTT</label>";
  page += "<input type='password' name='mqttPassword' value='" + String(config.mqttPassword) + "'>";

  page += "<h2>Equipement</h2>";
  page += "<label>Nom equipement</label>";
  page += "<input name='deviceName' value='" + String(config.deviceName) + "'>";

  page += "<label>Adresse Modbus</label>";
  page += "<input name='modbusIdStr' value='" + String(config.modbusIdStr) + "'>";

  page += "<h2>Reseau</h2>";
  page += "<label>Mode IP</label>";
  page += "<select name='ipMode'>";
  page += "<option value='dhcp'" + String(strcmp(config.ipMode, "dhcp") == 0 ? " selected" : "") + ">DHCP</option>";
  page += "<option value='static'" + String(strcmp(config.ipMode, "static") == 0 ? " selected" : "") + ">IP fixe</option>";
  page += "</select>";

  page += "<label>IP locale</label>";
  page += "<input name='localIP' value='" + String(config.localIP) + "'>";

  page += "<label>Passerelle</label>";
  page += "<input name='gateway' value='" + String(config.gateway) + "'>";

  page += "<label>Masque</label>";
  page += "<input name='subnet' value='" + String(config.subnet) + "'>";

  page += "<label>DNS</label>";
  page += "<input name='dns1' value='" + String(config.dns1) + "'>";

  page += "<br><button type='submit'>Enregistrer</button>";
  page += "<a class='btn btn2' href='/update'>OTA Web</a>";
  page += "<a class='btn btn2' href='/reboot'>Redemarrer</a>";
  page += "<a class='btn btn2' href='/resetwifi'>Reset WiFi</a>";

  page += "</form>";
  page += htmlFooter();

  server.send(200, "text/html", page);
}

void handleSave() {
  if (server.hasArg("mqttHost")) {
    safeCopy(config.mqttHost, server.arg("mqttHost"), sizeof(config.mqttHost));
  }
  if (server.hasArg("mqttUser")) {
    safeCopy(config.mqttUser, server.arg("mqttUser"), sizeof(config.mqttUser));
  }
  if (server.hasArg("mqttPassword")) {
    safeCopy(config.mqttPassword, server.arg("mqttPassword"), sizeof(config.mqttPassword));
  }
  if (server.hasArg("deviceName")) {
    safeCopy(config.deviceName, server.arg("deviceName"), sizeof(config.deviceName));
  }
  if (server.hasArg("modbusIdStr")) {
    safeCopy(config.modbusIdStr, server.arg("modbusIdStr"), sizeof(config.modbusIdStr));
  }

  if (server.hasArg("ipMode")) {
    safeCopy(config.ipMode, server.arg("ipMode"), sizeof(config.ipMode));
  }
  if (server.hasArg("localIP")) {
    safeCopy(config.localIP, server.arg("localIP"), sizeof(config.localIP));
  }
  if (server.hasArg("gateway")) {
    safeCopy(config.gateway, server.arg("gateway"), sizeof(config.gateway));
  }
  if (server.hasArg("subnet")) {
    safeCopy(config.subnet, server.arg("subnet"), sizeof(config.subnet));
  }
  if (server.hasArg("dns1")) {
    safeCopy(config.dns1, server.arg("dns1"), sizeof(config.dns1));
  }

  if (strcmp(config.ipMode, "static") == 0) {
    IPAddress ip, gw, mask, dns;
    if (!getStaticNetConfig(ip, gw, mask, dns)) {
      String page = htmlHeader("Erreur");
      page += "<h1>Erreur configuration reseau</h1>";
      page += "<p>Mode IP fixe selectionne, mais IP/passerelle/masque/DNS invalide.</p>";
      page += "<p><a class='btn' href='/'>Retour</a></p>";
      page += htmlFooter();
      server.send(400, "text/html", page);
      return;
    }
  }

  saveConfig();
  reconnectMqttFromConfig();

  String page = htmlHeader("Sauvegarde");
  page += "<h1>Configuration sauvegardee</h1>";
  page += "<p>Les parametres ont ete enregistres.</p>";
  page += "<p><b>Note :</b> si tu as change les parametres reseau (DHCP/IP fixe), fais un redemarrage pour appliquer proprement la nouvelle IP.</p>";
  page += "<p><a class='btn' href='/'>Retour</a> <a class='btn btn2' href='/reboot'>Redemarrer maintenant</a></p>";
  page += htmlFooter();

  server.send(200, "text/html", page);
}

void handleReboot() {
  server.send(200, "text/plain", "Redemarrage...");
  delay(800);
  ESP.restart();
}

void handleResetWifi() {
  server.send(200, "text/plain", "Reset WiFi + MQTT + nom + Modbus + reseau, redemarrage...");
  delay(800);
  resetConfig();
  delay(500);
  ESP.restart();
}

void handleNotFound() {
  server.send(404, "text/plain", "Page non trouvee");
}

void setupWebServer() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/reboot", HTTP_GET, handleReboot);
  server.on("/resetwifi", HTTP_GET, handleResetWifi);
  server.onNotFound(handleNotFound);

  httpUpdater.setup(&server, "/update");

  server.begin();

  debugPrint("Serveur web demarre");
  debugPrintf("Interface web: http://%s/", WiFi.localIP().toString().c_str());
  debugPrintf("OTA web: http://%s/update", WiFi.localIP().toString().c_str());
}

// =====================================================
// WIFI WATCHDOG
// =====================================================
void ensureWifiConnected() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  unsigned long now = millis();
  if (now - lastWifiRetryMs < WIFI_RETRY_INTERVAL_MS) {
    return;
  }
  lastWifiRetryMs = now;

  debugPrint("WiFi perdu, tentative reconnexion...");
  WiFi.reconnect();
}

// =====================================================
// SETUP
// =====================================================
void setup() {
#if DEBUG_USB
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("BOOT");
#endif

  pinMode(PIN_RS485_DE, OUTPUT);
  digitalWrite(PIN_RS485_DE, LOW);

  EEPROM.begin(EEPROM_SIZE);
  loadConfig();

  targetCurrentA = clampCurrent(config.savedTargetCurrentA);
  lastAppliedCurrentA = -1.0f;
  pendingApply = true;

  connectWifiWithPortal();
  setupOTA();
  setupWebServer();

  debugPrintf("Consigne restauree au boot: %.1fA", targetCurrentA);

  if (!parseIP(config.mqttHost, mqttIP)) {
    debugPrint("IP MQTT invalide");
    while (1) {
      ArduinoOTA.handle();
      server.handleClient();
      delay(50);
    }
  }

  int mbid = atoi(config.modbusIdStr);
  if (mbid < 1 || mbid > 255) {
    mbid = 255;
  }
  modbusSlaveId = (uint8_t)mbid;

  byte mac[6];
  WiFi.macAddress(mac);
  device.setUniqueId(mac, sizeof(mac));
  device.setName(config.deviceName);
  device.setSoftwareVersion("1.6-diag-reg91-96-159-166");

  // Disponibilite commune Home Assistant :
  // - si le Wemos est hors tension, le Last Will MQTT passe les entites en indisponible
  // - si l'EKEPC2 ne repond plus en Modbus, le sketch publie aussi "offline"
  device.enableSharedAvailability();
  device.enableLastWill();
  device.setAvailability(false);
  lastHaAvailability = false;

  setupHAEntities();
  haReady = true;

  mqtt.begin(mqttIP, config.mqttUser, config.mqttPassword);
  setupMqttCmd();

#if !DEBUG_USB
  Serial.flush();
  Serial.begin(9600, SERIAL_8N1);
  delay(200);

  node.begin(modbusSlaveId, Serial);
  node.preTransmission(preTransmission);
  node.postTransmission(postTransmission);

  debugPrintf("Modbus init OK id=%u baud=9600", modbusSlaveId);

  bootApplyMs = millis();
  pendingApply = true;
  debugPrint("Boot => consigne sauvegardee programmee pour reapplication");
#else
  debugPrint("DEBUG_USB=true => moniteur actif, Modbus off");
#endif
}

// =====================================================
// LOOP
// =====================================================
void loop() {
  ArduinoOTA.handle();
  server.handleClient();

  ensureWifiConnected();

  mqtt.loop();
  reconnectMqttCmdIfNeeded();
  mqttCmd.loop();

  unsigned long now = millis();

#if DEBUG_USB
  if (now - lastDebugHeartbeatMs >= 5000) {
    lastDebugHeartbeatMs = now;

    debugPrintf("Heartbeat | WiFi=%d | MQTT_HA=%d | MQTT_CMD=%d | IP=%s",
                WiFi.status(),
                mqtt.isConnected(),
                mqttCmd.connected(),
                WiFi.localIP().toString().c_str());

    if (haReady) {
      sensorDebug.setValue("heartbeat");
      sensorCommOk.setState(false);
      sensorStateRaw.setValue((int32_t)123);
      sensorStateText.setValue("debug_mode");
      sensorCurrent.setValue(0.0f);
      sensorVoltage.setValue(0.0f);
      sensorPower.setValue(0.0f);
      sensorPwm.setValue(0.0f);
      sensorPwmCmd.setValue(0.0f);
      sensorPwmRotary.setValue(0.0f);
      sensorTargetCurrent.setValue(targetCurrentA);
      if (lastAppliedCurrentA >= 0.0f) {
        sensorAppliedCurrent.setValue(lastAppliedCurrentA);
      }
    }
  }
#else
  // Reapplication differee au boot pour laisser le temps a l'EKEPC2 de demarrer
  if (bootApplyMs > 0 && now - bootApplyMs > BOOT_REAPPLY_DELAY_MS) {
    bootApplyMs = 0;
    pendingApply = true;
    debugPrint("Delai boot termine => reapplication consigne EKEPC2");
  }

  if (pendingApply && (now - lastWriteMs >= WRITE_MIN_INTERVAL_MS)) {
    if (setEvCurrentLimit(targetCurrentA)) {
      pendingApply = false;
    }
    lastWriteMs = now;
  }

  if (now - lastPollMs >= POLL_INTERVAL_MS) {
    lastPollMs = now;

    previousCommOk = comm_ok;
    comm_ok = readAll();

    // Si l'EKEPC2 est hors tension ou ne repond plus, les entites HA passent indisponibles.
    // Si la communication revient, elles redeviennent disponibles.
    updateHAAvailability(comm_ok);

    // Si l'EKEPC2 a redemarre ou si la communication revient, on renvoie la consigne
    if (!previousCommOk && comm_ok) {
      debugPrint("Retour communication EKEPC2 => reapplication consigne");
      pendingApply = true;
    }

    // Verification de coherence : si reg109 ne correspond plus a la consigne sauvegardee, on reecrit
    if (comm_ok) {
      uint16_t expectedPwm = ampsToPwmRaw(targetCurrentA);

      if (reg109_pwm_cmd != expectedPwm) {
        debugPrintf("Reg109 different attendu=%u lu=%u => reapplication",
                    expectedPwm,
                    reg109_pwm_cmd);
        pendingApply = true;
      }
    }

    publishToHA();

    debugPrintf("Poll ok=%d state=%u cmd109=%u rot151=%u out152=%u target=%.1fA applied=%.1fA",
                comm_ok,
                reg141_state,
                reg109_pwm_cmd,
                reg151_pwm_rotary,
                reg152_pwm,
                targetCurrentA,
                lastAppliedCurrentA);
  }
#endif
}
