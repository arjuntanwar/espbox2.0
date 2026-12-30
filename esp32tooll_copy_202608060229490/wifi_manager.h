#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

// WiFi credentials structure
struct WiFiCreds {
  char ssid[32];
  char password[64];
  bool valid;
};

class WiFiManager {
  private:
    WebServer* server;
    DNSServer* dnsServer;
    WiFiCreds savedCreds;
    bool apMode;
    bool connected;
    unsigned long connectTimeout;
    unsigned long startTime;
    
    String getConfigPage();
    String getSuccessPage();
    String getErrorPage();
    
    void loadCredentials();
    void saveCredentials();
    void clearCredentials();
    
  public:
    WiFiManager();
    ~WiFiManager();
    
    bool begin(const char* apSSID = "ESP32-Config", const char* apPassword = "12345678");
    void loop();
    bool isConnected();
    String getSSID();
    String getIP();
    void resetSettings();
    void startAPMode();
    void stopAPMode();
    
    void (*onConnected)();
};

void wifiManagerSetup();
void wifiManagerLoop();

#endif