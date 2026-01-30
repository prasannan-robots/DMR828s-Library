/*
  DMR828S Status Monitoring Example
  
  This example demonstrates:
  - Getting module status
  - Reading RSSI (signal strength)
  - Checking module initialization
  - Getting firmware version
  - Monitoring battery/power status
  - Getting radio and contact IDs
*/

#include "DMR828S.h"

DMR828S dmr(Serial2);

// Status monitoring interval (milliseconds)
const unsigned long STATUS_UPDATE_INTERVAL = 5000;
unsigned long lastStatusUpdate = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("\n\nDMR828S Status Monitoring Example");
  Serial.println("==================================\n");
  
  // Initialize DMR module
  dmr.begin(57600);
  dmr.enableDebug(false);
  
  // Configure radio
  dmr.setRadioID(0x000001);
  dmr.setChannel(1);
  dmr.setVolume(5);
  dmr.setColorCode(1);
  dmr.setTimeSlot(1);
  
  Serial.println("Initialization in progress...");
  delay(2000);
  
  printMenu();
}

void loop() {
  dmr.update();
  
  // Auto-update status periodically
  if (millis() - lastStatusUpdate > STATUS_UPDATE_INTERVAL) {
    lastStatusUpdate = millis();
    displayModuleStatus();
  }
  
  // Handle serial input
  if (Serial.available()) {
    handleSerialCommand();
  }
  
  delay(50);
}

/*
  DISPLAY CURRENT MODULE STATUS
  Shows basic operational information
*/
void displayModuleStatus() {
  Serial.println("\n=== Module Status Update ===");
  Serial.println("Time: " + String(millis() / 1000) + " seconds");
  
  // Get and display module status
  DMRModuleStatus status = dmr.getModuleStatus();
  displayStatusValue(status);
  
  // Get RSSI (signal strength)
  uint8_t rssi = dmr.getRSSI();
  Serial.println("RSSI (Signal Strength): " + String(rssi));
  
  Serial.println("============================\n");
}

/*
  DISPLAY DETAILED MODULE INFORMATION
  Comprehensive information about the module and configuration
*/
void displayDetailedInfo() {
  Serial.println("\n========================================");
  Serial.println("      DETAILED MODULE INFORMATION");
  Serial.println("========================================\n");
  
  // 1. Module Status
  Serial.println("1. OPERATIONAL STATUS:");
  DMRModuleStatus status = dmr.getModuleStatus();
  displayStatusValue(status);
  
  // 2. Signal Strength
  Serial.println("\n2. SIGNAL STRENGTH:");
  uint8_t rssi = dmr.getRSSI();
  Serial.println("   RSSI: " + String(rssi));
  displaySignalStrength(rssi);
  
  // 3. Device Information
  Serial.println("\n3. DEVICE INFORMATION:");
  uint32_t radioID = dmr.getRadioID();
  Serial.println("   Radio ID: 0x" + String(radioID, HEX));
  Serial.println("   Radio ID (Decimal): " + String(radioID));
  
  // 4. Firmware Information
  Serial.println("\n4. FIRMWARE:");
  String fwVersion = dmr.getFirmwareVersion();
  Serial.println("   Version: " + fwVersion);
  
  // 5. Channel Information
  Serial.println("\n5. CURRENT CHANNEL:");
  DMRChannelParams params;
  if (dmr.getCurrentChannelParams(params)) {
    Serial.println("   RX Frequency: " + String(params.rxFreq / 1000000.0, 3) + " MHz");
    Serial.println("   TX Frequency: " + String(params.txFreq / 1000000.0, 3) + " MHz");
    Serial.println("   TX Power: " + String(params.power) + " W");
    Serial.println("   Color Code: " + String(params.colorCode));
    Serial.println("   Time Slot: " + String(params.timeSlot));
    Serial.println("   Bandwidth: " + String(params.bandwidth) + " Hz");
    Serial.println("   SQL Level: " + String(params.sqlLevel));
  } else {
    Serial.println("   Unable to retrieve channel parameters");
  }
  
  // 6. Initialization Status
  Serial.println("\n6. INITIALIZATION STATUS:");
  DMRInitStatus initStatus = dmr.getInitializationStatus();
  displayInitStatus(initStatus);
  
  // 7. Encryption Status
  Serial.println("\n7. ENCRYPTION:");
  bool encEnabled = dmr.getEncryptionStatus();
  Serial.println("   Enabled: " + String(encEnabled ? "YES" : "NO"));
  
  Serial.println("\n========================================\n");
}

/*
  DISPLAY STATUS VALUE
*/
void displayStatusValue(DMRModuleStatus status) {
  switch(status) {
    case STATUS_RECEIVING:
      Serial.println("   Status: RECEIVING (signal detected)");
      break;
    case STATUS_TRANSMITTING:
      Serial.println("   Status: TRANSMITTING (actively sending)");
      break;
    case STATUS_STANDBY:
      Serial.println("   Status: STANDBY (idle, ready to use)");
      break;
    default:
      Serial.println("   Status: UNKNOWN");
  }
}

/*
  DISPLAY SIGNAL STRENGTH INFORMATION
*/
void displaySignalStrength(uint8_t rssi) {
  if (rssi > 100) {
    Serial.println("   Signal: Excellent (Very strong)");
  } else if (rssi > 70) {
    Serial.println("   Signal: Good (Strong)");
  } else if (rssi > 40) {
    Serial.println("   Signal: Fair (Moderate)");
  } else if (rssi > 10) {
    Serial.println("   Signal: Weak (Low)");
  } else {
    Serial.println("   Signal: Very Weak (Barely detectable)");
  }
}

/*
  DISPLAY INITIALIZATION STATUS
*/
void displayInitStatus(DMRInitStatus initStatus) {
  switch(initStatus) {
    case INIT_NOT_STARTED:
      Serial.println("   Status: Not started");
      break;
    case INIT_IN_PROGRESS:
      Serial.println("   Status: In progress");
      break;
    case INIT_COMPLETE:
      Serial.println("   Status: Complete (Module ready)");
      break;
    case INIT_FAILED:
      Serial.println("   Status: Failed (Check connection)");
      break;
    default:
      Serial.println("   Status: Unknown");
  }
}

/*
  GET SPECIFIC STATUS VALUES
*/
void getSpecificStatus(const String &statusType) {
  if (statusType == "module") {
    DMRModuleStatus status = dmr.getModuleStatus();
    Serial.println("Module Status: ");
    displayStatusValue(status);
  }
  else if (statusType == "rssi") {
    uint8_t rssi = dmr.getRSSI();
    Serial.println("RSSI: " + String(rssi));
    displaySignalStrength(rssi);
  }
  else if (statusType == "init") {
    DMRInitStatus initStatus = dmr.getInitializationStatus();
    Serial.println("Initialization Status: ");
    displayInitStatus(initStatus);
  }
  else if (statusType == "encryption") {
    bool encEnabled = dmr.getEncryptionStatus();
    Serial.println("Encryption: " + String(encEnabled ? "Enabled" : "Disabled"));
  }
  else if (statusType == "radio") {
    uint32_t radioID = dmr.getRadioID();
    Serial.println("Radio ID: 0x" + String(radioID, HEX) + " (" + String(radioID) + ")");
  }
  else if (statusType == "firmware") {
    String fwVersion = dmr.getFirmwareVersion();
    Serial.println("Firmware Version: " + fwVersion);
  }
  else if (statusType == "channel") {
    DMRChannelParams params;
    if (dmr.getCurrentChannelParams(params)) {
      Serial.println("Current Channel Information:");
      Serial.println("RX: " + String(params.rxFreq / 1000000.0, 3) + " MHz");
      Serial.println("TX: " + String(params.txFreq / 1000000.0, 3) + " MHz");
      Serial.println("Power: " + String(params.power) + " W");
    }
  }
  else {
    Serial.println("Unknown status type. Valid options:");
    Serial.println("  module, rssi, init, encryption, radio, firmware, channel");
  }
  
  Serial.println("");
}

/*
  MONITOR STATUS CONTINUOUSLY
  Displays status at regular intervals for a set duration
*/
void monitorStatusContinuous(unsigned long durationSeconds) {
  unsigned long endTime = millis() + (durationSeconds * 1000);
  int updateCount = 0;
  
  Serial.println("\nMonitoring status for " + String(durationSeconds) + " seconds...");
  Serial.println("Press any key to stop.\n");
  
  while (millis() < endTime) {
    dmr.update();
    
    if (Serial.available()) {
      Serial.readStringUntil('\n');
      break;
    }
    
    if (millis() % 2000 == 0) { // Update every 2 seconds
      updateCount++;
      Serial.println("[Update " + String(updateCount) + "] " + String(millis() / 1000) + "s:");
      DMRModuleStatus status = dmr.getModuleStatus();
      uint8_t rssi = dmr.getRSSI();
      
      displayStatusValue(status);
      Serial.println("RSSI: " + String(rssi));
      Serial.println("");
    }
    
    delay(10);
  }
  
  Serial.println("Monitoring stopped.\n");
}

/*
  HANDLE SERIAL COMMANDS
*/
void handleSerialCommand() {
  String input = Serial.readStringUntil('\n');
  input.trim();
  input.toLowerCase();
  
  if (input.length() == 0) return;
  
  // Single character commands
  if (input.length() == 1) {
    switch(input[0]) {
      case 'h':
        printMenu();
        break;
      case 'a':
        displayDetailedInfo();
        break;
      case 'm':
        getSpecificStatus("module");
        break;
      case 'r':
        getSpecificStatus("rssi");
        break;
      case 'i':
        getSpecificStatus("init");
        break;
      case 'f':
        getSpecificStatus("firmware");
        break;
      case 'e':
        getSpecificStatus("encryption");
        break;
      default:
        Serial.println("Unknown command. Type 'h' for help.");
    }
    return;
  }
  
  // Multi-character commands
  if (input.startsWith("status ")) {
    String statusType = input.substring(7);
    getSpecificStatus(statusType);
  }
  else if (input.startsWith("monitor ")) {
    unsigned long duration = input.substring(8).toInt();
    monitorStatusContinuous(duration);
  }
  else {
    Serial.println("Unknown command. Type 'h' for help.");
  }
}

/*
  PRINT COMMAND MENU
*/
void printMenu() {
  Serial.println("\n========== STATUS MONITORING MENU ==========");
  Serial.println("a               - Show ALL information");
  Serial.println("");
  Serial.println("m               - Module status only");
  Serial.println("r               - RSSI (signal strength) only");
  Serial.println("i               - Initialization status only");
  Serial.println("f               - Firmware version only");
  Serial.println("e               - Encryption status only");
  Serial.println("");
  Serial.println("status <type>   - Get specific status");
  Serial.println("                  Types: module, rssi, init, encryption, radio, firmware, channel");
  Serial.println("");
  Serial.println("monitor <sec>   - Monitor status for N seconds");
  Serial.println("                  Example: monitor 30");
  Serial.println("");
  Serial.println("h               - Show this help menu");
  Serial.println("=============================================\n");
}

/*
  STATUS DEFINITIONS:
  
  MODULE STATUS:
  - RECEIVING: Radio is receiving a signal (RSSI > threshold)
  - TRANSMITTING: Radio is actively transmitting
  - STANDBY: Radio is idle and ready for operation
  
  RSSI (Received Signal Strength Indicator):
  - Range: 0-255 (or 0-100 depending on implementation)
  - Higher = stronger signal
  - Used to determine signal quality
  
  INITIALIZATION STATUS:
  - NOT_STARTED: Module not yet initialized
  - IN_PROGRESS: Initialization running
  - COMPLETE: Ready for operation
  - FAILED: Check hardware connection
  
  ENCRYPTION:
  - When enabled, communications are encrypted
  - All group members must have same encryption key
*/
