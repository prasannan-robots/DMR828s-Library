/****************************************************
 * MODULAR CUBESAT SIMULATION & COMMUNICATION PLATFORM
 * Controller : ESP32
 * Sensors    : DHT22, BMP280, BMI270+BMM150 IMU, NEO-8M GPS
 * Comm       : DMR828S Radio → Ground Station
 * Mode       : Full telemetry with DMR library
 ****************************************************/

#include <Wire.h>
#include <DHT.h>
#include <Adafruit_BMP085.h>
#include <Arduino_BMI270_BMM150.h>
#include <TinyGPS++.h>
#include <math.h>
#include "DMR828S.h"

/* ============== PIN DEFINITIONS ============== */
#define DHTPIN     4
#define DHTTYPE    DHT22

#define GPS_RX     16
#define GPS_TX     17

// DMR828S uses Serial1 (UART1)
#define DMR_RX     26
#define DMR_TX     27

/* ============== CUBESAT CONFIGURATION ============== */
#define SATELLITE_ID     0x000001       // Unique satellite ID (hex)
#define GROUND_STATION   0x000002       // Ground station receive ID
#define TELEMETRY_GROUP  0x000100       // Group for telemetry broadcast

#define TELEMETRY_INTERVAL 2000         // 2 seconds between telemetry (ms)
#define DMR_BAUD_RATE   57600           // DMR module baud rate

/* ============== SENSOR OBJECTS ============== */
DHT dht(DHTPIN, DHTTYPE);
Adafruit_BMP085 bmp;
TinyGPSPlus gps;

HardwareSerial GPS_Serial(2);           // UART2 for GPS
DMR828S dmr(Serial1);                   // UART1 for DMR (pins 26, 27)

/* ============== TELEMETRY DATA STRUCTURE ============== */
struct TelemetryData {
  float temperature;
  float humidity;
  float pressure;
  float altitude;
  float roll;
  float pitch;
  float yaw;
  float latitude;
  float longitude;
  uint32_t timestamp;
  uint16_t sequence;
};

/* ============== STATUS FLAGS & TRACKING ============== */
bool bmp_ok = false;
bool imu_ok = false;
bool dmr_ok = false;
uint16_t telemetry_count = 0;
unsigned long last_telemetry_time = 0;

/* ============== CALLBACKS FOR DMR EVENTS ============== */

/**
 * Called when a status request is received from ground station
 */
void onStatusRequestReceived(uint32_t fromID) {
  Serial.println("[DMR] Status request from 0x" + String(fromID, HEX));
  
  // Send immediate status response
  String statusMsg = "SAT_STATUS: OK";
  dmr.sendSMS(fromID, statusMsg.c_str(), false);
}

/**
 * Called when configuration command is received
 */
void onCommandReceived(const DMRSMSMessage &sms) {
  Serial.println("[DMR] Command received from 0x" + String(sms.sourceID, HEX));
  Serial.println("[CMD] " + String(sms.message));
  
  // Parse and execute commands
  String cmd = String(sms.message);
  
  if (cmd.startsWith("DUMP")) {
    // Send a single telemetry dump on demand
    dmr.sendSMS(sms.sourceID, "DUMP_REQUESTED", false);
  }
  else if (cmd.startsWith("RESET")) {
    // Acknowledge reset command
    dmr.sendSMS(sms.sourceID, "RESET_ACK", false);
  }
}

/* ============== SETUP ============== */
void setup() {
  Serial.begin(115200);
  delay(500);
  
  Serial.println("\n\n╔════════════════════════════════════════╗");
  Serial.println("║  CUBESAT SIMULATION - DMR TELEMETRY    ║");
  Serial.println("║  Starting initialization...            ║");
  Serial.println("╚════════════════════════════════════════╝\n");

  // -------- Initialize I2C --------
  Wire.begin(21, 22);
  Serial.println("[INIT] I2C bus initialized");

  // -------- Initialize DHT22 --------
  dht.begin();
  Serial.println("[INIT] DHT22 temperature/humidity sensor ready");

  // -------- Initialize BMP280 --------
  bmp_ok = bmp.begin(0x76);
  if (bmp_ok) {
    Serial.println("[INIT] BMP280 barometer initialized");
  } else {
    Serial.println("[WARN] BMP280 failed - using simulated data");
  }

  // -------- Initialize IMU (BMI270 + BMM150) --------
  if (IMU.begin()) {
    imu_ok = true;
    Serial.println("[INIT] IMU (BMI270+BMM150) initialized");
  } else {
    Serial.println("[WARN] IMU init failed - using simulated data");
  }

  // -------- Initialize GPS --------
  GPS_Serial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  Serial.println("[INIT] GPS (UART2) ready");

  // -------- Initialize DMR828S Module --------
  Serial.println("[INIT] Starting DMR828S initialization...");
  dmr.begin(DMR_BAUD_RATE);           // Initialize at 57600 baud
  delay(1000);
  
  dmr.enableDebug(false);              // Set to true for protocol debugging
  
  // Configure satellite radio parameters
  dmr.setRadioID(SATELLITE_ID);       // Set unique satellite ID
  dmr.setChannel(1);                  // Use channel 1
  dmr.setVolume(5);                   // Mid-range volume
  dmr.setColorCode(1);                // Standard color code
  dmr.setTimeSlot(1);                 // DMR time slot
  dmr.setTXPower(3);                  // Maximum transmit power
  
  // Set up callbacks for incoming messages
  dmr.setSMSReceivedCallback(onCommandReceived);
  
  dmr_ok = true;
  Serial.println("[INIT] DMR828S ready (ID: 0x" + String(SATELLITE_ID, HEX) + ")");
  
  Serial.println("\n✓ CubeSat Simulation Platform Initialized\n");
}

/* ============== ATTITUDE COMPUTATION ============== */
/**
 * Compute roll, pitch, yaw from accelerometer and magnetometer
 * Uses simplified formula suitable for low-rate telemetry
 */
void computeAttitude(float ax, float ay, float az,
                     float mx, float my,
                     float &roll, float &pitch, float &yaw) {
  
  // Normalize accelerometer
  float accel_mag = sqrt(ax*ax + ay*ay + az*az);
  if (accel_mag > 0) {
    ax /= accel_mag;
    ay /= accel_mag;
    az /= accel_mag;
  }
  
  // Roll and pitch from accelerometer
  roll  = atan2(ay, az) * 180.0 / PI;
  pitch = atan2(-ax, sqrt(ay*ay + az*az)) * 180.0 / PI;
  
  // Yaw from magnetometer
  yaw = atan2(my, mx) * 180.0 / PI;
}

/* ============== TELEMETRY COLLECTION ============== */
/**
 * Collect all sensor data and populate telemetry structure
 */
void collectTelemetry(TelemetryData &data) {
  
  // -------- Thermal Control System (TCS) --------
  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();
  if (isnan(temp) || isnan(hum)) {
    // Simulate with realistic orbital thermal cycling
    float cycle_pos = fmod(millis() / 10000.0, 1.0);
    temp = 25.0 + 15.0 * sin(cycle_pos * 2 * PI);
    hum  = 40.0 + 10.0 * cos(cycle_pos * 2 * PI);
  }
  data.temperature = temp;
  data.humidity = hum;

  // -------- Power & Environment (Pressure/Altitude) --------
  if (bmp_ok) {
    data.pressure = bmp.readPressure() / 100.0;
    data.altitude = bmp.readAltitude(1013.25);
  } else {
    // Simulate altitude profile (simple sinusoidal)
    float phase = fmod(millis() / 30000.0, 1.0);
    data.altitude = 400.0 + 100.0 * sin(phase * 2 * PI);
    data.pressure = 1013.0 - (data.altitude / 10.0);
  }

  // -------- Attitude Determination & Control (ADCS) --------
  float ax=0, ay=0, az=0, mx=0, my=0, mz=0;
  
  if (imu_ok) {
    if (IMU.accelerationAvailable())
      IMU.readAcceleration(ax, ay, az);
    if (IMU.magneticFieldAvailable())
      IMU.readMagneticField(mx, my, mz);
  } else {
    // Simulate rotating satellite
    float phase = fmod(millis() / 5000.0, 1.0);
    ax = sin(phase * 2 * PI);
    ay = cos(phase * 2 * PI);
    az = 0.1;
    mx = cos(phase * 2 * PI);
    my = sin(phase * 2 * PI);
    mz = 0.1;
  }
  
  computeAttitude(ax, ay, az, mx, my, data.roll, data.pitch, data.yaw);

  // -------- Navigation (GPS) --------
  while (GPS_Serial.available()) {
    gps.encode(GPS_Serial.read());
  }
  
  if (gps.location.isValid()) {
    data.latitude  = gps.location.lat();
    data.longitude = gps.location.lng();
  } else {
    // Chennai, India as default location
    data.latitude  = 12.9716;
    data.longitude = 80.0431;
  }

  // -------- Metadata --------
  data.timestamp = millis() / 1000;
  data.sequence  = telemetry_count++;
}

/* ============== TELEMETRY TRANSMISSION ============== */
/**
 * Format telemetry as compact string and send via DMR SMS
 * Format: $SAT,SEQ,T,H,P,ALT,R,P,Y,LAT,LON*
 */
void sendTelemetryDMR(const TelemetryData &data) {
  
  // Create compact telemetry string (fits in 143 char SMS limit)
  String packet = "$SAT," +
    String(data.sequence) + "," +
    String(data.temperature, 1) + "," +
    String(data.humidity, 1) + "," +
    String(data.pressure, 0) + "," +
    String(data.altitude, 0) + "," +
    String(data.roll, 1) + "," +
    String(data.pitch, 1) + "," +
    String(data.yaw, 1) + "," +
    String(data.latitude, 4) + "," +
    String(data.longitude, 4);
  
  if (packet.length() > 143) {
    packet = packet.substring(0, 140) + "...";
  }

  // Method 1: Send as GROUP SMS (recommended for telemetry beacon)
  // This broadcasts to all group members
  dmr.sendSMS(TELEMETRY_GROUP, packet.c_str(), true);
  
  // Method 2: Send to specific ground station
  // dmr.sendSMS(GROUND_STATION, packet.c_str(), false);

  // Local debug output
  Serial.print("[TEL] Seq ");
  Serial.print(data.sequence);
  Serial.print(" - T:");
  Serial.print(data.temperature, 1);
  Serial.print("C H:");
  Serial.print(data.humidity, 1);
  Serial.print("% Alt:");
  Serial.print(data.altitude, 0);
  Serial.print("m Lat:");
  Serial.print(data.latitude, 4);
  Serial.print(" Lon:");
  Serial.println(data.longitude, 4);
}

/**
 * Alternative: Send detailed telemetry via multiple packets
 */
void sendDetailedTelemetry(const TelemetryData &data) {
  // Packet 1: Environmental data
  String pkt1 = "ENV," + String(data.sequence) + "," +
                String(data.temperature, 1) + "," +
                String(data.humidity, 1) + "," +
                String(data.pressure, 0);
  dmr.sendSMS(TELEMETRY_GROUP, pkt1.c_str(), true);
  delay(100);

  // Packet 2: Orientation data
  String pkt2 = "ATT," + String(data.sequence) + "," +
                String(data.roll, 1) + "," +
                String(data.pitch, 1) + "," +
                String(data.yaw, 1);
  dmr.sendSMS(TELEMETRY_GROUP, pkt2.c_str(), true);
  delay(100);

  // Packet 3: Position data
  String pkt3 = "POS," + String(data.sequence) + "," +
                String(data.latitude, 4) + "," +
                String(data.longitude, 4) + "," +
                String(data.altitude, 0);
  dmr.sendSMS(TELEMETRY_GROUP, pkt3.c_str(), true);
}

/* ============== MAIN LOOP ============== */
void loop() {
  
  // Keep DMR module updated (process incoming messages, maintain connection)
  dmr.update();

  // Send telemetry at regular intervals
  if (millis() - last_telemetry_time >= TELEMETRY_INTERVAL) {
    last_telemetry_time = millis();

    // Collect sensor data
    TelemetryData telemetry;
    collectTelemetry(telemetry);

    // Transmit via DMR
    sendTelemetryDMR(telemetry);
    
    // Optionally send detailed multi-packet telemetry every N beacons
    if (telemetry_count % 10 == 0) {
      // sendDetailedTelemetry(telemetry);
    }

    // Check DMR module status periodically
    if (telemetry_count % 30 == 0) {
      DMRModuleStatus status = dmr.getModuleStatus();
      uint8_t rssi = dmr.getRSSI();
      
      Serial.print("[SYS] DMR Status: ");
      switch(status) {
        case STATUS_RECEIVING:     Serial.print("RECEIVING"); break;
        case STATUS_TRANSMITTING:  Serial.print("TRANSMITTING"); break;
        case STATUS_STANDBY:       Serial.print("STANDBY"); break;
        default:                   Serial.print("UNKNOWN");
      }
      Serial.println(" | RSSI: " + String(rssi));
    }
  }

  delay(10);  // Prevent watchdog timeout
}

/*
  ============================================================================
  GROUND STATION RECEIVER CODE (Reference)
  ============================================================================
  
  The ground station should be configured to:
  1. Monitor TELEMETRY_GROUP (0x000100) on the same frequency
  2. Parse incoming SMS messages with format: $SAT,SEQ,T,H,P,ALT,R,P,Y,LAT,LON
  3. Log all telemetry packets with timestamps
  4. Send periodic STATUS requests to SATELLITE_ID (0x000001)
  
  Example parsing in ground station:
  
    if (message.startsWith("$SAT,")) {
      String data = message.substring(5);  // Remove header
      
      int fields[11];
      int count = 0;
      int start = 0;
      
      for (int i = 0; i < data.length(); i++) {
        if (data[i] == ',') {
          fields[count++] = data.substring(start, i).toInt();
          start = i + 1;
        }
      }
      
      // Now: fields[0]=sequence, fields[1]=temp, fields[2]=humidity, etc.
      uint16_t seq = fields[0];
      float temp = fields[1] / 10.0;
      float humidity = fields[2] / 10.0;
      // ... and so on
    }
  
  ============================================================================
*/
