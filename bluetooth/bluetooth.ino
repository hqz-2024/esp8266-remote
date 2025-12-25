#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <BLEServer.h>
#include <BLEAdvertising.h>
#include "esp_bt.h"

BLEScan* pBLEScan;
BLEServer* pServer;
BLEAdvertising* pAdvertising;

// 扫描参数
const int MAX_DEVICES = 10;
const int SCAN_TIME = 30; // 30秒扫描时间
bool scanCompleted = false;
unsigned long scanStartTime = 0;

// 蓝牙设备信息结构
struct BluetoothDevice {
  String name;
  String address;
  int rssi;
  bool isValid;
};

BluetoothDevice foundDevices[MAX_DEVICES];
int deviceCount = 0;

// BLE扫描回调类
class MyAdvertisedDeviceCallbacks: public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice) {
    if (deviceCount < MAX_DEVICES) {
      // 获取设备信息
      String deviceName = advertisedDevice.haveName() ? 
                         String(advertisedDevice.getName().c_str()) : "Unknown";
      String deviceAddress = String(advertisedDevice.getAddress().toString().c_str());
      int rssi = advertisedDevice.getRSSI();
      
      // 检查是否已存在（避免重复）
      bool alreadyExists = false;
      for (int i = 0; i < deviceCount; i++) {
        if (foundDevices[i].address == deviceAddress) {
          // 更新RSSI值（取较强信号）
          if (rssi > foundDevices[i].rssi) {
            foundDevices[i].rssi = rssi;
          }
          alreadyExists = true;
          break;
        }
      }
      
      // 添加新设备
      if (!alreadyExists) {
        foundDevices[deviceCount].name = deviceName;
        foundDevices[deviceCount].address = deviceAddress;
        foundDevices[deviceCount].rssi = rssi;
        foundDevices[deviceCount].isValid = true;
        
        Serial.printf("[%d] Found BLE Device: %s\n", deviceCount + 1, deviceName.c_str());
        Serial.printf("    Address: %s\n", deviceAddress.c_str());
        Serial.printf("    RSSI: %d dBm\n", rssi);
        Serial.printf("    Signal Quality: %s\n", getSignalQuality(rssi).c_str());
        Serial.println("    ----------------------------------------");
        
        deviceCount++;
      }
    }
  }
  
  // 根据RSSI判断信号质量
  String getSignalQuality(int rssi) {
    if (rssi >= -50) return "Excellent";
    else if (rssi >= -60) return "Very Good"; 
    else if (rssi >= -70) return "Good";
    else if (rssi >= -80) return "Fair";
    else if (rssi >= -90) return "Weak";
    else return "Very Weak";
  }
};

// BLE服务器回调类
class MyServerCallbacks: public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    Serial.println("Device connected to ESPAIAIAI");
  }

  void onDisconnect(BLEServer* pServer) {
    Serial.println("Device disconnected from ESPAIAIAI");
    // 重新开始广播
    pServer->getAdvertising()->start();
    Serial.println("Restarted advertising");
  }
};

void setup() {
  Serial.begin(115200);
  Serial.println("ESP32C3 BLE Scanner and Advertiser Started");
  Serial.println("========================================");
  
  // 初始化设备数组
  for (int i = 0; i < MAX_DEVICES; i++) {
    foundDevices[i].isValid = false;
  }
  
  // 初始化BLE
  Serial.println("Initializing BLE...");
  BLEDevice::init("ESP32C3-Scanner");
  
  // 创建BLE扫描器
  pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
  pBLEScan->setActiveScan(true); // 主动扫描，获取更多信息
  pBLEScan->setInterval(100);
  pBLEScan->setWindow(99);
  
  Serial.printf("Starting BLE scan for %d seconds...\n", SCAN_TIME);
  Serial.printf("Maximum %d devices will be displayed\n", MAX_DEVICES);
  Serial.println("========================================");
  
  // 开始扫描
  scanStartTime = millis();
  pBLEScan->start(SCAN_TIME, false);
}

void loop() {
  // 检查扫描是否完成
  if (!scanCompleted && (millis() - scanStartTime >= SCAN_TIME * 1000)) {
    scanCompleted = true;
    
    // 停止扫描
    pBLEScan->stop();
    pBLEScan->clearResults();
    
    // 显示扫描结果汇总
    Serial.println("\n========================================");
    Serial.println("BLE Scan Completed!");
    Serial.printf("Found %d BLE devices:\n", deviceCount);
    Serial.println("========================================");
    
    // 按信号强度排序显示
    sortDevicesByRSSI();
    displayScanResults();
    
    Serial.println("\nStarting BLE Advertising as 'ESPAIAIAI'...");
    startBLEAdvertising();
  }
  
  // 如果广播模式已启动，显示连接信息
  if (scanCompleted) {
    static unsigned long lastBLEInfo = 0;
    if (millis() - lastBLEInfo > 10000) { // 每10秒显示一次状态信息
      displayBLEInfo();
      lastBLEInfo = millis();
    }
  }
  
  delay(100);
}

// 按RSSI排序设备（从强到弱）
void sortDevicesByRSSI() {
  for (int i = 0; i < deviceCount - 1; i++) {
    for (int j = 0; j < deviceCount - i - 1; j++) {
      if (foundDevices[j].rssi < foundDevices[j + 1].rssi) {
        // 交换设备
        BluetoothDevice temp = foundDevices[j];
        foundDevices[j] = foundDevices[j + 1];
        foundDevices[j + 1] = temp;
      }
    }
  }
}

// 显示扫描结果
void displayScanResults() {
  if (deviceCount == 0) {
    Serial.println("No BLE devices found");
    return;
  }
  
  for (int i = 0; i < deviceCount; i++) {
    Serial.printf("Rank %d:\n", i + 1);
    Serial.printf("  Device Name: %s\n", foundDevices[i].name.c_str());
    Serial.printf("  MAC Address: %s\n", foundDevices[i].address.c_str());
    Serial.printf("  Signal Strength: %d dBm (%s)\n", 
                  foundDevices[i].rssi, 
                  getSignalQuality(foundDevices[i].rssi).c_str());
    Serial.println("  ----------------------------------------");
  }
}

// 启动BLE广播模式
void startBLEAdvertising() {
  // 重新初始化BLE设备，设置为广播名称
    BLEDevice::deinit(false);
  delay(200);
  BLEDevice::init("ESPAIAIAI");
  
  // 创建BLE服务器
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  
  // 创建一个基本服务（可选）
  BLEService *pService = pServer->createService("12345678-1234-1234-1234-123456789abc");
  pService->start();
  
  // 获取广播对象
  pAdvertising = BLEDevice::getAdvertising();
  
  // 设置广播参数
  pAdvertising->addServiceUUID("12345678-1234-1234-1234-123456789abc");
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);  // 设置连接间隔
  pAdvertising->setMinPreferred(0x12);
  
  // 开始广播
  pAdvertising->start();
  
  Serial.println("BLE Advertising started successfully!");
  Serial.println("Device name: ESPAIAIAI");
  Serial.println("Other devices can now discover this ESP32C3");
  Serial.println("========================================");
}

// 显示BLE广播信息
void displayBLEInfo() {
  if (pServer != nullptr) {
    uint16_t connectedCount = pServer->getConnectedCount();
    Serial.printf("BLE Status: Broadcasting as 'ESPAIAIAI'\n");
    Serial.printf("Connected devices: %d\n", connectedCount);
    
    if (connectedCount > 0) {
      Serial.println("Device(s) connected to ESPAIAIAI");
    } else {
      Serial.println("Waiting for connections...");
    }
  }
}

// 根据RSSI判断信号质量
String getSignalQuality(int rssi) {
  if (rssi >= -50) return "Excellent";
  else if (rssi >= -60) return "Very Good"; 
  else if (rssi >= -70) return "Good";
  else if (rssi >= -80) return "Fair";
  else if (rssi >= -90) return "Weak";
  else return "Very Weak";
}