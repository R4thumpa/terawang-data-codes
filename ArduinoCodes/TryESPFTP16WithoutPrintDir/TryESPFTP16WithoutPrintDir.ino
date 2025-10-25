#include <WiFi.h>
#include <ArduinoJson.h>
#include <Arduino.h>
#include <HardwareSerial.h>
#include <FTPClient_Generic.h>
#include <PubSubClient.h>
#include <StreamUtils.h>
#include <string_view>
#include "time.h"
#include "pins.h"
#include "credentials.h"
#include "pitches.h"

#define ALLISWELL "ALLISWELL"         // All is well, buzzer one beep
#define EXCITEONE "EXCITE_BUZZER_1"   // Exception one. Do it again, retard, buzzer two beeps
#define EXCITETWO "EXCITE_BUZZER_2"   // Exception two. FTP failure, buzzer three beeps
#define EXCITETHREE "EXCITE_BUZZER_3" // Exception three. MQTT failure, buzzer four beeps
#define EXCITEFOUR "EXCITE_BUZZER_4"  // Exception four. WiFi failure, buzzer five beeps

#define DEBUG_ETHERNET_WEBSERVER_PORT Serial
#define _FTP_LOGLEVEL_ 4

const int howmanysensors = 8;

int allMelody[] = {
    NOTE_G4, NOTE_A4, NOTE_B4, NOTE_C5};

int allDurations[] = {
    8, 2, 2, 2};

int ex1Melody[] = {NOTE_DS3, NOTE_C3};

int ex1Durations[] = {4, 4};

int ex2Melody[] = {NOTE_DS3, NOTE_C3, NOTE_D3};

int ex2Durations[] = {4, 4, 4};

int ex3Melody[] = {NOTE_DS3, NOTE_C3, NOTE_D3, NOTE_G3};

int ex3Durations[] = {4, 4, 4, 4};

int ex4Melody[] = {NOTE_DS3, NOTE_C3, NOTE_D3, NOTE_G3, NOTE_C3};

int ex4Durations[] = {4, 4, 4, 4, 8};

const char *ntpServer = "pool.ntp.org"; // NTP Server to request Epoch time
unsigned long epochTime;

static WiFiClient espwifi;

void callback(char *topic, byte *payload, unsigned int length)
{
  // handle message arrived
}

static PubSubClient mqtt(MQTT_BROKER_ADDRESS, MQTT_PORT, callback, espwifi);

static FTPClient_Generic ftp(ftp_server, ftp_port, ftp_user, ftp_pass, 60000); // Timeout 1 minute

static ReadLoggingStream loggingSerial2(Serial2, Serial); // Logging stream for data from Serial2, logged in Serial Monitor

int count = 1;

long lastReconnectAttempt = 0;

const uint32_t connectTimeoutMs = 10000;

String filename;

String MacAddress;

void alliswell()
{
  for (int thisNote = 0; thisNote < 8; thisNote++)
  {
    int noteDuration = 500 / allDurations[thisNote];
    tone(BUZZER, allMelody[thisNote], noteDuration);

    int pauseBetweenNotes = noteDuration * 1.5;
    delay(pauseBetweenNotes);
    noTone(BUZZER);
  }
}

void exciteone() // means try again, retard
{
  for (int thisNote = 0; thisNote < 8; thisNote++)
  {
    int noteDuration = 500 / ex1Durations[thisNote];
    tone(BUZZER, ex1Melody[thisNote], noteDuration);

    int pauseBetweenNotes = noteDuration * 1.5;
    delay(pauseBetweenNotes);
    noTone(BUZZER);
  }
}

void excitetwo() // means FTP failure, for whatever reason
{
  for (int thisNote = 0; thisNote < 8; thisNote++)
  {
    int noteDuration = 500 / ex2Durations[thisNote];
    tone(BUZZER, ex2Melody[thisNote], noteDuration);

    int pauseBetweenNotes = noteDuration * 1.5;
    delay(pauseBetweenNotes);
    noTone(BUZZER);
  }
}

void excitethree() // means MQTT failure, for whatever reason
{
  for (int thisNote = 0; thisNote < 8; thisNote++)
  {
    int noteDuration = 500 / ex3Durations[thisNote];
    tone(BUZZER, ex3Melody[thisNote], noteDuration);

    int pauseBetweenNotes = noteDuration * 1.5;
    delay(pauseBetweenNotes);
    noTone(BUZZER);
  }
}

void excitefour() // means WiFi failure, for whatever reason
{
  for (int thisNote = 0; thisNote < 8; thisNote++)
  {
    int noteDuration = 1000 / ex4Durations[thisNote];
    tone(BUZZER, ex4Melody[thisNote], noteDuration);

    int pauseBetweenNotes = noteDuration * 1.5;
    delay(pauseBetweenNotes);
    noTone(BUZZER);
  }
}

void reboot()
{
  ESP.restart();
}

unsigned long getTime()
{
  time_t now;
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    Serial.println(F("Failed to obtain time"));
    return (0);
  }
  time(&now);
  return now;
}

bool reconnectMQTT()
{
  if (mqtt.connect(MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD))
  {
    // Once connected, publish an announcement...
    mqtt.publish(PUBLISH_TOPIC, "ESP32 - Reconnected with RMQ", true);
    // ... and resubscribe
    mqtt.subscribe(SUBSCRIBE_TOPIC, 1); // QoS = 1
  }
  return mqtt.connected();
}

void reconnectToMQTT()
{

  if (!mqtt.connected())
  {
    long ritenow = millis();
    if (ritenow - lastReconnectAttempt > 5000)
    {
      lastReconnectAttempt = ritenow;
      // Attempt to reconnect
      Serial.println(F("ESP32 - attempting to recconect with RMQ"));
      if (reconnectMQTT())
      {
        lastReconnectAttempt = 0;
      }
    }
  }
  else
  {
    // Client connected

    mqtt.loop();
  }
}

void TeensyTalk()
{
  if (Serial2.available() > 0)
  {
    JsonDocument doc;

    Serial.println(F("Deserializing: "));

    DeserializationError error = deserializeJson(doc, loggingSerial2);

    Serial.println();

    Serial.print("Available bytes: ");
    Serial.println(Serial2.available());

    if (error == DeserializationError::Ok)
    {
      Serial.println(F("deserializeJson() okay"));
    }
    else
    {
      Serial.print(F("deserializeJson() failed: "));
      Serial.println(error.c_str());
      Serial.println(F("Exception one detected."));

      delay(10);

      while (loggingSerial2.available() != 0)
      {
        loggingSerial2.read();
      }
      while (Serial2.available() != 0)
      {
        Serial2.read();
      }

      Serial2.flush();

      mqtt.publish(PUBLISH_TOPIC, "ESP32 - Deserialization failure", true); // retained
      exciteone();
      return;
    }

    if (doc[0]["value1"])
      Serial.println(F("value1 found"));
    if (doc[1]["value2"])
      Serial.println(F("value2 found"));
    if (doc[2]["value3"])
      Serial.println(F("value3 found"));
    if (doc[3]["value4"])
      Serial.println(F("value4 found"));
    if (doc[4]["value5"])
      Serial.println(F("value5 found"));
    if (doc[5]["value6"])
      Serial.println(F("value6 found"));
    if (doc[6]["value7"])
      Serial.println(F("value7 found"));
    if (doc[7]["value8"])
      Serial.println(F("value8 found"));
    if (doc[8]["timestamp"])
      Serial.println(F("timestamp found"));

    if ((doc[0]["value1"] && doc[1]["value2"] && doc[2]["value3"] && doc[3]["value4"] && doc[4]["value5"] && doc[5]["value6"] && doc[6]["value7"] && doc[7]["value8"] && doc[8]["timestamp"]) && checkFTP())
    { // proceed
      delay(100);
      ftp.ChangeWorkDir(dirName);
      ftp.ChangeWorkDir(nxtdirName);

      Serial.println(F("Uploading JSON to cloud..."));

      epochTime = getTime();
      String filename = MacAddress + "_" + GUID + "_" + String(epochTime) + "_" + String(count) + ".json";
      const char *uploadname = filename.c_str();

      size_t bufSize = measureJson(doc);
      unsigned char *buf = (unsigned char *)malloc(bufSize);

      if (!buf)
      {
        Serial.println(F("Memory allocation failed!"));
        return;
      }

      serializeJson(doc, buf, bufSize);
      ftp.InitFile(COMMAND_XFER_TYPE_BINARY);
      ftp.NewFile(uploadname);

      Serial.println(F("Writing data..."));

      ftp.WriteData(buf, bufSize);
      ftp.CloseFile();
      ftp.GetFTPAnswer();
      ftp.CloseConnection();

      free(buf);

      doc.clear();

      Serial.println(F("JSON uploaded!"));

      publishMetadata();

      count++;

      delay(10);

      while (loggingSerial2.available() != 0)
      {
        loggingSerial2.read();
      }
      while (Serial2.available() != 0)
      {
        Serial2.read();
      }
    }
    else
    {
      Serial.println(F("Exception one detected. Smack it again"));
      exciteone();
      doc.clear();
      delay(10);
      while (loggingSerial2.available() != 0)
      {
        loggingSerial2.read();
      }
      while (Serial2.available() != 0)
      {
        Serial2.read();
      }
    }
  }
}

/* void printDirFiles()
{
  if (checkFTP())
  {

    Serial.println(F("ESP32 - Printing contents of directory: "));
    ftp.OpenConnection();
    delay(10);
    ftp.GetFTPAnswer();
    ftp.ChangeWorkDir(dirName);
    ftp.ChangeWorkDir(nxtdirName);
    String list[128];
    ftp.InitFile(COMMAND_XFER_TYPE_ASCII);

    ftp.ContentListWithListCommand("", list);

    if (list[0] == "")
    { // Checks if the filename is empty
      Serial.println(F("Directory is empty."));
    }
    else
    {

      for (uint16_t i = 0; i < sizeof(list); i++)
      {
        ftp.GetFTPAnswer();
        if (list[i].length() > 0)
          Serial.println(list[i]);
        else
          break;
      }
    }
    ftp.CloseConnection();
    Serial.println(F("Directory listing complete."));
  }
  else
  {
    Serial.println(F("FTP connection failed, cannot print directory files."));
    mqtt.publish(PUBLISH_TOPIC, "ESP32 - FTP connection failed", true); // retained
    excitetwo();
  }
} */

void publishMetadata()
{

  if (!mqtt.connected())
  {
    reconnectToMQTT();
  }

  Serial.println(F("Publishing metadata to RMQ via MQTT."));

  JsonDocument doc;

  doc["filename"] = filename;
  doc["MAC"] = MacAddress;
  doc["GUID"] = GUID;
  doc["epoch"] = epochTime;
  doc["ketuk"] = count;

  doc.shrinkToFit(); // optional

  char buffer[256];
  size_t n = serializeJson(doc, buffer);
  mqtt.publish(PUBLISH_TOPIC, buffer, n);

  doc.clear();

  Serial.println(F("Metadata published!. Exciting buzzer... "));
  alliswell();
}

bool checkFTP()
{
  if (!ftp.isConnected())
  {
    ftp.OpenConnection();
    delay(100);
    if (!ftp.isConnected())
    {
      Serial.println(F("FTP reconnection failed."));
      excitethree();
      return false;
    }
    else
    {
      Serial.println(F("FTP reconnected."));
      return true;
    }
  }
}

void initWiFi(char *ssid, char *password)
{
  WiFi.disconnect();
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print(F("ESP32 - Connecting to WiFi "));
  while (WiFi.status() != WL_CONNECTED)
  {
    simulateload();
  }
}

void simulateload()
{
  delay(500); /// simulate loading for wifi
  digitalWrite(WIFILED, HIGH);
  Serial.print(F(". "));
  delay(500);
  digitalWrite(WIFILED, LOW);
}

void scanWiFi()
{
  Serial.println(F("ESP32 - Scan start"));

  // WiFi.scanNetworks will return the number of networks found
  int n = WiFi.scanNetworks();
  Serial.println(F("ESP32 - Scan done"));
  if (n == 0)
  {
    Serial.println(F("ESP32 - No networks found"));
  }
  else
  {
    Serial.print(F("ESP32 - "));
    Serial.print(n);
    Serial.println(F(" networks found"));
    for (int i = 0; i < n; ++i)
    {
      // Print SSID and RSSI for each network found
      Serial.print(i + 1);
      Serial.print(F(": "));
      Serial.print(WiFi.SSID(i));
      Serial.print(F(" ("));
      Serial.print(WiFi.RSSI(i));
      Serial.print(F(")"));
      Serial.println((WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? " " : "*");
      if (WiFi.SSID(i) == WIFI_SSID1)
      {
        Serial.print(F("ESP32 - Found WiFi: "));
        Serial.println(WIFI_SSID1);
        initWiFi(WIFI_SSID1, WIFI_PASSWORD1);
        delay(10);
        return; // Exit the loop if the desired WiFi is found
      }
      else if (WiFi.SSID(i) == WIFI_SSID2)
      {
        Serial.print(F("ESP32 - Found WiFi: "));
        Serial.println(WIFI_SSID2);
        initWiFi(WIFI_SSID2, WIFI_PASSWORD2);
        delay(10);
        return; // Exit the loop if the desired WiFi is found
      }
      else if (WiFi.SSID(i) == WIFI_SSID3)
      {
        Serial.print(F("ESP32 - Found WiFi: "));
        Serial.println(WIFI_SSID3);
        initWiFi(WIFI_SSID3, WIFI_PASSWORD3);
        delay(10);
        return; // Exit the loop if the desired WiFi is found
      }
      // else if (WiFi.SSID(i) == WIFI_SSID4)
      // {
      //   Serial.print(F("ESP32 - Found WiFi: "));
      //   Serial.println(WIFI_SSID4);
      //   initWiFi(WIFI_SSID4, WIFI_PASSWORD4);
      //   delay(10);
      //   return; // Exit the loop if the desired WiFi is found
      // }
      // else if (WiFi.SSID(i) == WIFI_SSID5)
      // {
      //   Serial.print(F("ESP32 - Found WiFi: "));
      //   Serial.println(WIFI_SSID5);
      //   // initWiFi(WIFI_SSID5, WIFI_PASSWORD5);
      //   delay(10);
      //   return; // Exit the loop if the desired WiFi is found
      // }
      else
      {
        Serial.print(F("ESP32 - No WiFi with saved password was found . . . "));
      }
      delay(10);
    }
    Serial.println("");
  }
}

void setup()
{
  Serial.begin(115200);                         // Serialmonitor only goes up to 115200, so we'll use that
  Serial2.begin(19200, SERIAL_8N1, RXD2, TXD2); // Try to be as fast as possible
  Serial2.setRxBufferSize(1024);
  Serial2.setTimeout(60000); // Timeout for 1 min

  while (!Serial)
  {
  }
  while (!Serial2)
  {
  }
  pinMode(WIFILED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  // set the ADC attenuation to 11 dB (up to ~3.3V input)
  analogSetAttenuation(ADC_11db);

  scanWiFi();

  Serial.println(F(" "));
  Serial.println(F("WiFi connected: "));
  Serial.println(WiFi.SSID());
  Serial.println(F("IP address: "));
  Serial.println(WiFi.localIP());

  MacAddress = WiFi.macAddress();
  MacAddress.replace(":", "-");

  Serial.print(F("[DEFAULT] ESP32 Board MAC Address: "));
  Serial.println(MacAddress);

  if (WiFi.status() == WL_CONNECTED)
  {
    digitalWrite(WIFILED, HIGH);
  }

  configTime(0, 0, ntpServer); // Get time from the NTP server

  Serial.println(F("ESP32 - Connecting to RMQ..."));

  mqtt.setBufferSize(256); // Set packet size to 1024 bytes
  mqtt.setKeepAlive(60);
  mqtt.setSocketTimeout(60);

  mqtt.connect(MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD);
  mqtt.publish(PUBLISH_TOPIC, "ESP32 - Connected to RMQ", true); // retained = true
  mqtt.loop();

  Serial.println(F("ESP32 - Connected to RMQ"));

  Serial.println(F("ESP32 - Probing FTP..."));
  ftp.OpenConnection();
  delay(100);
  ftp.CloseConnection(); // Probe FTP
  Serial.println(F("ESP32 - FTP probed"));

  if (ftp.isConnected())
  {
    mqtt.publish(PUBLISH_TOPIC, "ESP32 - Connected to FTP", true); // retained = true
    Serial.println(F("ESP32 - Connected to FTP"));
  }
  else
  {
    checkFTP();
  }

  Serial.println(F("Setup Done! Buzzer on"));
  alliswell();
  lastReconnectAttempt = 0;
}

void loop()
{
  delay(10);

  mqtt.loop();

  ftp.OpenConnection();
  ftp.CloseConnection();

  if (!ftp.isConnected())
  {
    mqtt.publish(PUBLISH_TOPIC, "ESP32 - Not connected to FTP", true); // retained = true
    Serial.println(F("ESP32 - Disconnected from FTP, reconnecting..."));
    excitetwo();
    if (checkFTP())
    {
      Serial.println(F("FTP reconnected successfully."));
      mqtt.publish(PUBLISH_TOPIC, "ESP32 - Reconnected to FTP", true); // retained = true
    }
    else
    {
      Serial.println(F("FTP reconnection failed. Please check your credentials and server status."));
      mqtt.publish(PUBLISH_TOPIC, "ESP32 - Not connected to FTP, rebooting", true); // retained = true
      excitetwo();
      delay(10);
      reboot();
    }
  }

  if (!mqtt.connected())
  {
    excitethree();
    reconnectToMQTT();
  }

  TeensyTalk();

  while (WiFi.status() != WL_CONNECTED)
  {
    WiFi.reconnect();
    simulateload;
    if (WiFi.status() != WL_CONNECTED) // Still not connected
    {
      scanWiFi();
    }
  }

  if (count >= howmanysensors + 1)
  {
    count = 1;
    // Resets count every 8 bonks
  }

  delay(10);
}