// Sender - v1.4.03
//  * Added handling of the "F" command (One-Wire Failure) sode to send failure info the receiver.

// Sender - v1.4.02
//  * Added "P" packet to indicate start of 1-wire setup, sent before powering up the 1-wire board. 
//  This allows the Receiver to know that the Sender is attempting to set up the 1-wire board.
//  * Added a printout of the reason a reset occured when a wake up is expected.
//  If a 0 is detected on a wake up then the esp_reset_reason() function is called to determine the 
//  reason for the reset. The reason is added to the Telegram /Trace output.
//  esp_reset_reason():
//  1=POWERON, 3=SW, 4=LEGACY_WDT, 5=DEEPSLEEP, 6=SDIO, 7=TG0WDT, 8=TG1WDT, 9=RTCWDT
//  10=INTRUSION, 11=TGWDT_CPU, 12=SW_CPU_RESET, 13=RTCWDT_CPU, 14=EXT_CPU, 15=VBAT, 16=BROWNOUT

// Sender - v1.4.01
//  * Added variable, WiFiReady to show that the WiFi is initialized.
//  * Added a variable to denote how the Sender has started, wakeUpMethod:
/*
    ESP_SLEEP_WAKEUP_UNDEFINED (0): Reset was not caused by exit from deep sleep (fresh start). 
    ESP_SLEEP_WAKEUP_EXT0 (2): Wake-up caused by external signal using RTC_IO (typically single pin). 
    ESP_SLEEP_WAKEUP_EXT1 (3): Wake-up caused by external signal using RTC_CNTL (supports multiple GPIOs). 
    ESP_SLEEP_WAKEUP_TIMER (4): Wake-up caused by a timer expiration. 
    ESP_SLEEP_WAKEUP_TOUCHPAD (5): Wake-up caused by a touchpad event. 
    ESP_SLEEP_WAKEUP_ULP (6): Wake-up caused by the ULP (Ultra-Low Power) coprocessor program. 
    ESP_SLEEP_WAKEUP_GPIO (7): Wake-up caused by GPIO (light sleep only on ESP32, S2, and S3). 
    ESP_SLEEP_WAKEUP_UART (8): Wake-up caused by UART activity (light sleep only). 
    ESP_SLEEP_WAKEUP_WIFI (9): Wake-up caused by Wi-Fi (light sleep only). 
    ESP_SLEEP_WAKEUP_COCPU (10): Wake-up caused by COCPU interrupt. 
    ESP_SLEEP_WAKEUP_COCPU_TRAP_TRIG (11): Wake-up caused by COCPU crash. 
    ESP_SLEEP_WAKEUP_BT (12): Wake-up caused by Bluetooth (light sleep only). 
  */

//
// Sender - v1.4.00
//  * Changed the sub version number from V1.2.xx to V1.4.xx to indicate a major change in the Sender code.
//  * Removed Temperature update while in OTA mode.
//  * Added  sending the "C" packet in order to look for the "V" packet from the Receiver to update the OTA active flag.
//
// Sender - v1.2.04
//  * Fixed the sending of the "D" packet to the Receiver before turning on the aux 3 volts that powers up the 1-wire board. 
//    There was another power up call before the "D" command was sent in the Setup.
//  * Added a LORA_fail_flag and one_wire_fail_flag on a failure to init the LORA or the DS2484. This prevents
//    Sending out packets to the Receiver for the remaining time of the sleep cycle, where it will try to communicate again.
//  * Split the "D" packet so as not to send the water detector status when the one-wire is not powered up.
//  * Added the "W" packet for the water detectors.
//
// Sender - v1.2.03
//  * Modified the sequence of the command from the Sender to the Receiver to implement a watchdog. The Receiver will use this
//    to indicate that the Sender is alive regardless of whether it is transmitting t/c data. 
//    When the Sender wakes up it will send a "D" packet to the Receiver first, before turning on the aux 3 volts that powers up the 1-wire board.
//    If the Receiver does not receive a "D" packet from the Sender within 2 minutes, it will assume that the Sender is not 
//    functioning and will send an alert to the operator via email (if configured).
//    This will determine if the loss of temperature readings is due to a failure of the 1-wire board or a failure of the Sender itself.
//
// Sender - V1.2.02
//  * Added Sender CPU temperature reading and transmission to Receiver on every cycle, displayed on 
//    OLED and sent to Receiver for display on web page and OLED)
//  * Added a wifi access point to allow OTA updates of the Sender firmware using the ESP2SOTA library. 
//    When the Debug Mode magnetic switch is made, the Sender will stay awake and start a WiFi access point for 
//    OTA updates. The access point is called "Gilboa_Sender" and has a password of "Gilboa_Sender".
//    The access point is configured to have a static IP address of 192.168.4.2.

// Sender - v1.2.01
// * Added Water detection - Water is detected between an open wire and the open ground wire next to it at the bottom of the sensor vinyl tube.
// * There are two water sensors, one at the bottom of the vinyl tube and one a few inches above it.
// * The sense of the water state is conveyed by two binary variables sent to the Receiver on the D, packet: water_bottom_detected and water_top_detected.

// Sender - v1.2.00
// * Send temps in string T,ROM address,temperature
// * aux_sleep_minutes,OLED_flag_from_receiver,debug_flag_from_receiver are stored in RTC memory and survive deep sleep
// * After data is sent, delay then wait for a packet from the Receiver (V,aux_sleep_minutes,OLED_flag_from_receiver,debug_flag_from_receiver)
// * Send data in string D,battery voltage,sender_version,SLEEP_MINUTES,aux_sleep_minutes,OLED_flag_from_receiver,debug_flag_from_receiver
// * Added flag in the Receiver to tell the Sender to enter debug mode (debug_flag_from_receiver)
// * Added the flag to tell the Sender to enter OLED active mode (OLED_flag_from_receiver)
// * Both flags are stored in NVS and survive deep sleep/power cycle
// * Added aux_sleep_minutes to allow changing of sleep time from Receiver
// * On first boot after power-on, default values are used and NVS is not read
// * After first boot, operator variables are loaded from NVS and saved on changes

// Sender - v1.1.01
// GPIO 2 = Debug mode - On a transition from low to high, stay awake, exit debug mode when signal is low
// Send version number to receiver 
// If a theralcouple data is missing, send -196.6 to indicate no data (future)

// Sender - v1.0.04
// GPIO 4 = OLED BLANK SWITCH
// Short GPIO 4 to GND = OLED OFF
// Open = OLED ON
// NEW: On wake-up, read ALL probes immediately (parallel conversion)
// Then send EVERY reading to receiver with NO delays
// ONLY enter sleep AFTER all readings have been sent
//

#define sender_version "v1.4.03"

#include <RadioLib.h>
#include <SPI.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <Adafruit_DS248x.h>
#include <Preferences.h>

// WiFi Server for OTA updates
#include <WiFi.h>
#include <WiFiAP.h>
#include <WebServer.h>
/* INCLUDE ESP2SOTA LIBRARY */
#include <ESP2SOTA.h>

const char* ssid = "Gilboa_Sender";
const char* password = "Gilboa_Sender";

WebServer server(80);

// These are the pins for the LoRa module. The LoRa module is an SX1262, and it is connected to the microcontroller using SPI. The CS pin is used to select the LoRa module, the DIO1 pin is used for interrupts, the RST pin is used to reset the module, and the BUSY pin is used to check if the module is busy.
#define LORA_MOSI 10
#define LORA_MISO 11
#define LORA_SCK  9
#define LORA_CS   8
#define LORA_RST  12
#define LORA_BUSY 13
#define LORA_DIO1 14
#define LORA_FREQ 915.0f

int retryCount = 0; // Retry count for sending a packet

// Number of 1-wire sensors
#define NUMBER_1WIRE_TEMPERATURE_SENSORS 14 ; Number of Temperature probes
#define NUMBER_1WIRE_WATER_DETECTORS 1 ; Number of Water detection sensors (DS2413)

// These are the pins for the DS2484 1-Wire master. The VEXT_CTRL_PIN is used to control power to the DS2484, and the ADC_CTRL_PIN is used to control power to the battery voltage measurement circuit.
#define VEXT_CTRL_PIN 36
#define DS248X_ADDRESS 0x18
#define DS18B20_FAMILY_CODE 0x28
#define DS18B20_CMD_CONVERT_T 0x44
#define DS18B20_CMD_MATCH_ROM 0x55
#define DS18B20_CMD_READ_SCRATCHPAD 0xBE
#define DS18B20_CMD_SEARCH_ROM 0xF0

// These are the two water detection sensors. They work by having an open wire and an open ground wire next to each other at the bottom of the vinyl tube. When water is present, it creates a conductive path between the two wires, which can be detected by the microcontroller.
#define DS2413_FAMILY_CODE 0x3A
#define DS2413_CMD_READ 0xF5

// Battery voltage measurement
#define BATTERY_PIN 1
#define ADC_CTRL_PIN 37
#define BATTERY_SAMPLES 20

// <<< OLED ACTIVE SWITCH >>>
#define OLED_ACTIVE_PIN 4          // Pull to 3 volt = OLED ON
bool oledCurrentlyActive = false;

// <<< Debug Mode - GPIO 2 - high to stay awake >>>
#define OTA_Mode_PIN 2  // GPIO pin for OTA Mode Deep Sleep interupt
#define OTA_State_PIN 7 // GPIO pin to indicate OTA State HIGH=OTA Mode

#define variable_update_time_in_OTA 30 // Timeout for OTA variable update in seconds
int variable_update_counter = variable_update_time_in_OTA; // Counter for OTA variable update timeout

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, 21);
SX1262 LoRa = new Module(LORA_CS, LORA_DIO1, LORA_RST, LORA_BUSY);
Adafruit_DS248x ds248x;

Preferences prefs;

uint8_t roms[14][8];
uint8_t ds2413Rom[8];                 // Single DS2413 water detect ROM
bool hasDS2413 = false;               // Flag: do we have a DS2413?

float Sender_temp_farenheit = 0.0f;   // Sender CPU temperature in Fahrenheit
float batteryV = 0.0f;                        // Battery voltage

float temperatures[14];
String water_bottom_detected = "N/A"; // "N/A", "Y" or "N" to indicate if water is detected at the bottom sensor
String water_top_detected = "N/A"; // "N/A", "Y" or "N" to indicate if water is detected at the top sensor
int deviceCount = 0;

bool allReadingsSent = false;     // Track if all temps transmitted
int delayBetweenPackets = 200; // Delay time between sending of packets (ms) 200 old
unsigned long cycleStartTime = 0;
const unsigned long MAX_WAIT_MS = 2000; // Max wait time for receiver responce

const int SLEEP_MINUTES = 30; //Default Sleep time between readings

// === RTC MEMORY VARIABLES (survive deep sleep) ===
RTC_DATA_ATTR int     aux_sleep_minutes       = 0;   // default only on first boot
RTC_DATA_ATTR bool    OLED_flag_from_receiver  = false;
RTC_DATA_ATTR bool    debug_flag_from_receiver = false;
RTC_DATA_ATTR int    OTA_flag_from_receiver   = 0;

// Flag to detect first boot after power-on (survives deep sleep too)
RTC_DATA_ATTR bool    vars_initialized = false;

bool inSleepMode = false;
bool justWokeUp = true;
int wakeUpMethod = 0 ; //Wake up method
int resetMethod = 0; //Reset method
unsigned long elapsedSeconds;

bool one_wire_setup_complete = false; // 1st pass flag for 1-wire setup
bool one_wire_fail_flag = false; // 1-wire setup fail flag
bool LORA_fail_flag = false; // LoRa setup fail flag

bool WiFiReady; // WiFi initialized and ready for OTA

String lastRssiStr = "N/A";

// === NVS: Load/Save Operator Variables ===
void loadOperatorVars() {
  prefs.begin("operator", true);
  if (!vars_initialized) {
    aux_sleep_minutes       = prefs.getInt("aux_sleep", aux_sleep_minutes);
    OLED_flag_from_receiver  = prefs.getBool("oled_flag", OLED_flag_from_receiver);
    debug_flag_from_receiver = prefs.getBool("debug_flag", debug_flag_from_receiver);
    OTA_flag_from_receiver   = prefs.getInt("ota_flag", OTA_flag_from_receiver);
    Serial.printf("Loaded operator vars: aux_sleep=%d, OLED_flag=%d, debug_flag=%d, OTA_flag=%d\n",
                aux_sleep_minutes, OLED_flag_from_receiver, debug_flag_from_receiver, OTA_flag_from_receiver);
  }
  prefs.end();

}

void saveOperatorVars() {
  prefs.begin("operator", false);
  prefs.putInt("aux_sleep", aux_sleep_minutes);
  prefs.putBool("oled_flag", OLED_flag_from_receiver);
  prefs.putBool("debug_flag", debug_flag_from_receiver);
  prefs.putInt("ota_flag", OTA_flag_from_receiver);
  prefs.end();
  Serial.println("Operator variables saved to NVS");
}

void ds2484_power_on() {
  pinMode(VEXT_CTRL_PIN, OUTPUT);
  digitalWrite(VEXT_CTRL_PIN, LOW);
  delay(10); 
}

void ds2484_power_off() {
  digitalWrite(VEXT_CTRL_PIN, HIGH);
}

float readBatteryVoltage() {
  #define ADC_READ_STABILIZE 10
  digitalWrite(ADC_CTRL_PIN, HIGH);
  delay(ADC_READ_STABILIZE);
  uint32_t raw = 0;
  for (int i = 0; i < BATTERY_SAMPLES; i++) raw += analogRead(BATTERY_PIN);
  raw /= BATTERY_SAMPLES;
  digitalWrite(ADC_CTRL_PIN, LOW);
  return 5.42 * (3.3 / 4096.0) * raw;
}

bool readDS2413PIO(uint8_t *rom, uint8_t &pioLogic) {
  if (!ds248x.OneWireReset()) {
    Serial.println("1-Wire reset failed before reading DS2413");
    return false;
  }
  // Match ROM
  ds248x.OneWireWriteByte(0x55);  // Match ROM command
  for (int j = 0; j < 8; j++) {
    ds248x.OneWireWriteByte(rom[j]);
  }
  // Send Read PIO Registers command
  ds248x.OneWireWriteByte(0xF5);
  ds248x.OneWireReadByte(&pioLogic);  // PIO Logic State
  Serial.printf("DS2413 PIO Data: 0x%02X  \n", pioLogic);
  // PIO logic bits: bit 4 = PIOA, bit 6 = PIOB, bits 7-4 should be complement of bits 3-0
  // PIO = 0 B 0 A  1 ~B 1 ~A 
  // Check if we got a valid responce, bits 7-4 should be the complement of bits 3-0, if not, we likely have a read error
  if (((pioLogic & 0xF0) >> 4) != (~pioLogic & 0x0F)) {
    Serial.println("DS2413 PIO read error - invalid data");
    return false;
  }
  return true;
}


  bool initDS2484() {
  if (!ds248x.begin()) return false;
  Wire1.setClock(400000);
  return true;
}

float readTemperature(uint8_t *rom) {
  if (!ds248x.OneWireReset()) return -127.0;
  ds248x.OneWireWriteByte(DS18B20_CMD_MATCH_ROM);
  for (int i = 0; i < 8; i++) ds248x.OneWireWriteByte(rom[i]);
  ds248x.OneWireWriteByte(DS18B20_CMD_CONVERT_T);
  delay(750);

  if (!ds248x.OneWireReset()) return -127.0;
  ds248x.OneWireWriteByte(DS18B20_CMD_MATCH_ROM);
  for (int i = 0; i < 8; i++) ds248x.OneWireWriteByte(rom[i]);
  ds248x.OneWireWriteByte(DS18B20_CMD_READ_SCRATCHPAD);

  uint8_t data[9];
  for (int i = 0; i < 9; i++) ds248x.OneWireReadByte(&data[i]);
  int16_t raw = (data[1] << 8) | data[0];
  return raw / 16.0;
}

// <<< OLED ACTIVE CONTROL >>>
void updateOledActiveState() {
  bool switchState = (digitalRead(OLED_ACTIVE_PIN) == HIGH || OLED_flag_from_receiver == true);

  Serial.printf("OLED ACTIVE SWITCH STATE: %s \n oledCurrentlyActive: %s\n inSleepMode: %s\n", switchState ? "HIGH (ON)" : "LOW (OFF)", oledCurrentlyActive ? "TRUE" : "FALSE", inSleepMode ? "TRUE" : "FALSE");

  if (!switchState && oledCurrentlyActive && !inSleepMode) {
    Serial.println("OLED ACTIVE SWITCH: False, Turning OLED OFF");
    u8g2.setPowerSave(1);
    oledCurrentlyActive = false;
  }
  //else if (switchState && !oledCurrentlyActive && !inSleepMode) {
  else if (switchState &&  !inSleepMode) {
    Serial.println("OLED ACTIVE SWITCH: True, Turning OLED ON");
    u8g2.setPowerSave(0);
    oledCurrentlyActive = true;
  }
}

// Send a packet with retries if it fails
// PacketString: The string to be sent as a packet
// PacketErrorMsg: The error message to be printed if the transmission fails
// retryCount: The number of times of retry trying to send the packet
void LoRaCommenSendPacket(String PacketString, String PacketErrorMsg, int retryCount) {
  int state;
  retryCount=99;  // Set to 99 if LoRa_fail_flag set to true on entry
  if (LORA_fail_flag == false){
    for (retryCount = 0; retryCount<3; retryCount++) {
      state = LoRa.transmit(PacketString);
      if (state == RADIOLIB_ERR_NONE) {
        Serial.println(PacketString);
        return; // Exit the function if transmission is successful
      } else {
        delay(100); // Short delay before retrying
      }
    }
    Serial.print(PacketErrorMsg); Serial.printf(" (error: %d)\n", state);
  }
}

void sendDataPacket(){
  batteryV = readBatteryVoltage();    // Read battery voltage
  // Read CPU temperature
  float temp_celsius = temperatureRead();
  Sender_temp_farenheit = (temp_celsius * 9.0/5.0) + 32.0;
  Serial.printf("Sender CPU Temp: %.1f °F\n", Sender_temp_farenheit);

  // Send Data packet
  String sendPacket = "D," + String(batteryV, 2) + "," + String(sender_version) + "," + String(SLEEP_MINUTES) 
          + "," + String(aux_sleep_minutes) + "," + String(OLED_flag_from_receiver) + "," + String(debug_flag_from_receiver)
          + "," + String(Sender_temp_farenheit, 1) + "," + String (wakeUpMethod);
  if (wakeUpMethod == 0) {
    sendPacket += "/" + String(resetMethod);
  }
  sendPacket.toUpperCase();
  LoRaCommenSendPacket(sendPacket, "TX failed on Data packet", retryCount); // Send the "D" command
}

// Send "P" packet so the Receiver can send it's variables
void sendPpacket() {
  String sendPacket =  "P"; // Complete packet indicator;
  LoRaCommenSendPacket(sendPacket, "TX failed on P packet", retryCount); // Send the "P" command
  delay(delayBetweenPackets); // Short delay between packets
}

// Send "OWF" packet designating that the One Wire has failed
void sendOWFPacket() {
  String sendPacket =  "F"; // One-Wire Failure packet indicator;
  LoRaCommenSendPacket(sendPacket, "TX failed on OWF packet", retryCount); // Send the "OWF" command
  delay(delayBetweenPackets); // Short delay between packets
}

// Send "W" packet to indicate the state of the water detectors
void sendWpacket() {
  String sendPacket = "W," + String(water_bottom_detected) + "," + String(water_top_detected) ;
  sendPacket.toUpperCase();
  LoRaCommenSendPacket(sendPacket, "TX failed on W packet", retryCount); // Send the "W" command
  delay(delayBetweenPackets); // Short delay between packets
}

// Send "H" packet to indicate the state of the hardware inputs
void sendHpacket() {
  String sendPacket = "H," + String(digitalRead(OTA_State_PIN)) + "," + String(OTA_flag_from_receiver);
  sendPacket.toUpperCase();
  LoRaCommenSendPacket(sendPacket, "TX failed on H packet", retryCount); // Send the "H" command
  delay(delayBetweenPackets); // Short delay between packets
}

// Send "C" packet so the Receiver can send it's variables
void sendCpacket() {
  String sendPacket =  "C"; // Complete packet indicator;
  LoRaCommenSendPacket(sendPacket, "TX failed on C packet", retryCount); // Send the "C" command
  delay(delayBetweenPackets); // Short delay between packets
}

// Read and transmit ALL probes immediately on wake
void readAndTransmitAllProbes() {
  String sendPacket = "";
  if (allReadingsSent) return;

  Serial.println(">>> READING AND TRANSMITTING ALL PROBES NOW <<<");

  // Start conversion on ALL probes
  if (ds248x.OneWireReset()) {
    ds248x.OneWireWriteByte(0xCC);  // Skip ROM
    ds248x.OneWireWriteByte(DS18B20_CMD_CONVERT_T);
  }

  delay(750);  // Wait for all to convert

  // Handle OLED display
  if (oledCurrentlyActive) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB08_tr);


    u8g2.drawStr(0, 10, ("Sender: " + String(sender_version)).c_str());
    u8g2.drawStr(0, 20, ("Sensors: " + String(deviceCount)).c_str());
    u8g2.drawStr(0, 30, ("Batt: " + String(batteryV, 2) + "V").c_str());
    u8g2.drawStr(0, 40, ("LORA RSSI: " + lastRssiStr).c_str());
    u8g2.drawStr(0, 50, ("ROM Sleep: " + String(SLEEP_MINUTES) + " min").c_str());
    u8g2.drawStr(0, 60, ("Aux Sleep: " + String(aux_sleep_minutes) + " min").c_str());

    u8g2.sendBuffer();
  }


  // Read and transmit each probe immediately
  // Send Temperature packet
  for (int i = 0; i < deviceCount; i++) {
    temperatures[i] = readTemperature(roms[i]);

    String romStr = "T,";
    for (int j = 0; j < 8; j++) {
      if (roms[i][j] < 16) romStr += "0";
      romStr += String(roms[i][j], HEX);
      if (j < 7) romStr += " ";
    }
    romStr.toUpperCase();
    sendPacket = romStr + "," + String(temperatures[i], 2);
    LoRa.startReceive();
    int state = LoRa.transmit(sendPacket);
    if (state == RADIOLIB_ERR_NONE) {
    Serial.println(sendPacket);
    } else {
      Serial.printf("TX failed on probe %d (error %d)\n", i, state);
    }
    delay(delayBetweenPackets); // Short delay between packets
  }

  // Read the water detector (only one DS2413)
  if (hasDS2413) {
    uint8_t pioLogic;
    if (readDS2413PIO(ds2413Rom, pioLogic)) {
      // Assuming low = water detected (conductive path pulls to ground)
      // PIOA (bit 4) = top sensor, PIOB (bit 6) = bottom sensor
      water_top_detected    = (pioLogic & 0x10) ? "N" : "Y";  // bit 4
      water_bottom_detected = (pioLogic & 0x40) ? "N" : "Y";  // bit 6
      Serial.printf("DS2413 detected - Water Bottom: %s, Water Top: %s\n", 
                    water_bottom_detected.c_str(), water_top_detected.c_str());
    } else {
      water_top_detected    = "ERR";
      water_bottom_detected = "ERR";
      Serial.println("DS2413 read failed");
    }
  } else {
    water_top_detected    = "N/A";
    water_bottom_detected = "N/A";
    Serial.println("No DS2413 water detector found");
  }
  delay(delayBetweenPackets); // Short delay between packets

  // Send the Water detect flags
  sendWpacket(); // Send "W" packet to indicate water detection states

  // Send the Hardware input states
  sendHpacket(); // Send "H" packet to indicate hardware input states

  // Send packet to denote all readings sent  
  sendCpacket(); // Send "C" packet to indicate all readings sent

  allReadingsSent = true;
  Serial.println(">>> ALL READINGS SENT - READY FOR SLEEP <<<");
}

// Listen and wait a set time for a "V,aux,oled,debug,OTA" packet from receiver
void receiveVariablesFromReceiver() {
  unsigned long startWait = millis();
  while (millis() - startWait < MAX_WAIT_MS) {
    String rxPacket;
    int rxState = LoRa.receive(rxPacket);
    if (rxState == RADIOLIB_ERR_NONE && rxPacket.length() > 0) {
      Serial.print("Received during wait: "); Serial.println(rxPacket);
      if (rxPacket.startsWith("V,")) {
        // Split: V,aux_sleep,OLED_flag,debug_flag,OTA_flag
        int c1 = rxPacket.indexOf(',');
        int c2 = rxPacket.indexOf(',', c1 + 1);
        int c3 = rxPacket.indexOf(',', c2 + 1);
        int c4 = rxPacket.indexOf(',', c3 + 1);

        if (c1 > 0 && c2 > c1 && c3 > c2 && c4 > c3) {
          String auxStr   = rxPacket.substring(c1 + 1, c2);
          String oledStr  = rxPacket.substring(c2 + 1, c3);
          String debugStr = rxPacket.substring(c3 + 1, c4);
          String otaStr   = rxPacket.substring(c4 + 1);

          int newSleep = auxStr.toInt();
          bool newOled  = (oledStr == "1" || oledStr == "On" || oledStr == "on");
          bool newDebug = (debugStr == "1" || debugStr == "On" || debugStr == "on");
          int newOTA = otaStr.toInt();
          if ((newSleep == aux_sleep_minutes) &&
              (newOled == OLED_flag_from_receiver) &&
              (newDebug == debug_flag_from_receiver) &&
              (newOTA == OTA_flag_from_receiver)
             ) {
            Serial.println("Received variables are the same as current settings. No changes made.");
            return; // No changes needed
          }
          if (newSleep >= 0 && newSleep <= 30) {
            aux_sleep_minutes = newSleep;
            Serial.printf("Updated aux_sleep_minutes from receiver: %d\n", aux_sleep_minutes);
          }
          OLED_flag_from_receiver = newOled;
          Serial.printf("Updated OLED_flag_from_receiver: %d (%s)\n", 
                        OLED_flag_from_receiver, OLED_flag_from_receiver ? "On" : "Off");
          debug_flag_from_receiver = newDebug;
          Serial.printf("Updated debug_flag_from_receiver: %d (%s)\n", 
                        debug_flag_from_receiver, debug_flag_from_receiver ? "On" : "Off");
          OTA_flag_from_receiver = newOTA;
          Serial.printf("Updated OTA_flag_from_receiver: %d\n", OTA_flag_from_receiver);
          saveOperatorVars();
          return;  // Success - stop waiting
        }
      } 
    }

    delay(10);  // small yield
  }

  Serial.println("No valid V,aux,oled,debug,OTA packet received within 2000 ms");
}

// Enter sleep mode for a specified number of minutes, or 1 minute if debug mode is active
void enterSleep() {
  int sleepTime;
  int sleepValue;
  if (inSleepMode) return;
  inSleepMode = true;

  // Checking priority of sleep times, normal (30 min.), aux sleep time (>0 min.),
  // debug flag from Receiver setpoint (1 min.), and Debug pin on Sender (no sleep)
  if (debug_flag_from_receiver == true) {
      sleepTime = 1;
      Serial.printf(">>> ENTERING %d MIN SLEEP  <<<\n", sleepTime);
      sleepValue = sleepTime * 60ULL * 1000000;
  } else if (aux_sleep_minutes > 0) {
      sleepTime = aux_sleep_minutes; 
      Serial.printf(">>> ENTERING %d MIN SLEEP  <<<\n", sleepTime);
      sleepValue = sleepTime * 60ULL * 1000000;
  } else {
      sleepTime = SLEEP_MINUTES ;
      Serial.printf(">>> ENTERING %d MIN SLEEP  <<<\n", sleepTime);
      sleepValue = sleepTime * 60ULL * 1000000;
  }
  
  u8g2.setPowerSave(1);
  oledCurrentlyActive = false;

  ds2484_power_off();
  delay(10);

  justWokeUp = true;
  allReadingsSent = false;

  esp_sleep_enable_ext0_wakeup(GPIO_NUM_2, 1);  // Configure GPIO 2 for EXT0 wake-up on RISING edge
  esp_sleep_enable_timer_wakeup(sleepValue);
  esp_deep_sleep_start();
}

// Wake up from sleep mode, power up 1-wire board, and print the wake-up reason
void exitSleep() {
  inSleepMode = false;
  Serial.println(">>> WAKING UP <<<");

  /*
    ESP_SLEEP_WAKEUP_UNDEFINED (0): Reset was not caused by exit from deep sleep (fresh start). 
    ESP_SLEEP_WAKEUP_EXT0 (2): Wake-up caused by external signal using RTC_IO (typically single pin). 
    ESP_SLEEP_WAKEUP_EXT1 (3): Wake-up caused by external signal using RTC_CNTL (supports multiple GPIOs). 
    ESP_SLEEP_WAKEUP_TIMER (4): Wake-up caused by a timer expiration. 
    ESP_SLEEP_WAKEUP_TOUCHPAD (5): Wake-up caused by a touchpad event. 
    ESP_SLEEP_WAKEUP_ULP (6): Wake-up caused by the ULP (Ultra-Low Power) coprocessor program. 
    ESP_SLEEP_WAKEUP_GPIO (7): Wake-up caused by GPIO (light sleep only on ESP32, S2, and S3). 
    ESP_SLEEP_WAKEUP_UART (8): Wake-up caused by UART activity (light sleep only). 
    ESP_SLEEP_WAKEUP_WIFI (9): Wake-up caused by Wi-Fi (light sleep only). 
    ESP_SLEEP_WAKEUP_COCPU (10): Wake-up caused by COCPU interrupt. 
    ESP_SLEEP_WAKEUP_COCPU_TRAP_TRIG (11): Wake-up caused by COCPU crash. 
    ESP_SLEEP_WAKEUP_BT (12): Wake-up caused by Bluetooth (light sleep only). 
  */

  esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
  wakeUpMethod = wakeup_reason; // Store the wake-up reason for later use
  esp_reset_reason_t reason = esp_reset_reason();
  resetMethod = reason; // Store the reset reason for later use

  switch (wakeup_reason) {
    case ESP_SLEEP_WAKEUP_EXT0:
      Serial.println("Woke up from deep sleep due to GPIO 2 RISING EDGE!");
      break;
    case ESP_SLEEP_WAKEUP_TIMER:
      Serial.println("Woke up from timer");
      break;
    default:
      Serial.println("Woke up from other source");
      break;
  }


  cycleStartTime = millis();
  oledCurrentlyActive = true;  // Force check

}

// Debug OTA mode - start WiFi access point for OTA updates
void OTA_debug_mode() { 
  Serial.printf("Current WiFi mode = %d\n", WiFi.getMode());
  Serial.println("Debug mode active - starting WiFi access point for OTA updates");
  WiFi.mode(WIFI_AP);
  delay(1000);

  IPAddress IP = IPAddress(192, 168, 4, 2);
  IPAddress Gateway(192,168,4,2);
  IPAddress NMask = IPAddress(255, 255, 255, 0);

  WiFi.softAPConfig(IP, Gateway, NMask);
if (!WiFi.softAP(ssid, password)) {
    Serial.println("SoftAP failed!");
    return;
}
  IPAddress myIP = WiFi.softAPIP();
  Serial.print("Access Point IP address: ");
  Serial.println(myIP);


  bool cfg = WiFi.softAPConfig(IP, Gateway, NMask);
  Serial.printf("Config = %d\n", cfg);

  bool ap = WiFi.softAP(ssid, password);
  Serial.printf("AP started = %d\n", ap);

  Serial.print("IP = ");
  Serial.println(WiFi.softAPIP());

  Serial.print("SSID = ");
  Serial.println(WiFi.softAPSSID());


  // SETUP YOUR WEB OWN ENTRY POINTS 
  server.on("/myurl", HTTP_GET,[]() {
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", "Hello there!"); 
  });
  // INITIALIZE ESP2SOTA LIBRARY
  ESP2SOTA.begin(&server);  
    server.begin();
}

// Initialize the 1-Wire board and check for connected devices, count and identify them.
void one_wire_setup() {
  one_wire_fail_flag = false; // Reset the fail flag before attempting setup
  ds2484_power_on();

//  Wire.begin(17, 18);
//  Wire.setClock(100000);
  Wire1.begin(41, 42);
  delay(10);

  bool ok = false;
  for (int i = 0; i < 3 && !ok; i++) {
    ok = ds248x.begin(&Wire1, DS248X_ADDRESS);
    if (!ok) delay(100);
  }   
  if (!ok) {
    Serial.println("DS2484 init failed after 3 attempts!");
    one_wire_fail_flag = true; // Set the fail flag to indicate that the 1-wire setup failed
    return;
  }

  Wire1.setClock(400000);
// Count the number of devices on the 1-wire bus and identify them. Store the ROMs of the sensors in the roms array and count them in
  deviceCount = 0;
  hasDS2413 = false;

  for (int attempt = 0; attempt < 3; ++attempt) {
    if (ds248x.OneWireReset()) {
      ds248x.OneWireWriteByte(DS18B20_CMD_SEARCH_ROM);
      while (ds248x.OneWireSearch(roms[deviceCount]) && deviceCount < 15) {

        Serial.print("Found device with ROM: ");
        for (int j = 0; j < 8; j++) {
          Serial.printf("%02X ", roms[deviceCount][j]);
        }
        Serial.println();

        if (roms[deviceCount][0] == DS18B20_FAMILY_CODE) {
          deviceCount++;  // only count temp sensors
        } else if (roms[deviceCount][0] == DS2413_FAMILY_CODE) {
          // Store the DS2413 ROM (only one expected)
          memcpy(ds2413Rom, roms[deviceCount], 8);
          hasDS2413 = true;
          Serial.println("DS2413 water detector found and stored");
          // Do NOT increment deviceCount — we don't count it as a temp sensor
        }
      }
      if (deviceCount > 0 || hasDS2413) break;
    }
    delay(100);
  }

  Serial.printf("Found %d DS18B20 sensors\n", deviceCount);
  if (hasDS2413) {
    Serial.print("DS2413 ROM: ");
    for (int j = 0; j < 8; j++) Serial.printf("%02X ", ds2413Rom[j]);
    Serial.println();
  }
}

// Initialize the LoRa module and check for errors. If initialization fails, set the LORA_fail_flag to true.
void lora_setup() {
  LORA_fail_flag = false;  
  int state = LoRa.begin(LORA_FREQ, 125.0, 7, 5, 0x34);
  if (state != RADIOLIB_ERR_NONE) {
    Serial.printf("LoRa init failed: %d\n", state);
    LORA_fail_flag = true; // Set the fail flag to indicate that the LoRa setup failed  
  }else{
    LoRa.startReceive();
    lastRssiStr = String(LoRa.getRSSI());
  }
}

// ****************************************
// ************ Setup and Loop ************
// ****************************************

// Setup the 1-wire power up in the 1st pass of the loop after "D" command has been sent.
void setup() {
  esp_log_level_set("Preferences", ESP_LOG_NONE); 
  Serial.begin(115200);
  delay(1000);
  Serial.println("=== SENDER " + String(sender_version) + " ===");
  Serial.println("On wake: read + transmit ALL probes ");

  pinMode(BATTERY_PIN, INPUT);
  pinMode(ADC_CTRL_PIN, OUTPUT);
  digitalWrite(ADC_CTRL_PIN, HIGH);

  pinMode(OLED_ACTIVE_PIN, INPUT_PULLDOWN); // Set OLED Active pin as input with pull-down
  pinMode (OTA_State_PIN,INPUT_PULLDOWN); // Set OTA State pin as input with pull-down

  loadOperatorVars(); // Load operator variables from NVS
  u8g2.begin(); // Initialize the OLED display

  // Initialize LoRa module
  lora_setup();

  WiFiReady = false; // default state of not ready
  // Handle the WiFi access point for OTA updates
  if (digitalRead(OTA_State_PIN) == HIGH && OTA_flag_from_receiver == 1) {
    Serial.println("OTA enabled\n");
    OTA_debug_mode();
    WiFiReady = true;
  }

  cycleStartTime = millis();
  
  // Initialize variables in start up
  justWokeUp = true;
  allReadingsSent = false;
  inSleepMode = false;

  // Mark that we've initialized (survives deep sleep)
  vars_initialized = true;
}

// ****************************************
// ********************** LOOP ************
// ****************************************

void loop() {
  if (justWokeUp) {
    exitSleep();
    justWokeUp = false;
    switch (wakeUpMethod) {
      case ESP_SLEEP_WAKEUP_EXT0: //Wake-up caused by external signal using RTC_IO.
        break;
      case ESP_SLEEP_WAKEUP_TIMER: //Wake-up caused by a timer expiration.
        break;
      case ESP_SLEEP_WAKEUP_UNDEFINED : //Reset was not caused by exit from deep sleep (boot). 
        if (resetMethod == ESP_RST_POWERON) {
          break;
        }
        enterSleep(); // If reset was not caused by power-on, enter sleep mode
      default:
        // enterSleep;       // Commented out for debug of problem of Gilboa sending D commands 4 seconds after last D command
        break;
    }

  }
  

  unsigned long now = millis();

  // Handle the WiFi access point for OTA updates
  if (digitalRead(OTA_State_PIN) == HIGH && OTA_flag_from_receiver == 1 && WiFiReady == true) {
  /* HANDLE UPDATE REQUESTS */
    server.handleClient();  
    //Serial.println("Debug mode active - WiFi access point for OTA updates running");
    delay (1000);  // Stay awake for OTA updates  
    variable_update_counter -= 1; // Decrement the counter for OTA variable update timeout
    if (variable_update_counter <= 0) {
      variable_update_counter = variable_update_time_in_OTA; // Reset the counter if not in OTA mode
      Serial.println("OTA variable update timeout reached. Exiting OTA mode.");
      sendCpacket(); // Send "C" packet to indicate all readings sent
      receiveVariablesFromReceiver(); // Receive variables from receiver
    }
  }else {
    variable_update_counter = variable_update_time_in_OTA; // Reset the counter if not in OTA mode
    updateOledActiveState(); // Handle the OLDE Active Switch

    if (inSleepMode) { delay(100); return; }


    if (LORA_fail_flag == false){
      Serial.print ("Sending Data Packet to Receiver... \n");
      sendDataPacket(); // Send Data Packet to Receiver
    }
    delay (2000);  // Wait 2 seconds before turning on power to the 1-wire board
    Serial.println ("Turning on power to 1-wire board...\n");
    sendPpacket(); // Send "P" packet to indicate start of 1-wire setup

    if (one_wire_setup_complete == false) { 
      one_wire_setup(); // Initialize the 1-wire board and check for connected devices
      if (one_wire_fail_flag == true) {
        sendOWFPacket();
      }
      one_wire_setup_complete = true;
    }
    delay(10);

    Serial.printf("LORA_fail_flag: %d, one_wire_fail_flag: %d\n", LORA_fail_flag,one_wire_fail_flag);
    // Read and transmit all probes
    if (LORA_fail_flag == false  && one_wire_fail_flag == false){
      readAndTransmitAllProbes();
      receiveVariablesFromReceiver();
    }else{
      allReadingsSent= true; // Fake out the allReadingSent to start the sleep cycle
    }

    if (allReadingsSent) {
      if(oledCurrentlyActive == true) {
        delay(5000);  // Wait 5 seconds before sleeping if OLED is ON
      }
      enterSleep();
      return;
    }
    delay(500);
  }
}
