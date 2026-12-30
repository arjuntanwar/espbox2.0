#ifndef NETWORK_MAPPER_H
#define NETWORK_MAPPER_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include "packet_monitor.h"

// Device types
#define DEVICE_UNKNOWN 0
#define DEVICE_ROUTER 1
#define DEVICE_COMPUTER 2
#define DEVICE_MOBILE 3
#define DEVICE_IOT 4
#define DEVICE_PRINTER 5
#define DEVICE_CAMERA 6
#define DEVICE_TV 7

// Max open ports to store (reduced for memory)
#define MAX_OPEN_PORTS 32

// Device information structure - OPTIMIZED
struct NetworkDevice {
  char ip[16];
  char mac[18];
  char hostname[32];
  char vendor[24];
  uint8_t deviceType;
  uint16_t openPorts[MAX_OPEN_PORTS];  // Store only open ports
  uint8_t openPortCount;              // Number of open ports
  uint16_t firstPort;
  uint16_t lastPort;
  char os[32];
  bool isVulnerable;
  char vulnerability[64];
  uint16_t responseTime;
};

// Network information structure
struct NetworkInfo {
  char ssid[33];
  char bssid[18];
  int8_t rssi;
  uint8_t channel;
  uint8_t encryption;
  NetworkDevice* devices;
  uint16_t deviceCount;
  uint16_t maxDevices;
  char gateway[16];
  char subnet[16];
  uint32_t scanTime;
};

class NetworkMapper {
  private:
    NetworkInfo currentNetwork;
    uint16_t maxDevices;
    bool scanActive;
    bool scanComplete;
    PacketMonitor* packetMonitor;
    IPAddress gatewayIP;
    IPAddress subnetMask;
    uint32_t scanStartTime;
    
    void discoverDevices();
    void fingerprintDevices();
    void scanPorts(NetworkDevice* device);
    void detectOS(NetworkDevice* device);
    void checkVulnerabilities(NetworkDevice* device);
    
    bool pingHost(IPAddress ip);
    bool pingHost(const char* ip);
    uint16_t getPortStatus(const char* ip, uint16_t port);
    const char* getVendorFromMAC(const char* mac);
    IPAddress getGatewayIP();
    IPAddress getSubnetMask();
    void getHostname(NetworkDevice* device);
    void getDeviceType(NetworkDevice* device);
    
  public:
    NetworkMapper(uint16_t max = 20);  // Reduced default
    ~NetworkMapper();
    
    bool startScan();
    void stopScan();
    NetworkInfo* getNetworkInfo();
    NetworkDevice* getDevice(uint16_t index);
    uint16_t getDeviceCount();
    bool isScanning();
    bool isComplete();
    float getProgress();
    void reset();
    
    void generateNetworkMap();
    void exportToJSON();
    String getDeviceInfo(NetworkDevice* device);
};

void networkMapperSetup();
void networkMapperLoop();

#endif