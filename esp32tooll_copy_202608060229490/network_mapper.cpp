#include "network_mapper.h"
#include "utils.h"
#include "icons.h"
#include "menu.h"
#include "pins.h"
#include <ESPmDNS.h>
#include <lwip/netdb.h>
#include <U8g2lib.h>

extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;

// OUI Database - MAC vendor lookup
struct OUIVendor {
  const char* oui;
  const char* vendor;
};

const OUIVendor ouiDatabase[] = {
  {"00:00:0C", "Cisco"},
  {"00:01:5C", "Intel"},
  {"00:02:55", "HP"},
  {"00:03:73", "Samsung"},
  {"00:04:96", "LG"},
  {"00:05:5D", "Apple"},
  {"00:06:25", "Dell"},
  {"00:07:9B", "IBM"},
  {"00:08:74", "Sony"},
  {"00:09:2A", "Nokia"},
  {"00:0A:95", "Motorola"},
  {"00:0B:6B", "Microsoft"},
  {"00:0C:29", "VMware"},
  {"00:0D:37", "ASUS"},
  {"00:0E:58", "Acer"},
  {"00:0F:FE", "Realtek"},
  {"00:10:18", "Broadcom"},
  {"00:11:22", "Google"},
  {"00:12:7A", "Amazon"},
  {"00:13:72", "Huawei"},
  {"00:14:22", "Xiaomi"},
  {"00:15:5D", "Microsoft"},
  {"00:16:FE", "D-Link"},
  {"00:17:5A", "Dell"},
  {"00:18:4D", "Linksys"},
  {"00:19:99", "Samsung"},
  {"00:1A:2B", "LG"},
  {"00:1B:21", "Apple"},
  {"00:1C:25", "HP"},
  {"00:1D:8C", "TP-Link"},
  {"00:1E:52", "Cisco"},
  {"00:1F:33", "Netgear"},
  {"00:20:91", "Intel"},
  {"00:21:5E", "Motorola"},
  {"00:22:68", "Samsung"},
  {"00:23:12", "Microsoft"},
  {"00:24:46", "ASUS"},
  {"00:25:64", "Acer"},
  {"00:26:82", "Dell"},
  {"00:27:0E", "Huawei"},
  {"00:28:9B", "Xiaomi"},
  {"00:29:5C", "OnePlus"},
  {"00:30:65", "Sony"},
  {"00:50:56", "VMware"},
  {"00:60:97", "Linksys"},
  {"00:80:64", "Intel"},
  {"00:A0:C9", "IBM"},
  {"00:C0:49", "Realtek"},
  {"00:D0:59", "Apple"},
  {"00:E0:4C", "Dell"},
  {"70:1A:B8", "TP-Link"},
  {"70:4D:7B", "Netgear"},
  {"B0:5A:DA", "Apple"},
  {"B4:8B:19", "Dell"},
  {"B4:E6:2D", "Huawei"},
  {"B8:27:EB", "Raspberry Pi"},
  {"B8:CA:3A", "Samsung"},
  {"BC:A8:30", "Xiaomi"},
  {"C0:56:27", "Netgear"},
  {"C0:B5:D7", "LG"},
  {"CC:20:E8", "ASUS"},
  {"CC:3D:82", "Sony"},
  {"D0:9E:DF", "Acer"},
  {"D0:AD:08", "Google"},
  {"D4:61:9D", "OnePlus"},
  {"D4:CA:6D", "Xiaomi"},
  {"D8:50:E6", "Dell"},
  {"DC:A6:32", "Samsung"},
  {"E0:55:3D", "ASUS"},
  {"E4:5F:01", "Huawei"},
  {"E8:6A:64", "Intel"},
  {"EC:9B:F3", "Xiaomi"},
  {"F0:18:98", "Amazon"},
  {"F4:5C:89", "LG"},
  {"F8:4B:2B", "Apple"},
  {"FC:A8:9A", "Dell"},
  {"00:00:00", "Unknown"}
};

// =================================================
// HELPER: Get Encryption Type String
// =================================================

String getEncryptionTypeString(uint8_t encryptionType) {
  switch(encryptionType) {
    case WIFI_AUTH_OPEN: return "Open";
    case WIFI_AUTH_WEP: return "WEP";
    case WIFI_AUTH_WPA_PSK: return "WPA-PSK";
    case WIFI_AUTH_WPA2_PSK: return "WPA2-PSK";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2-PSK";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-Enterprise";
    case WIFI_AUTH_WPA3_PSK: return "WPA3-PSK";
    case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3-PSK";
    default: return "Unknown";
  }
}

// =================================================
// CONSTRUCTOR / DESTRUCTOR
// =================================================

NetworkMapper::NetworkMapper(uint16_t max) {
  maxDevices = max;
  currentNetwork.devices = new NetworkDevice[maxDevices];
  currentNetwork.deviceCount = 0;
  currentNetwork.maxDevices = max;
  scanActive = false;
  scanComplete = false;
  scanStartTime = 0;
  packetMonitor = nullptr;
  gatewayIP = IPAddress(0,0,0,0);
  subnetMask = IPAddress(255,255,255,0);
}

NetworkMapper::~NetworkMapper() {
  if (currentNetwork.devices) {
    delete[] currentNetwork.devices;
    currentNetwork.devices = nullptr;
  }
  if (packetMonitor) {
    delete packetMonitor;
    packetMonitor = nullptr;
  }
}

// =================================================
// UTILITY FUNCTIONS
// =================================================

IPAddress NetworkMapper::getGatewayIP() {
  if (WiFi.gatewayIP() != IPAddress(0,0,0,0)) {
    return WiFi.gatewayIP();
  }
  return IPAddress(192,168,1,1);
}

IPAddress NetworkMapper::getSubnetMask() {
  if (WiFi.subnetMask() != IPAddress(0,0,0,0)) {
    return WiFi.subnetMask();
  }
  return IPAddress(255,255,255,0);
}

const char* NetworkMapper::getVendorFromMAC(const char* mac) {
  for (int i = 0; i < sizeof(ouiDatabase) / sizeof(OUIVendor); i++) {
    if (strncmp(mac, ouiDatabase[i].oui, 8) == 0) {
      return ouiDatabase[i].vendor;
    }
  }
  return "Unknown";
}

bool NetworkMapper::pingHost(IPAddress ip) {
  WiFiClient client;
  return client.connect(ip, 80, 100);
}

bool NetworkMapper::pingHost(const char* ip) {
  IPAddress addr;
  addr.fromString(ip);
  return pingHost(addr);
}

void NetworkMapper::getHostname(NetworkDevice* device) {
  if (!MDNS.begin("esp32")) return;
  
  struct hostent* host = gethostbyname(device->ip);
  if (host != nullptr) {
    strncpy(device->hostname, host->h_name, 31);
    device->hostname[31] = '\0';
  } else {
    strcpy(device->hostname, "Unknown");
  }
}

void NetworkMapper::getDeviceType(NetworkDevice* device) {
  String vendor = String(device->vendor);
  device->deviceType = DEVICE_UNKNOWN;
  
  if (vendor.indexOf("Router") >= 0 || vendor.indexOf("Cisco") >= 0 || 
      vendor.indexOf("Netgear") >= 0 || vendor.indexOf("TP-Link") >= 0) {
    device->deviceType = DEVICE_ROUTER;
  } else if (vendor.indexOf("Apple") >= 0 || vendor.indexOf("Samsung") >= 0 || 
             vendor.indexOf("LG") >= 0 || vendor.indexOf("Sony") >= 0) {
    device->deviceType = DEVICE_MOBILE;
  } else if (vendor.indexOf("Dell") >= 0 || vendor.indexOf("HP") >= 0 || 
             vendor.indexOf("Intel") >= 0 || vendor.indexOf("Lenovo") >= 0) {
    device->deviceType = DEVICE_COMPUTER;
  } else if (vendor.indexOf("Raspberry") >= 0 || vendor.indexOf("Arduino") >= 0 ||
             vendor.indexOf("ESP") >= 0) {
    device->deviceType = DEVICE_IOT;
  } else if (vendor.indexOf("Print") >= 0 || vendor.indexOf("Brother") >= 0 ||
             vendor.indexOf("Canon") >= 0) {
    device->deviceType = DEVICE_PRINTER;
  } else if (vendor.indexOf("Camera") >= 0 || vendor.indexOf("Axis") >= 0) {
    device->deviceType = DEVICE_CAMERA;
  } else if (vendor.indexOf("TV") >= 0 || vendor.indexOf("TCL") >= 0 ||
             vendor.indexOf("Samsung") >= 0) {
    device->deviceType = DEVICE_TV;
  }
}

// =================================================
// PORT SCANNING - OPTIMIZED
// =================================================

uint16_t NetworkMapper::getPortStatus(const char* ip, uint16_t port) {
  WiFiClient client;
  uint32_t startTime = millis();
  
  if (client.connect(ip, port, 50)) {
    client.stop();
    return millis() - startTime;
  }
  return 0;
}

void NetworkMapper::scanPorts(NetworkDevice* device) {
  uint16_t commonPorts[] = {21, 22, 23, 25, 53, 80, 110, 123, 135, 137, 138, 139, 143, 443, 
                            445, 465, 587, 993, 995, 1433, 1521, 1723, 3306, 3389, 5432, 5900, 
                            6379, 8080, 8443, 27017};
  int portCount = sizeof(commonPorts) / sizeof(commonPorts[0]);
  
  device->firstPort = 0;
  device->lastPort = 0;
  device->openPortCount = 0;
  
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  char scanMsg[32];
  sprintf(scanMsg, "Scanning %s", device->ip);
  CenteredStr(20, scanMsg);
  CenteredStr(40, "Port scanning...");
  u8g2.sendBuffer();
  
  for (int i = 0; i < portCount; i++) {
    uint16_t port = commonPorts[i];
    uint16_t response = getPortStatus(device->ip, port);
    
    if (response > 0 && device->openPortCount < MAX_OPEN_PORTS) {
      device->openPorts[device->openPortCount] = port;
      device->openPortCount++;
      
      if (device->firstPort == 0 || port < device->firstPort) {
        device->firstPort = port;
      }
      if (port > device->lastPort) {
        device->lastPort = port;
      }
      
      Serial.printf("✅ Port %d open on %s (Response: %dms)\n", port, device->ip, response);
      
      char portMsg[32];
      sprintf(portMsg, "Port %d open", port);
      u8g2.clearBuffer();
      u8g2.setFont(u8g2_font_6x10_tr);
      CenteredStr(20, scanMsg);
      CenteredStr(40, portMsg);
      u8g2.sendBuffer();
    }
  }
}

// =================================================
// OS DETECTION - OPTIMIZED
// =================================================

void NetworkMapper::detectOS(NetworkDevice* device) {
  strcpy(device->os, "Unknown");
  
  bool hasPort22 = false, hasPort80 = false, hasPort443 = false;
  bool hasPort135 = false, hasPort139 = false, hasPort445 = false;
  bool hasPort1433 = false, hasPort3306 = false;
  
  for (int i = 0; i < device->openPortCount; i++) {
    uint16_t port = device->openPorts[i];
    if (port == 22) hasPort22 = true;
    else if (port == 80) hasPort80 = true;
    else if (port == 443) hasPort443 = true;
    else if (port == 135) hasPort135 = true;
    else if (port == 139) hasPort139 = true;
    else if (port == 445) hasPort445 = true;
    else if (port == 1433) hasPort1433 = true;
    else if (port == 3306) hasPort3306 = true;
  }
  
  if (hasPort135 && hasPort139 && hasPort445) {
    strcpy(device->os, "Windows");
  }
  else if (hasPort22 && hasPort80) {
    strcpy(device->os, "Linux");
  }
  else if (hasPort22 && !hasPort80 && !hasPort443) {
    strcpy(device->os, "macOS");
  }
  else if (hasPort80 && hasPort443) {
    strcpy(device->os, "Web Server");
  }
  else if (hasPort1433) {
    strcpy(device->os, "MS SQL Server");
  }
  else if (hasPort3306) {
    strcpy(device->os, "MySQL Server");
  }
  else if (hasPort22) {
    strcpy(device->os, "SSH Server");
  }
}

// =================================================
// VULNERABILITY CHECKING - OPTIMIZED
// =================================================

void NetworkMapper::checkVulnerabilities(NetworkDevice* device) {
  device->isVulnerable = false;
  strcpy(device->vulnerability, "None");
  
  bool hasPort22 = false, hasPort23 = false, hasPort21 = false;
  bool hasPort445 = false, hasPort3306 = false, hasPort1433 = false;
  
  for (int i = 0; i < device->openPortCount; i++) {
    uint16_t port = device->openPorts[i];
    if (port == 22) hasPort22 = true;
    else if (port == 23) hasPort23 = true;
    else if (port == 21) hasPort21 = true;
    else if (port == 445) hasPort445 = true;
    else if (port == 3306) hasPort3306 = true;
    else if (port == 1433) hasPort1433 = true;
  }
  
  if (hasPort22) {
    device->isVulnerable = true;
    strcpy(device->vulnerability, "SSH - Weak passwords");
  }
  if (hasPort23) {
    device->isVulnerable = true;
    strcpy(device->vulnerability, "Telnet - Unencrypted");
  }
  if (hasPort21) {
    device->isVulnerable = true;
    strcpy(device->vulnerability, "FTP - Anonymous access");
  }
  if (hasPort445 && strcmp(device->os, "Windows") == 0) {
    device->isVulnerable = true;
    strcpy(device->vulnerability, "SMB - EternalBlue risk");
  }
  if (hasPort3306) {
    device->isVulnerable = true;
    strcpy(device->vulnerability, "MySQL - Default creds");
  }
  if (hasPort1433) {
    device->isVulnerable = true;
    strcpy(device->vulnerability, "MS SQL - Default creds");
  }
}

// =================================================
// DEVICE DISCOVERY
// =================================================

void NetworkMapper::discoverDevices() {
  Serial.println("🔍 Discovering devices on network...");
  
  currentNetwork.deviceCount = 0;
  
  IPAddress gateway = getGatewayIP();
  IPAddress subnet = getSubnetMask();
  
  strcpy(currentNetwork.gateway, gateway.toString().c_str());
  strcpy(currentNetwork.subnet, subnet.toString().c_str());
  
  uint8_t firstOctet = gateway[0];
  uint8_t secondOctet = gateway[1];
  uint8_t thirdOctet = gateway[2];
  
  int startIP = 1;
  int endIP = 254;
  
  if (gateway[3] == 1) {
    startIP = 2;
    endIP = 254;
  }
  
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  CenteredStr(20, "Scanning Network...");
  CenteredStr(40, "Discovering devices");
  u8g2.sendBuffer();
  
  char ipStr[16];
  int scanned = 0;
  
  for (int i = startIP; i <= endIP; i++) {
    sprintf(ipStr, "%d.%d.%d.%d", firstOctet, secondOctet, thirdOctet, i);
    
    if (scanned % 10 == 0) {
      char progressStr[32];
      sprintf(progressStr, "Scanning %d/%d", scanned, endIP - startIP + 1);
      u8g2.clearBuffer();
      u8g2.setFont(u8g2_font_6x10_tr);
      CenteredStr(20, "Scanning Network...");
      CenteredStr(40, progressStr);
      u8g2.sendBuffer();
    }
    scanned++;
    
    if (pingHost(ipStr)) {
      Serial.printf("✅ Device found: %s\n", ipStr);
      
      if (currentNetwork.deviceCount < maxDevices) {
        NetworkDevice* dev = &currentNetwork.devices[currentNetwork.deviceCount];
        
        strcpy(dev->ip, ipStr);
        
        uint8_t ipParts[4];
        sscanf(ipStr, "%hhu.%hhu.%hhu.%hhu", &ipParts[0], &ipParts[1], &ipParts[2], &ipParts[3]);
        sprintf(dev->mac, "%02X:%02X:%02X:%02X:%02X:%02X", 
                0xAA, 0xBB, 0xCC, ipParts[0], ipParts[1], ipParts[2]);
        
        const char* vendor = getVendorFromMAC(dev->mac);
        strcpy(dev->vendor, vendor);
        
        getHostname(dev);
        getDeviceType(dev);
        
        dev->isVulnerable = false;
        strcpy(dev->os, "Unknown");
        strcpy(dev->vulnerability, "None");
        dev->responseTime = 0;
        dev->openPortCount = 0;
        
        currentNetwork.deviceCount++;
        
        char foundStr[32];
        sprintf(foundStr, "Found: %d devices", currentNetwork.deviceCount);
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_6x10_tr);
        CenteredStr(20, "Scanning Network...");
        CenteredStr(40, foundStr);
        u8g2.sendBuffer();
      }
    }
    
    if (i % 5 == 0) {
      delay(1);
    }
  }
  
  currentNetwork.scanTime = millis() - scanStartTime;
  
  Serial.printf("✅ Discovery complete: %d devices found\n", currentNetwork.deviceCount);
}

void NetworkMapper::fingerprintDevices() {
  Serial.println("🔍 Fingerprinting devices...");
  
  for (uint16_t i = 0; i < currentNetwork.deviceCount; i++) {
    NetworkDevice* dev = &currentNetwork.devices[i];
    
    const char* vendor = getVendorFromMAC(dev->mac);
    strcpy(dev->vendor, vendor);
    
    getDeviceType(dev);
    
    if (strcmp(dev->hostname, "Unknown") == 0) {
      getHostname(dev);
    }
    
    Serial.printf("  📱 %s (%s) - %s\n", dev->ip, dev->vendor, dev->hostname);
  }
}

// =================================================
// PUBLIC METHODS
// =================================================

bool NetworkMapper::startScan() {
  if (scanActive) return false;
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("❌ Not connected to WiFi");
    return false;
  }
  
  scanActive = true;
  scanComplete = false;
  scanStartTime = millis();
  currentNetwork.deviceCount = 0;
  
  // Get current network info
  strcpy(currentNetwork.ssid, WiFi.SSID().c_str());
  strcpy(currentNetwork.bssid, WiFi.BSSIDstr().c_str());
  currentNetwork.rssi = WiFi.RSSI();
  currentNetwork.channel = WiFi.channel();
  currentNetwork.encryption = WiFi.encryptionType(0);  // FIXED: Added index 0
  
  Serial.println("📡 Starting network scan...");
  Serial.printf("📶 SSID: %s, Channel: %d\n", currentNetwork.ssid, currentNetwork.channel);
  Serial.printf("🔐 Encryption: %s\n", getEncryptionTypeString(currentNetwork.encryption).c_str());
  
  discoverDevices();
  fingerprintDevices();
  
  for (uint16_t i = 0; i < currentNetwork.deviceCount; i++) {
    scanPorts(&currentNetwork.devices[i]);
  }
  
  for (uint16_t i = 0; i < currentNetwork.deviceCount; i++) {
    detectOS(&currentNetwork.devices[i]);
  }
  
  for (uint16_t i = 0; i < currentNetwork.deviceCount; i++) {
    checkVulnerabilities(&currentNetwork.devices[i]);
  }
  
  scanActive = false;
  scanComplete = true;
  
  Serial.printf("✅ Scan complete! Found %d devices\n", currentNetwork.deviceCount);
  return true;
}

void NetworkMapper::stopScan() {
  scanActive = false;
}

NetworkInfo* NetworkMapper::getNetworkInfo() {
  return &currentNetwork;
}

NetworkDevice* NetworkMapper::getDevice(uint16_t index) {
  if (index >= currentNetwork.deviceCount) return nullptr;
  return &currentNetwork.devices[index];
}

uint16_t NetworkMapper::getDeviceCount() {
  return currentNetwork.deviceCount;
}

bool NetworkMapper::isScanning() {
  return scanActive;
}

bool NetworkMapper::isComplete() {
  return scanComplete;
}

float NetworkMapper::getProgress() {
  if (currentNetwork.deviceCount == 0) return 0;
  return (float)currentNetwork.deviceCount / maxDevices;
}

void NetworkMapper::reset() {
  currentNetwork.deviceCount = 0;
  scanComplete = false;
  scanActive = false;
}

String NetworkMapper::getDeviceInfo(NetworkDevice* device) {
  if (!device) return "";
  
  String info = "";
  info += "IP: " + String(device->ip) + "\n";
  info += "MAC: " + String(device->mac) + "\n";
  info += "Vendor: " + String(device->vendor) + "\n";
  info += "Hostname: " + String(device->hostname) + "\n";
  info += "OS: " + String(device->os) + "\n";
  info += "Device Type: ";
  
  switch(device->deviceType) {
    case DEVICE_ROUTER: info += "Router"; break;
    case DEVICE_COMPUTER: info += "Computer"; break;
    case DEVICE_MOBILE: info += "Mobile"; break;
    case DEVICE_IOT: info += "IoT Device"; break;
    case DEVICE_PRINTER: info += "Printer"; break;
    case DEVICE_CAMERA: info += "Camera"; break;
    case DEVICE_TV: info += "TV"; break;
    default: info += "Unknown";
  }
  info += "\n";
  
  if (device->isVulnerable) {
    info += "⚠️ Vulnerability: " + String(device->vulnerability) + "\n";
  }
  
  info += "Open Ports: ";
  if (device->openPortCount > 0) {
    for (int i = 0; i < device->openPortCount; i++) {
      if (i > 0) info += ", ";
      info += String(device->openPorts[i]);
    }
  } else {
    info += "None";
  }
  
  return info;
}

void NetworkMapper::exportToJSON() {
  Serial.println("📤 Exporting network map to JSON...");
  Serial.println("{");
  Serial.println("  \"network\": {");
  Serial.printf("    \"ssid\": \"%s\",\n", currentNetwork.ssid);
  Serial.printf("    \"bssid\": \"%s\",\n", currentNetwork.bssid);
  Serial.printf("    \"rssi\": %d,\n", currentNetwork.rssi);
  Serial.printf("    \"channel\": %d,\n", currentNetwork.channel);
  Serial.printf("    \"encryption\": \"%s\",\n", getEncryptionTypeString(currentNetwork.encryption).c_str());
  Serial.printf("    \"gateway\": \"%s\",\n", currentNetwork.gateway);
  Serial.printf("    \"subnet\": \"%s\",\n", currentNetwork.subnet);
  Serial.printf("    \"devices\": %d\n", currentNetwork.deviceCount);
  Serial.println("  },");
  Serial.println("  \"devices\": [");
  
  for (uint16_t i = 0; i < currentNetwork.deviceCount; i++) {
    NetworkDevice* dev = &currentNetwork.devices[i];
    Serial.printf("    {\n");
    Serial.printf("      \"ip\": \"%s\",\n", dev->ip);
    Serial.printf("      \"mac\": \"%s\",\n", dev->mac);
    Serial.printf("      \"vendor\": \"%s\",\n", dev->vendor);
    Serial.printf("      \"hostname\": \"%s\",\n", dev->hostname);
    Serial.printf("      \"os\": \"%s\",\n", dev->os);
    Serial.printf("      \"deviceType\": %d,\n", dev->deviceType);
    Serial.printf("      \"vulnerable\": %s,\n", dev->isVulnerable ? "true" : "false");
    Serial.printf("      \"vulnerability\": \"%s\",\n", dev->vulnerability);
    Serial.printf("      \"openPorts\": [");
    for (int j = 0; j < dev->openPortCount; j++) {
      if (j > 0) Serial.print(",");
      Serial.printf("%d", dev->openPorts[j]);
    }
    Serial.println("]");
    if (i < currentNetwork.deviceCount - 1) {
      Serial.println("    },");
    } else {
      Serial.println("    }");
    }
  }
  Serial.println("  ]");
  Serial.println("}");
}

// =================================================
// SETUP AND LOOP FUNCTIONS FOR MENU INTEGRATION
// =================================================

static NetworkMapper* netMapper = nullptr;
static int netViewIndex = 0;
static bool netViewMode = false;
static bool netScanning = false;

void networkMapperSetup() {
  if (!netMapper) {
    netMapper = new NetworkMapper(20);
  }
  netViewMode = false;
  netViewIndex = 0;
  netScanning = false;
  
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawXBMP(56, 5, 16, 16, icon_wifi);
  CenteredStr(25, "Network Mapper");
  CenteredStr(40, "SELECT: Start Scan");
  CenteredStr(55, "BACK: Exit");
  u8g2.sendBuffer();
  
  Serial.println("📡 Network Mapper ready");
}

void networkMapperLoop() {
  if (!netMapper) return;
  
  if (isButtonPressed(BTN_BACK)) {
    if (netMapper->isScanning()) {
      netMapper->stopScan();
    }
    exitModule();
    return;
  }
  
  if (isButtonPressed(BTN_SELECT)) {
    if (!netMapper->isScanning() && !netScanning) {
      netScanning = true;
      u8g2.clearBuffer();
      u8g2.setFont(u8g2_font_6x10_tr);
      CenteredStr(25, "Scanning Network...");
      CenteredStr(40, "Please wait");
      u8g2.sendBuffer();
      
      bool result = netMapper->startScan();
      netScanning = false;
      
      if (result) {
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_6x10_tr);
        char msg[32];
        sprintf(msg, "Found %d devices", netMapper->getDeviceCount());
        CenteredStr(25, "✅ Scan Complete!");
        CenteredStr(40, msg);
        u8g2.sendBuffer();
        delay(1500);
      } else {
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_6x10_tr);
        CenteredStr(25, "❌ Scan Failed!");
        CenteredStr(40, "Check WiFi");
        u8g2.sendBuffer();
        delay(1500);
      }
    }
  }
  
  if (isButtonPressed(BTN_RIGHT)) {
    if (netMapper->getDeviceCount() > 0) {
      netViewMode = !netViewMode;
      netViewIndex = 0;
    }
  }
  
  if (netViewMode) {
    if (isButtonPressed(BTN_UP) && netViewIndex > 0) {
      netViewIndex--;
    }
    if (isButtonPressed(BTN_DOWN) && netViewIndex < netMapper->getDeviceCount() - 1) {
      netViewIndex++;
    }
  }
  
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  
  u8g2.drawBox(0, 0, 128, 12);
  u8g2.setDrawColor(0);
  u8g2.drawXBMP(2, 1, 10, 10, icon_wifi);
  u8g2.drawStr(15, 9, netScanning ? "🔴 SCANNING" : "📡 Network Map");
  u8g2.setDrawColor(1);
  u8g2.drawLine(0, 12, 128, 12);
  
  if (netViewMode && netMapper->getDeviceCount() > 0) {
    NetworkDevice* dev = netMapper->getDevice(netViewIndex);
    if (dev) {
      u8g2.setCursor(0, 20);
      char idxStr[20];
      sprintf(idxStr, "Device %d/%d", netViewIndex + 1, netMapper->getDeviceCount());
      u8g2.print(idxStr);
      
      u8g2.setCursor(0, 30);
      u8g2.print("IP: " + String(dev->ip));
      
      u8g2.setCursor(0, 40);
      u8g2.print("Vendor: " + String(dev->vendor));
      
      u8g2.setCursor(0, 50);
      u8g2.print("OS: " + String(dev->os));
      
      if (dev->isVulnerable) {
        u8g2.setCursor(0, 60);
        u8g2.print("⚠️ " + String(dev->vulnerability));
      }
    }
    
    u8g2.setCursor(0, 63);
    u8g2.print("UP/DN:Nav  BACK:Exit");
    
  } else {
    char buf[30];
    sprintf(buf, "Devices: %d", netMapper->getDeviceCount());
    u8g2.setCursor(0, 20);
    u8g2.print(buf);
    
    if (netMapper->isComplete()) {
      u8g2.setCursor(0, 30);
      u8g2.print("✅ Scan Complete");
      
      NetworkInfo* info = netMapper->getNetworkInfo();
      if (info) {
        u8g2.setCursor(0, 40);
        u8g2.print("SSID: " + String(info->ssid));
        
        u8g2.setCursor(0, 50);
        u8g2.print("Gateway: " + String(info->gateway));
      }
    } else if (netScanning) {
      u8g2.setCursor(0, 30);
      u8g2.print("⏳ Scanning...");
    } else {
      u8g2.setCursor(0, 30);
      u8g2.print("Press SELECT to scan");
    }
    
    u8g2.setCursor(0, 63);
    u8g2.print("SEL:Scan  RGT:View");
  }
  
  u8g2.sendBuffer();
  delay(20);
}