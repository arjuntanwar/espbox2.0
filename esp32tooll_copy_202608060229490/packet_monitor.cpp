#include "packet_monitor.h"
#include "utils.h"
#include "icons.h"
#include "menu.h"
#include "pins.h"

extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;

// Static instance for callback
static PacketMonitor* monitorInstance = nullptr;

// =================================================
// HELPER FUNCTION - FIX 2: Added getPacketType
// =================================================

String getPacketType(PacketData* pkt) {
  if (!pkt) return "Unknown";
  
  switch(pkt->type) {
    case 0: // Management
      switch(pkt->subtype) {
        case 0x80: return "Beacon";
        case 0x40: return "ProbeReq";
        case 0x50: return "ProbeResp";
        case 0xC0: return "Deauth";
        case 0xA0: return "Disassoc";
        case 0xD0: return "Action";
        default: return "Mgmt";
      }
    case 1: return "Control";
    case 2: return "Data";
    default: return "Unknown";
  }
}

// =================================================
// PACKET MONITOR IMPLEMENTATION
// =================================================

PacketMonitor::PacketMonitor(uint16_t size) {
  bufferSize = size;
  packetBuffer = new PacketData[bufferSize];
  packetCount = 0;
  packetIndex = 0;
  currentFilter = PROTO_ALL;
  captureActive = false;
  filterEnabled = false;
  totalPackets = 0;
  filteredPackets = 0;
  monitorInstance = this;
}

PacketMonitor::~PacketMonitor() {
  if (packetBuffer) {
    delete[] packetBuffer;
    packetBuffer = nullptr;
  }
}

bool PacketMonitor::startCapture() {
  if (captureActive) return true;
  
  Serial.println("📡 Starting Packet Capture...");
  
  WiFi.mode(WIFI_MODE_STA);
  WiFi.disconnect();
  delay(100);
  
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_promiscuous_rx_cb(&PacketMonitor::packetCallback);
  
  captureActive = true;
  totalPackets = 0;
  filteredPackets = 0;
  packetCount = 0;
  packetIndex = 0;
  
  Serial.println("✅ Packet Capture Started!");
  return true;
}

void PacketMonitor::stopCapture() {
  if (!captureActive) return;
  
  Serial.println("⏹️ Stopping Packet Capture...");
  
  esp_wifi_set_promiscuous_rx_cb(nullptr);
  esp_wifi_set_promiscuous(false);
  captureActive = false;
  
  Serial.printf("📊 Captured: %d packets\n", totalPackets);
}

void PacketMonitor::clearBuffer() {
  packetCount = 0;
  packetIndex = 0;
  totalPackets = 0;
  filteredPackets = 0;
}

void PacketMonitor::setFilter(ProtocolFilter filter) {
  currentFilter = filter;
  filterEnabled = true;
}

void PacketMonitor::enableFilter(bool enable) {
  filterEnabled = enable;
}

bool PacketMonitor::shouldStorePacket(const PacketData& packet) {
  if (!filterEnabled || currentFilter == PROTO_ALL) return true;
  
  switch(currentFilter) {
    case PROTO_BEACON:
      return (packet.type == 0 && packet.subtype == 0x80);
    case PROTO_DATA:
      return (packet.type == 2);
    case PROTO_PROBE_REQ:
      return (packet.type == 0 && packet.subtype == 0x40);
    case PROTO_PROBE_RESP:
      return (packet.type == 0 && packet.subtype == 0x50);
    case PROTO_DEAUTH:
      return (packet.type == 0 && packet.subtype == 0xC0);
    case PROTO_DISASSOC:
      return (packet.type == 0 && packet.subtype == 0xA0);
    case PROTO_ACTION:
      return (packet.type == 0 && packet.subtype == 0xD0);
    default:
      return true;
  }
}

String PacketMonitor::macToString(const uint8_t* mac) {
  char buf[18];
  sprintf(buf, "%02X:%02X:%02X:%02X:%02X:%02X",
          mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  return String(buf);
}

void PacketMonitor::decodeBeacon(const uint8_t* payload, uint16_t len, PacketData* packet) {
  uint16_t offset = 12;
  
  while (offset + 2 < len) {
    uint8_t tag = payload[offset];
    uint8_t tagLen = payload[offset + 1];
    
    if (tag == 0 && tagLen > 0 && tagLen <= 32) {
      char ssid[33];
      memcpy(ssid, &payload[offset + 2], tagLen);
      ssid[tagLen] = '\0';
      packet->ssid = String(ssid);
      if (packet->ssid.length() == 0) packet->ssid = "<Hidden>";
      break;
    }
    offset += 2 + tagLen;
    if (offset >= len) break;
  }
}

void PacketMonitor::decodeProbeReq(const uint8_t* payload, uint16_t len, PacketData* packet) {
  uint16_t offset = 0;
  while (offset + 2 < len) {
    uint8_t tag = payload[offset];
    uint8_t tagLen = payload[offset + 1];
    
    if (tag == 0 && tagLen > 0 && tagLen <= 32) {
      char ssid[33];
      memcpy(ssid, &payload[offset + 2], tagLen);
      ssid[tagLen] = '\0';
      packet->ssid = String(ssid);
      if (packet->ssid.length() == 0) packet->ssid = "<Broadcast>";
      break;
    }
    offset += 2 + tagLen;
    if (offset >= len) break;
  }
}

void PacketMonitor::decodeDeauth(const uint8_t* payload, uint16_t len, PacketData* packet) {
  if (len >= 2) {
    uint16_t reason = payload[0] | (payload[1] << 8);
    String reasonStr;
    switch(reason) {
      case 1: reasonStr = "Unspecified"; break;
      case 2: reasonStr = "Previous auth no longer valid"; break;
      case 3: reasonStr = "Deauthenticated because sending station is leaving"; break;
      case 4: reasonStr = "Disassociated due to inactivity"; break;
      case 5: reasonStr = "Disassociated because AP is unable to handle all stations"; break;
      case 6: reasonStr = "Class 2 frame received from nonauthenticated station"; break;
      case 7: reasonStr = "Class 3 frame received from nonassociated station"; break;
      case 8: reasonStr = "Disassociated because sending station is leaving"; break;
      case 9: reasonStr = "Station requesting (re)association is not authenticated"; break;
      default: reasonStr = "Unknown (" + String(reason) + ")";
    }
    packet->info = "Reason: " + reasonStr;
  }
}

// =================================================
// FIX 1: Changed 'type' to 'pktType' to avoid shadowing
// =================================================

void PacketMonitor::packetCallback(void* buf, wifi_promiscuous_pkt_type_t type) {
  if (!monitorInstance || !monitorInstance->captureActive) return;
  
  wifi_promiscuous_pkt_t* pkt = (wifi_promiscuous_pkt_t*)buf;
  monitorInstance->totalPackets++;
  
  uint8_t* payload = pkt->payload;
  uint16_t len = pkt->rx_ctrl.sig_len;
  
  if (len < 24) return;
  
  uint16_t frameCtrl = payload[0] | (payload[1] << 8);
  uint8_t pktType = (frameCtrl >> 2) & 0x03;      // <-- FIX: renamed to pktType
  uint8_t subtype = (frameCtrl >> 4) & 0x0F;
  
  PacketData newPacket;
  newPacket.type = pktType;                        // <-- FIX: use pktType
  newPacket.subtype = subtype;
  newPacket.channel = pkt->rx_ctrl.channel;
  newPacket.rssi = pkt->rx_ctrl.rssi;
  newPacket.timestamp = millis();
  newPacket.ssid = "";
  newPacket.info = "";
  newPacket.decoded = false;
  
  uint8_t* addr1 = &payload[4];
  uint8_t* addr2 = &payload[10];
  uint8_t* addr3 = &payload[16];
  
  monitorInstance->macToString(addr2).toCharArray(newPacket.source_mac, 18);
  monitorInstance->macToString(addr1).toCharArray(newPacket.dest_mac, 18);
  monitorInstance->macToString(addr3).toCharArray(newPacket.bssid_mac, 18);
  
  if (pktType == 0) {
    switch(subtype) {
      case 0x80:
        newPacket.ssid = "BEACON";
        if (len > 36) {
          monitorInstance->decodeBeacon(&payload[24], len - 24, &newPacket);
        }
        break;
      case 0x40:
        newPacket.ssid = "PROBE_REQ";
        if (len > 24) {
          monitorInstance->decodeProbeReq(&payload[24], len - 24, &newPacket);
        }
        break;
      case 0x50:
        newPacket.ssid = "PROBE_RESP";
        break;
      case 0xC0:
        newPacket.ssid = "DEAUTH";
        if (len > 24) {
          monitorInstance->decodeDeauth(&payload[24], len - 24, &newPacket);
        }
        break;
      case 0xA0:
        newPacket.ssid = "DISASSOC";
        break;
      case 0xD0:
        newPacket.ssid = "ACTION";
        break;
      default:
        char tmp[16];
        sprintf(tmp, "MGMT_%02X", subtype);
        newPacket.ssid = String(tmp);
    }
  } else if (pktType == 1) {
    newPacket.ssid = "CTRL";
  } else if (pktType == 2) {
    newPacket.ssid = "DATA";
    if (len > 24) {
      uint8_t* data = &payload[24];
      uint16_t dataLen = len - 24;
      
      if (dataLen > 10) {
        if (data[0] == 'G' && data[1] == 'E' && data[2] == 'T') {
          newPacket.info = "HTTP GET";
        } else if (data[0] == 'P' && data[1] == 'O' && data[2] == 'S' && data[3] == 'T') {
          newPacket.info = "HTTP POST";
        } else if (data[0] == 'H' && data[1] == 'T' && data[2] == 'T' && data[3] == 'P') {
          newPacket.info = "HTTP Response";
        }
      }
    }
  }
  
  if (monitorInstance->shouldStorePacket(newPacket)) {
    uint16_t idx = monitorInstance->packetCount % monitorInstance->bufferSize;
    monitorInstance->packetBuffer[idx] = newPacket;
    monitorInstance->packetCount++;
    monitorInstance->filteredPackets++;
  }
}

// =================================================
// PUBLIC METHODS
// =================================================

PacketData* PacketMonitor::getPacket(uint16_t index) {
  if (index >= packetCount) return nullptr;
  uint16_t idx = index % bufferSize;
  return &packetBuffer[idx];
}

uint16_t PacketMonitor::getPacketCount() {
  return packetCount;
}

uint32_t PacketMonitor::getTotalPackets() {
  return totalPackets;
}

uint32_t PacketMonitor::getFilteredPackets() {
  return filteredPackets;
}

bool PacketMonitor::isActive() {
  return captureActive;
}

String PacketMonitor::getPacketInfo(uint16_t index) {
  PacketData* pkt = getPacket(index);
  if (!pkt) return "Invalid";
  
  String info = "Type: ";
  switch(pkt->type) {
    case 0: info += "Management"; break;
    case 1: info += "Control"; break;
    case 2: info += "Data"; break;
    default: info += "Unknown";
  }
  
  info += " | Subtype: 0x" + String(pkt->subtype, HEX);
  info += " | CH: " + String(pkt->channel);
  info += " | RSSI: " + String(pkt->rssi) + "dBm";
  
  if (pkt->ssid.length() > 0) {
    info += " | SSID: " + pkt->ssid;
  }
  
  return info;
}

String PacketMonitor::getPacketSummary(uint16_t index) {
  PacketData* pkt = getPacket(index);
  if (!pkt) return "";
  
  String summary = "";
  
  switch(pkt->type) {
    case 0: summary += "📡 "; break;
    case 1: summary += "🎮 "; break;
    case 2: summary += "📦 "; break;
    default: summary += "❓ ";
  }
  
  if (pkt->ssid.length() > 0 && pkt->ssid != "DATA") {
    if (pkt->ssid.length() > 12) {
      summary += pkt->ssid.substring(0, 10) + "..";
    } else {
      summary += pkt->ssid;
    }
  } else {
    summary += getPacketType(pkt);  // <-- FIX 2: Now declared
  }
  
  summary += " | ";
  summary += String(pkt->rssi) + "dBm";
  
  return summary;
}

// =================================================
// SETUP AND LOOP FUNCTIONS FOR MENU INTEGRATION
// =================================================

static PacketMonitor* packetMon = nullptr;
static int packetMenuIndex = 0;
static bool packetViewMode = false;
static int packetViewIndex = 0;

void packetMonitorSetup() {
  if (!packetMon) {
    packetMon = new PacketMonitor(100);
  }
  packetMenuIndex = 0;
  packetViewMode = false;
  packetViewIndex = 0;
  
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawXBMP(56, 5, 16, 16, icon_wifi);
  CenteredStr(25, "Packet Monitor");
  CenteredStr(40, "SELECT: Start/Stop");
  CenteredStr(55, "BACK: Exit");
  u8g2.sendBuffer();
}

void packetMonitorLoop() {
  if (isButtonPressed(BTN_BACK)) {
    if (packetMon && packetMon->isActive()) {
      packetMon->stopCapture();
    }
    exitModule();
    return;
  }
  
  if (!packetMon) return;
  
  // Toggle capture on SELECT
  if (isButtonPressed(BTN_SELECT)) {
    if (packetMon->isActive()) {
      packetMon->stopCapture();
    } else {
      packetMon->startCapture();
    }
  }
  
  // View packets on RIGHT
  if (isButtonPressed(BTN_RIGHT)) {
    packetViewMode = !packetViewMode;
    packetViewIndex = 0;
  }
  
  // Navigation in view mode
  if (packetViewMode) {
    if (isButtonPressed(BTN_UP) && packetViewIndex > 0) {
      packetViewIndex--;
    }
    if (isButtonPressed(BTN_DOWN) && packetViewIndex < packetMon->getPacketCount() - 1) {
      packetViewIndex++;
    }
  }
  
  // Display
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  
  // Header
  u8g2.drawBox(0, 0, 128, 12);
  u8g2.setDrawColor(0);
  u8g2.drawXBMP(2, 1, 10, 10, icon_wifi);
  u8g2.drawStr(15, 9, packetMon->isActive() ? "🔴 CAPTURING" : "⚪ IDLE");
  u8g2.setDrawColor(1);
  u8g2.drawLine(0, 12, 128, 12);
  
  if (packetViewMode) {
    // View packet details
    u8g2.setCursor(0, 20);
    u8g2.print("Packet #" + String(packetViewIndex + 1) + "/" + String(packetMon->getPacketCount()));
    
    PacketData* pkt = packetMon->getPacket(packetViewIndex);
    if (pkt) {
      u8g2.setCursor(0, 30);
      u8g2.print("Src: " + String(pkt->source_mac));
      u8g2.setCursor(0, 40);
      u8g2.print("Dst: " + String(pkt->dest_mac));
      u8g2.setCursor(0, 50);
      u8g2.print(packetMon->getPacketInfo(packetViewIndex));
    }
    
    u8g2.setCursor(0, 63);
    u8g2.print("UP/DN:Nav  BACK:Exit");
    
  } else {
    // Summary view
    char buf[30];
    sprintf(buf, "Total: %d", packetMon->getTotalPackets());
    u8g2.setCursor(0, 20);
    u8g2.print(buf);
    
    sprintf(buf, "Stored: %d", packetMon->getPacketCount());
    u8g2.setCursor(0, 30);
    u8g2.print(buf);
    
    u8g2.setCursor(0, 63);
    u8g2.print("SEL:Toggle  RGT:View");
  }
  
  u8g2.sendBuffer();
  delay(20);
}