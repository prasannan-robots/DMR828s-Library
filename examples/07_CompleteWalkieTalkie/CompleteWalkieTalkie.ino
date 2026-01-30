/*
  DMR828S Complete Walkie-Talkie Example
  
  This is a fully integrated walkie-talkie application that combines:
  - Channel switching
  - Voice calls (private, group, all)
  - SMS messaging
  - Emergency features
  - Status monitoring
  - Command interface via serial
  
  Perfect for building a complete handheld DMR radio with keyboard and display.
*/

#include "DMR828S.h"

// Hardware Configuration
#define SERIAL_BAUD     115200
#define DMR_BAUD        57600
#define DISPLAY_UPDATE_INTERVAL  1000  // 1 second

// Radio Configuration
#define MAX_CHANNELS    16
#define DEFAULT_CHANNEL 1

// Feature flags
bool displayEnabled = true;
bool debugEnabled = false;

// Application state
struct AppState {
  uint8_t currentChannel = DEFAULT_CHANNEL;
  bool inCall = false;
  unsigned long callStartTime = 0;
  DMRModuleStatus lastStatus = STATUS_STANDBY;
  uint8_t lastRSSI = 0;
} appState;

// Create DMR instance
DMR828S dmr(Serial2);

// Display update timer
unsigned long lastDisplayUpdate = 0;

// Forward declarations
void initializeApplication();
void updateDisplay();
void handleUserInput();
void displayMainScreen();
void displayCallScreen();

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(500);
  
  Serial.println("\n\n");
  Serial.println("╔════════════════════════════════════════╗");
  Serial.println("║   DMR828S COMPLETE WALKIE-TALKIE APP   ║");
  Serial.println("║         v1.0 - Full Featured          ║");
  Serial.println("╚════════════════════════════════════════╝");
  Serial.println("");
  
  initializeApplication();
}

void loop() {
  // Update DMR module
  dmr.update();
  
  // Update display periodically
  if (millis() - lastDisplayUpdate > DISPLAY_UPDATE_INTERVAL) {
    lastDisplayUpdate = millis();
    updateDisplay();
  }
  
  // Handle user input
  if (Serial.available()) {
    handleUserInput();
  }
  
  delay(10);
}

/*
  INITIALIZE THE APPLICATION
*/
void initializeApplication() {
  Serial.println("Initializing DMR828S module...");
  
  // Begin DMR communication
  dmr.begin(DMR_BAUD);
  dmr.enableDebug(debugEnabled);
  
  // Configure callbacks
  dmr.setCallReceivedCallback(onCallReceived);
  dmr.setCallEndedCallback(onCallEnded);
  dmr.setSMSReceivedCallback(onSMSReceived);
  dmr.setEmergencyAlarmCallback(onEmergencyAlarm);
  
  // Set initial radio configuration
  Serial.println("Configuring radio parameters...");
  dmr.setRadioID(0x000001);
  dmr.setVolume(5);
  dmr.setColorCode(1);
  dmr.setTimeSlot(1);
  
  // Switch to default channel
  switchChannel(DEFAULT_CHANNEL);
  
  Serial.println("Initialization complete!");
  Serial.println("");
  printMainMenu();
}

/*
  UPDATE DISPLAY
  Shows current status and important information
*/
void updateDisplay() {
  DMRModuleStatus status = dmr.getModuleStatus();
  uint8_t rssi = dmr.getRSSI();
  
  // Only redraw if something changed
  if (status != appState.lastStatus || rssi != appState.lastRSSI) {
    appState.lastStatus = status;
    appState.lastRSSI = rssi;
    
    if (appState.inCall) {
      displayCallScreen();
    } else {
      displayMainScreen();
    }
  }
}

/*
  DISPLAY MAIN SCREEN
*/
void displayMainScreen() {
  Serial.print("\r");  // Carriage return to overwrite
  
  // Status bar
  Serial.print("│ CH:");
  Serial.print(appState.currentChannel < 10 ? "0" : "");
  Serial.print(appState.currentChannel);
  Serial.print(" │ ");
  
  // Module status
  switch(appState.lastStatus) {
    case STATUS_RECEIVING:
      Serial.print("📶RX");
      break;
    case STATUS_TRANSMITTING:
      Serial.print("📡TX");
      break;
    case STATUS_STANDBY:
      Serial.print("⏸ STANDBY");
      break;
    default:
      Serial.print("❓UNKNOWN");
  }
  
  // Signal strength
  Serial.print(" │ RSSI:");
  Serial.print(appState.lastRSSI);
  Serial.print(" │            ");  // Padding
  
  Serial.flush();
}

/*
  DISPLAY CALL SCREEN
*/
void displayCallScreen() {
  Serial.println("\n┌────────────────────────────────┐");
  Serial.println("│     *** IN CALL ***            │");
  
  unsigned long duration = millis() - appState.callStartTime;
  Serial.print("│ Duration: ");
  Serial.print(duration / 1000);
  Serial.println(" seconds           │");
  
  Serial.println("│                                │");
  Serial.println("│ Press 'e' to end call          │");
  Serial.println("└────────────────────────────────┘");
}

/*
  SWITCH CHANNEL
*/
void switchChannel(uint8_t channelNum) {
  if (channelNum < 1 || channelNum > MAX_CHANNELS) {
    Serial.println("Error: Channel must be 1-" + String(MAX_CHANNELS));
    return;
  }
  
  appState.currentChannel = channelNum;
  dmr.setChannel(channelNum);
  
  Serial.println("\n✓ Switched to Channel " + String(channelNum));
}

/*
  MAKE PRIVATE CALL
*/
void makePrivateCall(uint32_t contactID) {
  if (appState.inCall) {
    Serial.println("Already in a call. Use 'e' to end it.");
    return;
  }
  
  Serial.println("\n📞 Calling 0x" + String(contactID, HEX) + "...");
  
  dmr.startCall(CALL_PRIVATE, contactID);
  appState.inCall = true;
  appState.callStartTime = millis();
}

/*
  MAKE GROUP CALL
*/
void makeGroupCall(uint32_t groupID) {
  if (appState.inCall) {
    Serial.println("Already in a call. Use 'e' to end it.");
    return;
  }
  
  Serial.println("\n📢 Group call to 0x" + String(groupID, HEX) + "...");
  
  dmr.startCall(CALL_GROUP, groupID);
  appState.inCall = true;
  appState.callStartTime = millis();
}

/*
  END CALL
*/
void endCall() {
  if (!appState.inCall) {
    Serial.println("No active call.");
    return;
  }
  
  dmr.stopCall();
  appState.inCall = false;
  
  unsigned long duration = millis() - appState.callStartTime;
  Serial.println("\n✓ Call ended (Duration: " + String(duration / 1000) + "s)");
}

/*
  SEND SMS
*/
void sendSMS(uint32_t recipientID, const char* message, bool isGroup) {
  if (!message || strlen(message) == 0) {
    Serial.println("Error: Empty message");
    return;
  }
  
  if (strlen(message) > 143) {
    Serial.println("Error: Message too long (max 143 chars)");
    return;
  }
  
  Serial.println("\n💬 Sending " + String(isGroup ? "GROUP" : "PRIVATE") + " SMS...");
  Serial.println("To: 0x" + String(recipientID, HEX));
  Serial.println("Text: " + String(message));
  
  dmr.sendSMS(recipientID, message, isGroup);
}

/*
  DISPLAY RADIO INFO
*/
void displayRadioInfo() {
  Serial.println("\n┌─ RADIO INFORMATION ─────────────────────┐");
  
  uint32_t radioID = dmr.getRadioID();
  Serial.println("│ Radio ID: 0x" + String(radioID, HEX));
  
  String fwVersion = dmr.getFirmwareVersion();
  Serial.println("│ Firmware: " + fwVersion);
  
  DMRChannelParams params;
  if (dmr.getCurrentChannelParams(params)) {
    Serial.println("│ RX Freq: " + String(params.rxFreq / 1000000.0, 3) + " MHz");
    Serial.println("│ TX Freq: " + String(params.txFreq / 1000000.0, 3) + " MHz");
  }
  
  Serial.println("└─────────────────────────────────────────┘\n");
}

/*
  CALLBACKS
*/
void onCallReceived(const DMRCallInfo &callInfo) {
  Serial.println("\n┌─ INCOMING CALL ─────────────┐");
  Serial.println("│ From: 0x" + String(callInfo.contactID, HEX));
  Serial.println("│ Type: " + String(callInfo.callType == CALL_PRIVATE ? "PRIVATE" : "GROUP"));
  Serial.println("└─────────────────────────────┘\n");
}

void onCallEnded() {
  Serial.println("\n[Call ended]");
  appState.inCall = false;
}

void onSMSReceived(const DMRSMSMessage &sms) {
  Serial.println("\n┌─ SMS RECEIVED ──────────────┐");
  Serial.println("│ From: 0x" + String(sms.sourceID, HEX));
  Serial.println("│ " + String(sms.message));
  Serial.println("└─────────────────────────────┘\n");
}

void onEmergencyAlarm(uint32_t fromID) {
  Serial.println("\n╔═ EMERGENCY ALERT FROM 0x" + String(fromID, HEX) + " ═╗");
  Serial.println("╚═══════════════════════════════════════╝\n");
}

/*
  SERIAL COMMAND HANDLER
*/
void handleUserInput() {
  String input = Serial.readStringUntil('\n');
  input.trim();
  
  if (input.length() == 0) return;
  
  // Quick commands (single key)
  if (input.length() == 1) {
    char cmd = input[0];
    
    switch(cmd) {
      case 'h':
        printMainMenu();
        break;
      case 'i':
        displayRadioInfo();
        break;
      case 'e':
        endCall();
        break;
      case '?':
        printMainMenu();
        break;
      default:
        Serial.println("Unknown command. Type 'h' for help.");
    }
    return;
  }
  
  // Multi-character commands
  if (input.startsWith("ch ")) {
    uint8_t ch = input.substring(3).toInt();
    switchChannel(ch);
  }
  else if (input.startsWith("call ")) {
    String hex = input.substring(5);
    uint32_t id = (uint32_t)strtol(hex.c_str(), NULL, 16);
    makePrivateCall(id);
  }
  else if (input.startsWith("group ")) {
    String hex = input.substring(6);
    uint32_t id = (uint32_t)strtol(hex.c_str(), NULL, 16);
    makeGroupCall(id);
  }
  else if (input.startsWith("sms ")) {
    parseSMSCommand(input.substring(4));
  }
  else {
    Serial.println("Unknown command. Type 'h' for help.");
  }
}

void parseSMSCommand(const String &params) {
  int spacePos = params.indexOf(' ');
  if (spacePos == -1) {
    Serial.println("Usage: sms <id> <message>");
    return;
  }
  
  String hexStr = params.substring(0, spacePos);
  String message = params.substring(spacePos + 1);
  uint32_t id = (uint32_t)strtol(hexStr.c_str(), NULL, 16);
  
  sendSMS(id, message.c_str(), false);
}

/*
  PRINT MAIN MENU
*/
void printMainMenu() {
  Serial.println("\n┌─ WALKIE-TALKIE COMMANDS ────────────────┐");
  Serial.println("│                                         │");
  Serial.println("│ ch <1-16>       Switch channel          │");
  Serial.println("│                 Example: ch 5           │");
  Serial.println("│                                         │");
  Serial.println("│ call <id>       Make private call       │");
  Serial.println("│                 Example: call 2         │");
  Serial.println("│                                         │");
  Serial.println("│ group <id>      Make group call         │");
  Serial.println("│                 Example: group 100      │");
  Serial.println("│                                         │");
  Serial.println("│ sms <id> <msg>  Send SMS message        │");
  Serial.println("│                 Example: sms 2 Hi there │");
  Serial.println("│                                         │");
  Serial.println("│ e               End current call        │");
  Serial.println("│ i               Show radio info         │");
  Serial.println("│ h               Show this help          │");
  Serial.println("│                                         │");
  Serial.println("└─────────────────────────────────────────┘\n");
}

/*
  APPLICATION FEATURES:
  
  ✓ Channel Switching (1-16)
  ✓ Private Voice Calls
  ✓ Group Voice Calls  
  ✓ SMS Messaging (Private & Group)
  ✓ Real-time Status Display
  ✓ Signal Strength Monitoring
  ✓ Emergency Alerts
  ✓ Call Duration Tracking
  ✓ Radio ID Management
  ✓ Firmware Version Reporting
  
  TYPICAL WORKFLOW:
  1. Start application
  2. Switch to desired channel: ch 1
  3. Check status (automatic display)
  4. Make call: call 2 (or group 100)
  5. End call: e
  6. Send SMS: sms 2 Hello
  
  BUILD ON THIS:
  - Add physical buttons for channel/volume
  - Add OLED/LCD display for visual feedback
  - Add joystick for menu navigation
  - Add SD card for message logging
  - Add GPS for location sharing
*/
