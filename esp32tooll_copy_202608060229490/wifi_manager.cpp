#include "wifi_manager.h"
#include "utils.h"
#include "icons.h"
#include "menu.h"
#include "pins.h"
#include <U8g2lib.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>

extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;

// SPIFFS file for WiFi credentials
#define WIFI_CRED_FILE "/wifi_creds.json"

static WiFiManager* wifiMgr = nullptr;

// =================================================
// WiFiManager Class Implementation
// =================================================

WiFiManager::WiFiManager() {
  server = nullptr;
  dnsServer = nullptr;
  apMode = false;
  connected = false;
  connectTimeout = 30000;
  startTime = 0;
  savedCreds.valid = false;
}

WiFiManager::~WiFiManager() {
  if (server) {
    server->stop();
    delete server;
    server = nullptr;
  }
  if (dnsServer) {
    dnsServer->stop();
    delete dnsServer;
    dnsServer = nullptr;
  }
}

void WiFiManager::loadCredentials() {
  if (!SPIFFS.begin(true)) {
    Serial.println("❌ SPIFFS mount failed");
    return;
  }
  
  if (!SPIFFS.exists(WIFI_CRED_FILE)) {
    Serial.println("📭 No saved WiFi credentials");
    savedCreds.valid = false;
    return;
  }
  
  File file = SPIFFS.open(WIFI_CRED_FILE, "r");
  if (!file) {
    Serial.println("❌ Failed to open credentials file");
    savedCreds.valid = false;
    return;
  }
  
  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, file);
  file.close();
  
  if (error) {
    Serial.println("❌ Failed to parse credentials JSON");
    savedCreds.valid = false;
    return;
  }
  
  const char* ssid = doc["ssid"];
  const char* password = doc["password"];
  
  if (ssid && password) {
    strncpy(savedCreds.ssid, ssid, 31);
    strncpy(savedCreds.password, password, 63);
    savedCreds.valid = true;
    Serial.printf("✅ Loaded WiFi credentials from SPIFFS\n");
    Serial.printf("   SSID: %s\n", savedCreds.ssid);
  } else {
    savedCreds.valid = false;
    Serial.println("📭 Invalid credentials in file");
  }
}

void WiFiManager::saveCredentials() {
  if (!SPIFFS.begin(true)) {
    Serial.println("❌ SPIFFS mount failed");
    return;
  }
  
  StaticJsonDocument<256> doc;
  doc["ssid"] = savedCreds.ssid;
  doc["password"] = savedCreds.password;
  doc["timestamp"] = millis();
  
  File file = SPIFFS.open(WIFI_CRED_FILE, "w");
  if (!file) {
    Serial.println("❌ Failed to open credentials file for writing");
    return;
  }
  
  if (serializeJson(doc, file) == 0) {
    Serial.println("❌ Failed to write credentials");
  } else {
    Serial.println("💾 Saved WiFi credentials to SPIFFS");
  }
  file.close();
}

void WiFiManager::clearCredentials() {
  savedCreds.valid = false;
  savedCreds.ssid[0] = '\0';
  savedCreds.password[0] = '\0';
  
  if (SPIFFS.exists(WIFI_CRED_FILE)) {
    SPIFFS.remove(WIFI_CRED_FILE);
    Serial.println("🗑️ Removed credentials file");
  }
}

String WiFiManager::getConfigPage() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 WiFi Config</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body {
      font-family: 'Segoe UI', Arial, sans-serif;
      background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      min-height: 100vh;
      display: flex;
      justify-content: center;
      align-items: center;
      padding: 20px;
    }
    .container {
      background: #fff;
      border-radius: 16px;
      padding: 40px 30px;
      max-width: 400px;
      width: 100%;
      box-shadow: 0 20px 60px rgba(0,0,0,0.3);
    }
    .logo {
      text-align: center;
      margin-bottom: 25px;
    }
    .logo .icon { font-size: 48px; display: block; }
    .logo h1 { font-size: 24px; color: #333; margin-top: 8px; }
    .logo p { font-size: 14px; color: #666; }
    .input-group { margin-bottom: 14px; }
    .input-group label {
      display: block;
      font-size: 13px;
      font-weight: 600;
      color: #555;
      margin-bottom: 4px;
    }
    .input-group input {
      width: 100%;
      padding: 12px 14px;
      border: 2px solid #e0e0e0;
      border-radius: 8px;
      font-size: 15px;
      transition: border-color 0.3s;
    }
    .input-group input:focus {
      outline: none;
      border-color: #667eea;
    }
    .input-group input::placeholder { color: #aaa; }
    .btn {
      width: 100%;
      padding: 14px;
      background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      color: #fff;
      border: none;
      border-radius: 8px;
      font-size: 16px;
      font-weight: 600;
      cursor: pointer;
      transition: transform 0.2s;
    }
    .btn:hover { transform: translateY(-2px); }
    .btn:active { transform: translateY(0); }
    .scan-btn {
      background: #28a745;
      margin-top: 5px;
    }
    .scan-btn:hover { background: #218838; }
    .footer {
      text-align: center;
      margin-top: 18px;
      font-size: 12px;
      color: #999;
    }
    .network-list {
      margin: 10px 0;
      max-height: 150px;
      overflow-y: auto;
      background: #f8f9fa;
      border-radius: 8px;
      padding: 5px;
    }
    .network-item {
      padding: 8px 12px;
      cursor: pointer;
      border-radius: 4px;
      display: flex;
      justify-content: space-between;
      align-items: center;
    }
    .network-item:hover { background: #e9ecef; }
    .network-item .signal { color: #28a745; font-size: 12px; }
    .network-item .lock { color: #ffc107; }
    .status { 
      margin-top: 10px;
      padding: 10px;
      border-radius: 6px;
      font-size: 13px;
      display: none;
    }
    .status.success { display: block; background: #d4edda; color: #155724; }
    .status.error { display: block; background: #f8d7da; color: #721c24; }
    .status.loading { display: block; background: #cce5ff; color: #004085; }
  </style>
</head>
<body>
<div class="container">
  <div class="logo">
    <span class="icon">📶</span>
    <h1>WiFi Setup</h1>
    <p>Enter your network credentials</p>
  </div>
  
  <div id="status" class="status"></div>
  
  <form id="wifiForm" onsubmit="connectWiFi(event)">
    <div class="input-group">
      <label>🔍 Network Name</label>
      <input type="text" id="ssid" placeholder="Enter WiFi SSID" required>
      <button type="button" class="btn scan-btn" onclick="scanNetworks()">📡 Scan Networks</button>
    </div>
    
    <div id="networkList" class="network-list" style="display:none;"></div>
    
    <div class="input-group">
      <label>🔑 Password</label>
      <input type="password" id="password" placeholder="Enter WiFi Password">
    </div>
    
    <button type="submit" class="btn">🚀 Connect</button>
  </form>
  
  <div class="footer">
    <span>ESP32 Multi-Tool v3.0</span><br>
    <span style="font-size:10px;color:#ccc;">Configure your WiFi connection</span>
  </div>
</div>

<script>
function showStatus(msg, type) {
  const el = document.getElementById('status');
  el.textContent = msg;
  el.className = 'status ' + type;
}

function scanNetworks() {
  showStatus('Scanning for networks...', 'loading');
  fetch('/scan')
    .then(r => r.json())
    .then(data => {
      if (data.error) {
        showStatus('Error: ' + data.error, 'error');
        return;
      }
      const list = document.getElementById('networkList');
      list.innerHTML = '';
      if (data.networks.length === 0) {
        list.innerHTML = '<div style="padding:10px;color:#666;">No networks found</div>';
        list.style.display = 'block';
        return;
      }
      data.networks.forEach(net => {
        const div = document.createElement('div');
        div.className = 'network-item';
        const lock = net.secure ? '🔒' : '🔓';
        const bars = net.rssi > -50 ? '📶' : net.rssi > -70 ? '📶' : '📶';
        div.innerHTML = `<span>${lock} ${net.ssid}</span><span>${bars}</span>`;
        div.onclick = function() {
          document.getElementById('ssid').value = net.ssid;
          list.style.display = 'none';
          showStatus('Selected: ' + net.ssid, 'success');
        };
        list.appendChild(div);
      });
      list.style.display = 'block';
      showStatus('Found ' + data.networks.length + ' networks', 'success');
    })
    .catch(() => showStatus('Failed to scan', 'error'));
}

function connectWiFi(e) {
  e.preventDefault();
  const ssid = document.getElementById('ssid').value.trim();
  const password = document.getElementById('password').value.trim();
  
  if (!ssid) {
    showStatus('Please enter a network name', 'error');
    return;
  }
  
  showStatus('Connecting to ' + ssid + '...', 'loading');
  
  fetch('/connect?ssid=' + encodeURIComponent(ssid) + '&pass=' + encodeURIComponent(password))
    .then(r => r.json())
    .then(data => {
      if (data.success) {
        showStatus('✅ Connected! Redirecting...', 'success');
        setTimeout(() => { window.location.href = '/'; }, 2000);
      } else {
        showStatus('❌ Connection failed: ' + data.message, 'error');
      }
    })
    .catch(() => showStatus('❌ Connection failed', 'error'));
}
</script>
</body>
</html>
)rawliteral";
  return html;
}

String WiFiManager::getSuccessPage() {
  return R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Connected!</title>
  <style>
    body { font-family: 'Segoe UI', Arial, sans-serif; background: linear-gradient(135deg, #28a745 0%, #20c997 100%); min-height: 100vh; display: flex; justify-content: center; align-items: center; padding: 20px; }
    .container { background: #fff; border-radius: 16px; padding: 40px 30px; max-width: 400px; width: 100%; text-align: center; box-shadow: 0 20px 60px rgba(0,0,0,0.3); }
    .icon { font-size: 64px; }
    h1 { color: #28a745; margin: 15px 0; }
    p { color: #666; }
    .btn { display: inline-block; padding: 12px 30px; background: #28a745; color: #fff; border: none; border-radius: 8px; font-size: 16px; cursor: pointer; text-decoration: none; margin-top: 15px; }
    .btn:hover { background: #218838; }
  </style>
</head>
<body>
<div class="container">
  <div class="icon">✅</div>
  <h1>Connected!</h1>
  <p>ESP32 is now connected to your WiFi network.</p>
  <p style="font-size:12px;color:#999;">You can close this page.</p>
  <a href="/" class="btn">Go to Main</a>
</div>
</body>
</html>
)rawliteral";
}

String WiFiManager::getErrorPage() {
  return R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Connection Failed</title>
  <style>
    body { font-family: 'Segoe UI', Arial, sans-serif; background: linear-gradient(135deg, #dc3545 0%, #c82333 100%); min-height: 100vh; display: flex; justify-content: center; align-items: center; padding: 20px; }
    .container { background: #fff; border-radius: 16px; padding: 40px 30px; max-width: 400px; width: 100%; text-align: center; box-shadow: 0 20px 60px rgba(0,0,0,0.3); }
    .icon { font-size: 64px; }
    h1 { color: #dc3545; margin: 15px 0; }
    p { color: #666; }
    .btn { display: inline-block; padding: 12px 30px; background: #dc3545; color: #fff; border: none; border-radius: 8px; font-size: 16px; cursor: pointer; text-decoration: none; margin-top: 15px; }
    .btn:hover { background: #c82333; }
  </style>
</head>
<body>
<div class="container">
  <div class="icon">❌</div>
  <h1>Connection Failed</h1>
  <p>Could not connect to the WiFi network.</p>
  <p style="font-size:12px;color:#999;">Please check your credentials and try again.</p>
  <a href="/" class="btn">Try Again</a>
</div>
</body>
</html>
)rawliteral";
}

bool WiFiManager::begin(const char* apSSID, const char* apPassword) {
  Serial.println("📡 WiFi Manager starting...");
  
  loadCredentials();
  
  if (savedCreds.valid) {
    Serial.printf("🔗 Attempting to connect to: %s\n", savedCreds.ssid);
    WiFi.mode(WIFI_STA);
    WiFi.begin(savedCreds.ssid, savedCreds.password);
    
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
      delay(100);
    }
    
    if (WiFi.status() == WL_CONNECTED) {
      connected = true;
      Serial.println("✅ Connected to saved WiFi!");
      Serial.printf("📶 IP: %s\n", WiFi.localIP().toString().c_str());
      return true;
    }
  }
  
  Serial.println("📡 Starting AP mode for configuration...");
  startAPMode();
  
  return false;
}

void WiFiManager::startAPMode() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP("ESP32-Config", "12345678");
  
  if (!server) {
    server = new WebServer(80);
  }
  if (!dnsServer) {
    dnsServer = new DNSServer();
  }
  
  dnsServer->start(53, "*", WiFi.softAPIP());
  
  server->on("/", [this]() {
    server->send(200, "text/html", getConfigPage());
  });
  
  server->on("/scan", [this]() {
    WiFi.mode(WIFI_STA);
    WiFi.scanDelete();
    int n = WiFi.scanNetworks();
    
    String json = "{\"networks\":[";
    for (int i = 0; i < n && i < 20; i++) {
      if (i > 0) json += ",";
      json += "{";
      json += "\"ssid\":\"" + WiFi.SSID(i) + "\",";
      json += "\"rssi\":" + String(WiFi.RSSI(i)) + ",";
      json += "\"secure\":" + String(WiFi.encryptionType(i) != WIFI_AUTH_OPEN ? "true" : "false");
      json += "}";
    }
    json += "]}";
    server->send(200, "application/json", json);
    WiFi.mode(WIFI_AP);
  });
  
  server->on("/connect", [this]() {
    String ssid = server->arg("ssid");
    String password = server->arg("pass");
    
    if (ssid.length() == 0) {
      server->send(200, "application/json", "{\"success\":false,\"message\":\"SSID required\"}");
      return;
    }
    
    strncpy(savedCreds.ssid, ssid.c_str(), 31);
    strncpy(savedCreds.password, password.c_str(), 63);
    savedCreds.valid = true;
    saveCredentials();
    
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), password.c_str());
    
    unsigned long start = millis();
    bool connected = false;
    while (millis() - start < 20000) {
      if (WiFi.status() == WL_CONNECTED) {
        connected = true;
        break;
      }
      delay(100);
    }
    
    if (connected) {
      this->connected = true;
      server->send(200, "application/json", "{\"success\":true,\"message\":\"Connected\"}");
      delay(1000);
      stopAPMode();
      if (onConnected) onConnected();
    } else {
      server->send(200, "application/json", "{\"success\":false,\"message\":\"Connection failed\"}");
    }
  });
  
  server->begin();
  apMode = true;
  
  Serial.println("✅ AP Mode Started");
  Serial.printf("📡 SSID: ESP32-Config\n");
  Serial.printf("🔑 Password: 12345678\n");
  Serial.printf("🌐 IP: %s\n", WiFi.softAPIP().toString().c_str());
}

void WiFiManager::stopAPMode() {
  if (server) {
    server->stop();
    delete server;
    server = nullptr;
  }
  if (dnsServer) {
    dnsServer->stop();
    delete dnsServer;
    dnsServer = nullptr;
  }
  apMode = false;
  Serial.println("⏹️ AP Mode stopped");
}

void WiFiManager::loop() {
  if (apMode && server) {
    dnsServer->processNextRequest();
    server->handleClient();
  }
}

bool WiFiManager::isConnected() {
  if (WiFi.status() == WL_CONNECTED) {
    connected = true;
    return true;
  }
  connected = false;
  return false;
}

String WiFiManager::getSSID() {
  return String(WiFi.SSID());
}

String WiFiManager::getIP() {
  return WiFi.localIP().toString();
}

void WiFiManager::resetSettings() {
  clearCredentials();
  connected = false;
  Serial.println("🔄 WiFi settings reset");
}

// =================================================
// MENU INTEGRATION FUNCTIONS
// =================================================

static int wifiManagerMenuIndex = 0;

void wifiManagerSetup() {
  if (!wifiMgr) {
    wifiMgr = new WiFiManager();
  }
  
  wifiManagerMenuIndex = 0;
  
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawXBMP(56, 5, 16, 16, icon_wifi);
  CenteredStr(20, "WiFi Manager");
  
  if (wifiMgr->isConnected()) {
    CenteredStr(35, "✅ Connected");
    String ipText = "IP: " + wifiMgr->getIP();
    CenteredStr(45, ipText.c_str());
    // FIX: Convert String to const char* using c_str()
    String ssidText = "SSID: " + wifiMgr->getSSID();
    CenteredStr(55, ssidText.c_str());
  } else {
    CenteredStr(35, "❌ Not Connected");
    CenteredStr(45, "SELECT: Setup WiFi");
    CenteredStr(55, "RIGHT: Reset Settings");
  }
  
  u8g2.sendBuffer();
  
  if (!wifiMgr->isConnected()) {
    wifiMgr->begin();
  }
}

void wifiManagerLoop() {
  if (!wifiMgr) return;
  
  wifiMgr->loop();
  wifiMgr->isConnected();
  
  if (isButtonPressed(BTN_BACK)) {
    exitModule();
    return;
  }
  
  if (isButtonPressed(BTN_SELECT)) {
    if (!wifiMgr->isConnected()) {
      wifiMgr->startAPMode();
      
      u8g2.clearBuffer();
      u8g2.setFont(u8g2_font_6x10_tr);
      u8g2.drawXBMP(56, 5, 16, 16, icon_wifi);
      CenteredStr(20, "📡 AP Mode Active");
      CenteredStr(35, "Connect to ESP32-Config");
      CenteredStr(50, "Open browser to:");
      CenteredStr(60, WiFi.softAPIP().toString().c_str());
      u8g2.sendBuffer();
      delay(3000);
    }
  }
  
  if (isButtonPressed(BTN_RIGHT)) {
    if (wifiMgr->isConnected()) {
      u8g2.clearBuffer();
      u8g2.setFont(u8g2_font_6x10_tr);
      CenteredStr(25, "Disconnect?");
      CenteredStr(40, "SEL: Yes  BACK: No");
      u8g2.sendBuffer();
      
      bool waiting = true;
      while (waiting) {
        if (isButtonPressed(BTN_SELECT)) {
          WiFi.disconnect();
          wifiMgr->resetSettings();
          waiting = false;
          u8g2.clearBuffer();
          CenteredStr(30, "✅ Disconnected");
          u8g2.sendBuffer();
          delay(1000);
        }
        if (isButtonPressed(BTN_BACK)) {
          waiting = false;
        }
        delay(20);
      }
    }
  }
  
  // Display status - FIX: All Strings converted to const char*
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawXBMP(56, 5, 16, 16, icon_wifi);
  
  if (wifiMgr->isConnected()) {
    CenteredStr(20, "✅ WiFi Connected");
    String ipText = "IP: " + wifiMgr->getIP();
    CenteredStr(35, ipText.c_str());
    String ssidText = "SSID: " + wifiMgr->getSSID();
    CenteredStr(45, ssidText.c_str());
    CenteredStr(60, "RGT: Disconnect");
  } else {
    CenteredStr(25, "❌ Not Connected");
    CenteredStr(40, "SEL: Setup WiFi");
    CenteredStr(55, "BACK: Exit");
  }
  
  u8g2.sendBuffer();
  delay(20);
}