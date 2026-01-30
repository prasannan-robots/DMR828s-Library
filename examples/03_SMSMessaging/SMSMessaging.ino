/*
  DMR828S SMS Messaging Example
  
  This example demonstrates:
  - Sending SMS messages
  - Receiving SMS messages
  - Handling SMS callbacks
  - Message formatting and validation
*/

#include "DMR828S.h"

DMR828S dmr(Serial2);

// Message storage for received SMS
struct ReceivedMessage {
  uint32_t fromID;
  String message;
  unsigned long timestamp;
  bool isValid;
};

ReceivedMessage lastMessage;
unsigned long messageCount = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("\n\nDMR828S SMS Messaging Example");
  Serial.println("==============================\n");
  
  // Initialize DMR module
  dmr.begin(57600);
  dmr.enableDebug(false);
  
  // Configure radio
  dmr.setRadioID(0x000001);
  dmr.setChannel(1);
  dmr.setVolume(5);
  dmr.setColorCode(1);
  dmr.setTimeSlot(1);
  
  // Set SMS callback
  dmr.setSMSReceivedCallback(onSMSReceived);
  
  printMenu();
  
  Serial.println("\nWaiting for incoming SMS messages...");
}

void loop() {
  // Keep module updated
  dmr.update();
  
  // Handle serial commands
  if (Serial.available()) {
    handleSerialCommand();
  }
  
  delay(50);
}

/*
  SEND SMS TO A SPECIFIC CONTACT (Private SMS)
*/
void sendPrivateSMS(uint32_t recipientID, const char* message) {
  if (!message || strlen(message) == 0) {
    Serial.println("Error: Message cannot be empty.");
    return;
  }
  
  if (strlen(message) > 143) {
    Serial.println("Error: Message too long (max 143 characters).");
    return;
  }
  
  Serial.println("\nSending PRIVATE SMS:");
  Serial.println("To: 0x" + String(recipientID, HEX));
  Serial.println("Message: " + String(message));
  
  // Send the SMS
  // Third parameter: false = private SMS, true = group SMS
  dmr.sendSMS(recipientID, message, false);
  
  Serial.println("SMS sent!");
}

/*
  SEND SMS TO A GROUP (Group SMS)
*/
void sendGroupSMS(uint32_t groupID, const char* message) {
  if (!message || strlen(message) == 0) {
    Serial.println("Error: Message cannot be empty.");
    return;
  }
  
  if (strlen(message) > 143) {
    Serial.println("Error: Message too long (max 143 characters).");
    return;
  }
  
  Serial.println("\nSending GROUP SMS:");
  Serial.println("To Group: 0x" + String(groupID, HEX));
  Serial.println("Message: " + String(message));
  
  // Send group SMS
  dmr.sendSMS(groupID, message, true);
  
  Serial.println("Group SMS sent!");
}

/*
  CALLBACK: Called when SMS is received
*/
void onSMSReceived(const DMRSMSMessage &sms) {
  messageCount++;
  
  Serial.println("\n*** NEW SMS RECEIVED ***");
  Serial.println("Message #" + String(messageCount));
  Serial.println("From: 0x" + String(sms.sourceID, HEX));
  
  // Determine if private or group
  String smsType = (sms.type == 0x01) ? "PRIVATE" : "GROUP";
  Serial.println("Type: " + smsType);
  
  Serial.println("Length: " + String(sms.length) + " characters");
  Serial.println("Text: " + String(sms.message));
  Serial.println("Time: " + String(millis() / 1000) + " seconds");
  Serial.println("========================\n");
  
  // Store in memory
  lastMessage.fromID = sms.sourceID;
  lastMessage.message = String(sms.message);
  lastMessage.timestamp = millis();
  lastMessage.isValid = sms.valid;
}

/*
  GET LAST RECEIVED MESSAGE
*/
void showLastMessage() {
  if (!lastMessage.isValid) {
    Serial.println("No messages received yet.");
    return;
  }
  
  Serial.println("\n--- Last Message ---");
  Serial.println("From: 0x" + String(lastMessage.fromID, HEX));
  Serial.println("Message: " + lastMessage.message);
  
  unsigned long ago = millis() - lastMessage.timestamp;
  Serial.println("Received " + String(ago / 1000) + " seconds ago");
  Serial.println("");
}

/*
  SHOW MESSAGE STATISTICS
*/
void showMessageStats() {
  Serial.println("\n--- Message Statistics ---");
  Serial.println("Total messages received: " + String(messageCount));
  Serial.println("Last message from: 0x" + String(lastMessage.fromID, HEX));
  Serial.println("");
}

/*
  SERIAL COMMAND HANDLER
*/
void handleSerialCommand() {
  String input = Serial.readStringUntil('\n');
  input.trim();
  
  if (input.length() == 0) return;
  
  // Single character commands
  if (input.length() == 1) {
    switch(input[0]) {
      case 'h':
        printMenu();
        break;
      case 'l':
        showLastMessage();
        break;
      case 's':
        showMessageStats();
        break;
      default:
        Serial.println("Unknown command. Type 'h' for help.");
    }
    return;
  }
  
  // Parse multi-character commands
  if (input.startsWith("send ")) {
    parseAndSendSMS(input.substring(5));
  }
  else if (input.startsWith("group ")) {
    parseAndSendGroupSMS(input.substring(6));
  }
  else {
    Serial.println("Unknown command. Type 'h' for help.");
  }
}

/*
  PARSE AND SEND PRIVATE SMS
  Format: send <hex_id> <message>
  Example: send 2 Hello World
*/
void parseAndSendSMS(const String &input) {
  int spacePos = input.indexOf(' ');
  
  if (spacePos == -1) {
    Serial.println("Error: Usage is 'send <hex_id> <message>'");
    Serial.println("Example: send 2 Hello there!");
    return;
  }
  
  String hexStr = input.substring(0, spacePos);
  String message = input.substring(spacePos + 1);
  
  uint32_t recipientID = (uint32_t)strtol(hexStr.c_str(), NULL, 16);
  
  sendPrivateSMS(recipientID, message.c_str());
}

/*
  PARSE AND SEND GROUP SMS
  Format: group <hex_id> <message>
*/
void parseAndSendGroupSMS(const String &input) {
  int spacePos = input.indexOf(' ');
  
  if (spacePos == -1) {
    Serial.println("Error: Usage is 'group <hex_id> <message>'");
    Serial.println("Example: group 100 Hello group!");
    return;
  }
  
  String hexStr = input.substring(0, spacePos);
  String message = input.substring(spacePos + 1);
  
  uint32_t groupID = (uint32_t)strtol(hexStr.c_str(), NULL, 16);
  
  sendGroupSMS(groupID, message.c_str());
}

/*
  PRINT COMMAND MENU
*/
void printMenu() {
  Serial.println("\n========== SMS MENU ==========");
  Serial.println("send <id> <msg>  - Send private SMS");
  Serial.println("                   Example: send 2 Hello!");
  Serial.println("                   Example: send ABC Hi there!");
  Serial.println("");
  Serial.println("group <id> <msg> - Send group SMS");
  Serial.println("                   Example: group 100 Group message");
  Serial.println("");
  Serial.println("l                - Show last received message");
  Serial.println("s                - Show message statistics");
  Serial.println("h                - Show this help menu");
  Serial.println("=============================\n");
}

/*
  SMS MESSAGE LIMITS:
  - Maximum length: 143 characters (144 in struct, 1 for null terminator)
  - Character encoding: ASCII (7-bit)
  - Message types: Private (0x01) or Group (0x02)
  
  HEX ID FORMAT:
  - Radio IDs are 24-bit hex values
  - Format: 0x000000 to 0xFFFFFF
  - Shorthand: 0x2 becomes 0x000002
  - In this example, use hex values without 0x prefix
  
  SENDING TIPS:
  - Messages are queued and sent when possible
  - Check module status to ensure it's not busy
  - Group messages reach all group members
  - Private messages are one-to-one
  
  RECEIVING:
  - Callback fires automatically on SMS receipt
  - Message is stored in the parameter struct
  - Always check if message is valid
*/
