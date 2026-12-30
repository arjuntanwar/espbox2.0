#ifndef WIFI_ATTACK_H
#define WIFI_ATTACK_H

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_event.h>
#include <esp_timer.h>
#include <esp_wifi_types.h>

// Attack Types
#define ATTACK_TYPE_NONE        0
#define ATTACK_TYPE_PMKID       1
#define ATTACK_TYPE_HANDSHAKE   2
#define ATTACK_TYPE_DOS         3
#define ATTACK_TYPE_PASSIVE     4

// Attack Methods
#define METHOD_PASSIVE          0
#define METHOD_ROGUE_AP         1
#define METHOD_BROADCAST        2
#define METHOD_COMBINE_ALL      3

// Attack States
#define STATE_READY             0
#define STATE_RUNNING           1
#define STATE_FINISHED          2
#define STATE_TIMEOUT           3

// PMKID Item
typedef struct pmkid_item {
    uint8_t pmkid[16];
    struct pmkid_item* next;
} pmkid_item_t;

// Attack Status
typedef struct {
    uint8_t state;
    uint8_t type;
    uint16_t content_size;
    char* content;
} wifi_attack_status_t;

// Attack Config
typedef struct {
    uint8_t type;
    uint8_t method;
    uint8_t timeout;
    wifi_ap_record_t ap_record;
} wifi_attack_config_t;

// Captured Network
typedef struct {
    wifi_ap_record_t ap;
    bool has_handshake;
    bool has_pmkid;
    uint8_t handshake_data[512];
    uint16_t handshake_len;
    uint8_t pmkid_data[16];
    char timestamp[32];
} captured_network_t;

// External variables
extern wifi_attack_status_t attackStatus;
extern captured_network_t capturedNetworks[10];
extern int capturedNetworkCount;
extern bool attackRunning;

// Function declarations
void wifiAttackSetup();
void wifiAttackLoop();
void wifiAttackScanNetworks();
void wifiAttackStart(int networkIndex, int attackType, int method, int timeout);
void wifiAttackStop();
void wifiAttackExportResults();
void wifiAttackClearResults();
String wifiAttackGetStatus();

#endif