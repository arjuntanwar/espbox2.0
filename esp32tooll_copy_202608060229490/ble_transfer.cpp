#include "ble_transfer.h"
#include "utils.h"
#include "icons.h"
#include "menu.h"
#include "pins.h"
#include <U8g2lib.h>
#include <NimBLEDevice.h>
#include <NimBLEUtils.h>
#include <NimBLEServer.h>
#include <SPIFFS.h>

extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;

// =================================================
// BLE SERVICE & CHARACTERISTIC UUIDS
// =================================================
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID_RX "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define CHARACTERISTIC_UUID_TX "beb5483e-36e1-4688-b7f5-ea07361b26a9"

// =================================================
// STATE
// =================================================
bool bleServerRunning = false;
bool deviceConnected = false;
bool oldDeviceConnected = false;
int bleTransferMenuIndex = 0;
String receivedData = "";
String dataToSend = "";
int connectionCount = 0;
unsigned long lastActivity = 0;
static unsigned long bleLastDebug = 0;

// =================================================
// BLE SERVER OBJECTS
// =================================================
NimBLEServer* pServer = nullptr;
NimBLEService* pService = nullptr;
NimBLECharacteristic* pCharacteristicRx = nullptr;
NimBLECharacteristic* pCharacteristicTx = nullptr;

// =================================================
// FORWARD DECLARATIONS
// =================================================
void sendDataToClient(String data);
void showStatus();
void sendMessageUI();
void sendFileUI();

// =================================================
// CALLBACK CLASSES
// =================================================
class ServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer* pServer) {
        deviceConnected = true;
        connectionCount++;
        Serial.println("📱 Client Connected!");
        lastActivity = millis();
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_6x10_tr);
        CenteredStr(25, "✅ CLIENT CONNECTED!");
        char buf[20];
        sprintf(buf, "ID: %d", connectionCount);
        CenteredStr(40, buf);
        u8g2.sendBuffer();
        delay(1000);
    }
    
    void onDisconnect(NimBLEServer* pServer) {
        deviceConnected = false;
        Serial.println("📱 Client Disconnected!");
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_6x10_tr);
        CenteredStr(25, "❌ CLIENT DISCONNECTED");
        u8g2.sendBuffer();
        delay(1000);
    }
};

class CharacteristicCallbacks : public NimBLECharacteristicCallbacks {
public:
    void onRead(NimBLECharacteristic* pCharacteristic) {
        Serial.println("📖 Read request received");
    }
    
    void onWrite(NimBLECharacteristic* pCharacteristic) {
        std::string value = pCharacteristic->getValue();
        if (value.length() > 0) {
            receivedData = String(value.c_str());
            Serial.println("📥 Data received: " + receivedData);
            lastActivity = millis();
            
            // Process received data
            if (receivedData == "PING") {
                sendData("PONG");
            } else if (receivedData == "STATUS") {
                sendData("ESP32 BLE Server | Connected: " + String(deviceConnected ? "Yes" : "No"));
            } else if (receivedData == "HELLO") {
                sendData("Hello from ESP32!");
            } else if (receivedData == "TIME") {
                sendData("Uptime: " + String(millis()/1000) + "s");
            } else if (receivedData.startsWith("FILE:")) {
                String filename = receivedData.substring(5);
                sendFile(filename);
            } else {
                sendData("ECHO: " + receivedData);
            }
        }
    }
    
    void onNotify(NimBLECharacteristic* pCharacteristic) {
        Serial.println("📤 Notification sent");
    }
    
    void sendData(String data) {
        if (deviceConnected && pCharacteristicTx) {
            pCharacteristicTx->setValue(data.c_str());
            pCharacteristicTx->notify();
            Serial.println("📤 Sent: " + data);
        }
    }
    
    void sendFile(String filename) {
        if (!deviceConnected) return;
        
        if (filename.startsWith("/")) filename = filename.substring(1);
        
        File file = SPIFFS.open("/" + filename, "r");
        if (!file) {
            sendData("ERROR: File not found");
            return;
        }
        
        sendData("FILE_START:" + filename + ":" + String(file.size()));
        delay(100);
        
        char buffer[128];
        int chunkSize = 0;
        while (file.available()) {
            chunkSize = file.readBytes(buffer, sizeof(buffer) - 1);
            buffer[chunkSize] = '\0';
            sendData("FILE_CHUNK:" + String(buffer));
            delay(10);
        }
        
        file.close();
        sendData("FILE_END:" + filename);
        Serial.println("✅ File sent: " + filename);
    }
};

CharacteristicCallbacks charCallbacks;

// =================================================
// START BLE SERVER
// =================================================
void startBLEServer() {
    if (bleServerRunning) {
        Serial.println("⚠️ BLE Server already running");
        return;
    }
    
    Serial.println("📡 Starting BLE Server...");
    
    // =============================================
    // CRITICAL: Deinit first to clean up
    // =============================================
    NimBLEDevice::deinit();
    delay(100);
    
    // =============================================
    // Initialize BLE with name
    // =============================================
    bool initSuccess = NimBLEDevice::init("ESP32-BLE-Transfer");
    if (!initSuccess) {
        Serial.println("❌ BLE Init failed!");
        return;
    }
    Serial.println("✅ BLE Initialized");
    
    // =============================================
    // Set power
    // =============================================
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);
    NimBLEDevice::setSecurityAuth(true, true, true);
    
    // =============================================
    // Create Server
    // =============================================
    pServer = NimBLEDevice::createServer();
    if (!pServer) {
        Serial.println("❌ Server creation failed!");
        return;
    }
    pServer->setCallbacks(new ServerCallbacks());
    Serial.println("✅ Server created");
    
    // =============================================
    // Create Service
    // =============================================
    pService = pServer->createService(SERVICE_UUID);
    if (!pService) {
        Serial.println("❌ Service creation failed!");
        return;
    }
    Serial.println("✅ Service created");
    
    // =============================================
    // Create Characteristics
    // =============================================
    pCharacteristicRx = pService->createCharacteristic(
        CHARACTERISTIC_UUID_RX,
        NIMBLE_PROPERTY::READ |
        NIMBLE_PROPERTY::WRITE |
        NIMBLE_PROPERTY::WRITE_NR
    );
    pCharacteristicRx->setCallbacks(&charCallbacks);
    
    pCharacteristicTx = pService->createCharacteristic(
        CHARACTERISTIC_UUID_TX,
        NIMBLE_PROPERTY::READ |
        NIMBLE_PROPERTY::NOTIFY
    );
    pCharacteristicTx->setCallbacks(&charCallbacks);
    Serial.println("✅ Characteristics created");
    
    // =============================================
    // Start Service
    // =============================================
    pService->start();
    Serial.println("✅ Service started");
    
    // =============================================
    // Start Advertising
    // =============================================
    NimBLEAdvertising* pAdvertising = NimBLEDevice::getAdvertising();
    if (!pAdvertising) {
        Serial.println("❌ Advertising creation failed!");
        return;
    }
    
    // Clear any existing advertising data
    pAdvertising->removeServiceUUID(SERVICE_UUID);
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->setName("ESP32-BLE-Transfer");
    pAdvertising->enableScanResponse(true);
    pAdvertising->setMinInterval(0x20);  // 40ms
    pAdvertising->setMaxInterval(0x40);  // 80ms
    pAdvertising->setAppearance(0x0000);
    
    // Start advertising
    bool advStarted = pAdvertising->start();
    if (advStarted) {
        Serial.println("✅ Advertising started!");
        Serial.println("📱 Device: ESP32-BLE-Transfer");
        Serial.println("🔗 Service: " + String(SERVICE_UUID));
    } else {
        Serial.println("❌ Advertising start failed!");
    }
    
    bleServerRunning = true;
    deviceConnected = false;
    receivedData = "";
    
    // =============================================
    // Show success on OLED
    // =============================================
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawXBMP(56, 5, 16, 16, icon_ble);
    CenteredStr(25, "BLE Server Ready");
    CenteredStr(40, "ESP32-BLE-Transfer");
    u8g2.sendBuffer();
    
    Serial.println("📱 Scan with your phone now!");
    Serial.println("   Look for: ESP32-BLE-Transfer");
}

// =================================================
// STOP BLE SERVER
// =================================================
void stopBLEServer() {
    if (!bleServerRunning) return;
    
    Serial.println("⏹️ Stopping BLE Server...");
    
    if (pServer) {
        pServer->stopAdvertising();
        pServer = nullptr;
        pService = nullptr;
        pCharacteristicRx = nullptr;
        pCharacteristicTx = nullptr;
    }
    
    NimBLEDevice::deinit();
    bleServerRunning = false;
    deviceConnected = false;
    connectionCount = 0;
    
    Serial.println("⏹️ BLE Server Stopped");
    
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    CenteredStr(30, "BLE Server Stopped");
    u8g2.sendBuffer();
    delay(1000);
}

// =================================================
// SEND DATA TO CLIENT
// =================================================
void sendDataToClient(String data) {
    if (!deviceConnected || !pCharacteristicTx) {
        Serial.println("❌ No client connected");
        return;
    }
    
    charCallbacks.sendData(data);
}

// =================================================
// DRAW MENU
// =================================================
void drawBLETransferMenu() {
    const char* items[] = {
        "Start Server",
        "Stop Server",
        "Status",
        "Send Message",
        "Send File",
        "< Back"
    };
    int count = 6;
    
    drawScrollingMenu(items, count, bleTransferMenuIndex, 6, "BLE Transfer", 6);
    
    if (isButtonPressed(BTN_UP)) {
        bleTransferMenuIndex = (bleTransferMenuIndex - 1 + count) % count;
    }
    if (isButtonPressed(BTN_DOWN)) {
        bleTransferMenuIndex = (bleTransferMenuIndex + 1) % count;
    }
    if (isButtonPressed(BTN_SELECT)) {
        switch (bleTransferMenuIndex) {
            case 0:
                startBLEServer();
                break;
            case 1:
                stopBLEServer();
                break;
            case 2:
                showStatus();
                break;
            case 3:
                sendMessageUI();
                break;
            case 4:
                sendFileUI();
                break;
            case 5:
                if (bleServerRunning) stopBLEServer();
                exitModule();
                return;
        }
    }
    
    // Status bar
    u8g2.setCursor(0, 63);
    u8g2.print(bleServerRunning ? "🟢 RUNNING" : "⚪ IDLE");
    u8g2.setCursor(70, 63);
    u8g2.print(deviceConnected ? "📱 CONNECTED" : "📱 WAITING");
}

// =================================================
// SHOW STATUS
// =================================================
void showStatus() {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    CenteredStr(10, "📊 BLE STATUS");
    u8g2.drawLine(0, 14, 128, 14);
    
    char buf[30];
    sprintf(buf, "Server: %s", bleServerRunning ? "✅ Running" : "❌ Stopped");
    CenteredStr(24, buf);
    
    sprintf(buf, "Client: %s", deviceConnected ? "✅ Connected" : "❌ Disconnected");
    CenteredStr(36, buf);
    
    sprintf(buf, "Connections: %d", connectionCount);
    CenteredStr(48, buf);
    
    sprintf(buf, "Uptime: %ds", millis()/1000);
    CenteredStr(60, buf);
    
    u8g2.sendBuffer();
    delay(2000);
}

// =================================================
// SEND MESSAGE UI
// =================================================
void sendMessageUI() {
    if (!deviceConnected) {
        u8g2.clearBuffer();
        CenteredStr(30, "❌ No client connected");
        u8g2.sendBuffer();
        delay(1000);
        return;
    }
    
    const char* messages[] = {
        "Hello from ESP32!",
        "PING",
        "STATUS",
        "TIME",
        "Hello World",
        "Testing 123"
    };
    static int msgIndex = 0;
    
    bool waiting = true;
    while (waiting) {
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_6x10_tr);
        char buf[40];
        sprintf(buf, "Send: %s", messages[msgIndex]);
        CenteredStr(20, buf);
        CenteredStr(35, "UP/DN: Change");
        CenteredStr(50, "SEL: Send  BACK: Cancel");
        u8g2.sendBuffer();
        
        if (isButtonPressed(BTN_UP)) {
            msgIndex = (msgIndex + 1) % 6;
        }
        if (isButtonPressed(BTN_DOWN)) {
            msgIndex = (msgIndex - 1 + 6) % 6;
        }
        if (isButtonPressed(BTN_SELECT)) {
            sendDataToClient(messages[msgIndex]);
            u8g2.clearBuffer();
            CenteredStr(30, "✅ Message Sent!");
            u8g2.sendBuffer();
            delay(800);
            waiting = false;
        }
        if (isButtonPressed(BTN_BACK)) {
            waiting = false;
        }
        delay(20);
    }
}

// =================================================
// SEND FILE UI
// =================================================
void sendFileUI() {
    if (!deviceConnected) {
        u8g2.clearBuffer();
        CenteredStr(30, "❌ No client connected");
        u8g2.sendBuffer();
        delay(1000);
        return;
    }
    
    String files[10];
    int fileCount = 0;
    File root = SPIFFS.open("/");
    if (root) {
        File file = root.openNextFile();
        while (file && fileCount < 10) {
            String name = file.name();
            if (name.startsWith("/")) name = name.substring(1);
            files[fileCount++] = name;
            file.close();
            file = root.openNextFile();
        }
        root.close();
    }
    
    if (fileCount == 0) {
        u8g2.clearBuffer();
        CenteredStr(30, "No files to send");
        u8g2.sendBuffer();
        delay(1000);
        return;
    }
    
    static int fileIndex = 0;
    bool waiting = true;
    while (waiting) {
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_6x10_tr);
        char buf[40];
        sprintf(buf, "File: %s", files[fileIndex].c_str());
        CenteredStr(20, buf);
        CenteredStr(35, "UP/DN: Change");
        CenteredStr(50, "SEL: Send  BACK: Cancel");
        u8g2.sendBuffer();
        
        if (isButtonPressed(BTN_UP)) {
            fileIndex = (fileIndex + 1) % fileCount;
        }
        if (isButtonPressed(BTN_DOWN)) {
            fileIndex = (fileIndex - 1 + fileCount) % fileCount;
        }
        if (isButtonPressed(BTN_SELECT)) {
            sendDataToClient("FILE:" + files[fileIndex]);
            u8g2.clearBuffer();
            CenteredStr(30, "📤 Sending File...");
            CenteredStr(45, files[fileIndex].c_str());
            u8g2.sendBuffer();
            delay(1000);
            waiting = false;
        }
        if (isButtonPressed(BTN_BACK)) {
            waiting = false;
        }
        delay(20);
    }
}

// =================================================
// SETUP
// =================================================
void bleTransferSetup() {
    bleTransferMenuIndex = 0;
    bleServerRunning = false;
    deviceConnected = false;
    connectionCount = 0;
    receivedData = "";
    
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawXBMP(56, 5, 16, 16, icon_ble);
    CenteredStr(25, "BLE Transfer");
    CenteredStr(40, "SELECT: Menu");
    CenteredStr(55, "BACK: Exit");
    u8g2.sendBuffer();
}

// =================================================
// LOOP
// =================================================
void bleTransferLoop() {
    if (isButtonPressed(BTN_BACK)) {
        if (bleServerRunning) stopBLEServer();
        exitModule();
        return;
    }
    
    // Check for new connections
    if (pServer) {
        if (!deviceConnected && oldDeviceConnected) {
            pServer->startAdvertising();
            oldDeviceConnected = deviceConnected;
        }
        oldDeviceConnected = deviceConnected;
    }
    
    // Auto-disconnect after 60 seconds of inactivity
    if (deviceConnected && millis() - lastActivity > 60000) {
        if (pServer) {
            std::vector<uint16_t> peerDevices = pServer->getPeerDevices();
            if (!peerDevices.empty()) {
                pServer->disconnect(peerDevices.front());
                deviceConnected = false;
            }
        }
    }
    
    // Debug: Print advertising status every 5 seconds
    if (bleServerRunning && millis() - bleLastDebug > 5000) {
        bleLastDebug = millis();
        Serial.println("📡 Advertising... (scan for ESP32-BLE-Transfer)");
    }
    
    drawBLETransferMenu();
    delay(20);
}