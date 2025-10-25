#include <SPI.h>

#include <SD.h>

#include <Arduino.h>

#include <ArduinoJson.h>

#define GUID "d4714642-7146-4b2c-bf19-853d412d448c" // Permanent GUID

namespace ArduinoJson
{
  template <typename T>
  struct Converter<std::vector<T>>
  {
    static void toJson(const std::vector<T> &src, JsonVariant dst)
    {
      JsonArray array = dst.to<JsonArray>();
      for (T item : src)
        array.add(item);
    }

    static std::vector<T> fromJson(JsonVariantConst src)
    {
      std::vector<T> dst;
      for (T item : src.as<JsonArrayConst>())
        dst.push_back(item);
      return dst;
    }

    static bool checkJson(JsonVariantConst src)
    {
      JsonArrayConst array = src;
      bool result = array;
      for (JsonVariantConst item : array)
        result &= item.is<T>();
      return result;
    }
  };
} // namespace ArduinoJson

#include <vector>

const int sens0Pin = A7;               // Pin for sensor sensor0
const int sens1Pin = A6;               // Pin for sensor sensor1
const int sens2Pin = A5;               // Pin for sensor sensor2
const int sens3Pin = A4;               // Pin for sensor sensor3
const int sens4Pin = A3;               // Pin for sensor sensor4
const int sens5Pin = A2;               // Pin for sensor sensor5
const int sens6Pin = A1;               // Pin for sensor sensor6
const int sens7Pin = A0;               // Pin for sensor sensor7
const int chipSelect = BUILTIN_SDCARD; // Pin for built-in SD-card in Teensy 4.1
const int totSamp = 500;

bool ketuk = false;
bool makejson = false;

String filename;

// const byte numChars = 32;
// char receivedChars[numChars];

boolean newData = false;

/* void recvWithStartEndMarkers() {
  static boolean recvInProgress = false;
  static byte ndx = 0;
  char startMarker = '<';
  char endMarker = '>';
  char rc;

  while (Serial.available() > 0 && newData == false) {
    rc = Serial.read();

    if (recvInProgress == true) {
      if (rc != endMarker) {
        receivedChars[ndx] = rc;
        ndx++;
        if (ndx >= numChars) {
          ndx = numChars - 1;
        }
      } else {
        receivedChars[ndx] = '\0'; // terminate the string
        recvInProgress = false;
        ndx = 0;
        newData = true;
      }
    } else if (rc == startMarker) {
      recvInProgress = true;
    }
  }
} */

const uint16_t threshold = 2500; // threshold value to see if bonked
std::vector<uint16_t> sens0arr;
std::vector<uint16_t> sens1arr;
std::vector<uint16_t> sens2arr;
std::vector<uint16_t> sens3arr;
std::vector<uint16_t> sens4arr;
std::vector<uint16_t> sens5arr;
std::vector<uint16_t> sens6arr;
std::vector<uint16_t> sens7arr;
std::vector<uint32_t> timestampCPU;

uint16_t sens0;
uint16_t sens1;
uint16_t sens2;
uint16_t sens3;
uint16_t sens4;
uint16_t sens5;
uint16_t sens6;
uint16_t sens7;

uint32_t sampCount = 0; // Counting samples

void setup()
{
  Serial.begin(115200);     // Serialmonitor only goes up to 115200, so we'll use that
  analogReadResolution(12); // Set resolution to 12 bits, capture max 4095
  analogReadAveraging(1);   // Without averaging to speed things up
  while (!Serial)
    ;

  Serial.print("Initializing SD card...");

  if (!SD.begin(chipSelect))
  {
    Serial.println("initialization failed. Things to check:");
    Serial.println("1. is a card inserted?");
    Serial.println("2. is your wiring correct?");
    Serial.println("3. did you change the chipSelect pin to match your shield or module?");
    Serial.println("Note: press reset button on the board and reopen this Serial Monitor after fixing your issue!");
    while (true)
      ;
  }

  Serial.println("initialization done.");

  ARM_DEMCR |= ARM_DEMCR_TRCENA;
  ARM_DWT_CTRL |= ARM_DWT_CTRL_CYCCNTENA;

  ketuk = false;
  makejson = false;
}

void loop()
{

  uint64_t clockcount = ARM_DWT_CYCCNT;
  // cannot use clockcount as sampleIndex, because clockcount measures from clockspeed, not what number of samples we are right now
  sens0 = analogRead(sens0Pin);
  sens1 = analogRead(sens1Pin);
  sens2 = analogRead(sens2Pin);
  sens3 = analogRead(sens3Pin);
  sens4 = analogRead(sens4Pin);
  sens5 = analogRead(sens5Pin);
  sens6 = analogRead(sens6Pin);
  sens7 = analogRead(sens7Pin);
  if (!ketuk)
  {
    if ((sens0 >= threshold) || (sens1 >= threshold) || (sens2 >= threshold) || (sens3 >= threshold) || (sens4 >= threshold) || (sens5 >= threshold) || (sens6 >= threshold) || (sens7 >= threshold))
    {

      Serial.println("Terketuk!");

      ketuk = true;
    }
  }

  if (ketuk && (sampCount < totSamp))
  {

    sens0arr.push_back(sens0);
    sens1arr.push_back(sens1);
    sens2arr.push_back(sens2);
    sens3arr.push_back(sens3);
    sens4arr.push_back(sens4);
    sens5arr.push_back(sens5);
    sens6arr.push_back(sens6);
    sens7arr.push_back(sens7);
    timestampCPU.push_back(clockcount); // Time counted in nanoseconds

    sampCount++;

    makejson = false;

    ketuk = true;
  }

  if (sampCount >= totSamp)
  {

    sampCount = 0;

    ketuk = false;

    makejson = true;
  }

  if (makejson)
  { // Checks if makejson true

    Serial.println("\nType in the filename you want for this: ");

    // recvWithStartEndMarkers();

    filename = Serial.readStringUntil('#');

    File dataFile = SD.open(filename.c_str(), FILE_WRITE);

    if (dataFile)
    {
      // make a for i in whatever to iterate each row and add delim
      // comma every value, then print it to datafile and fucking put it in the SD card

      JsonDocument doc;

      JsonObject doc_0 = doc.add<JsonObject>();

      doc_0["value1"] = sens0arr;
      doc_0["guid"] = "550e8400-e29b-41d4-a716-446655440001";

      JsonObject doc_1 = doc.add<JsonObject>();

      doc_1["value2"] = sens1arr;
      doc_1["guid"] = "550e8400-e29b-41d4-a716-446655440002";

      JsonObject doc_2 = doc.add<JsonObject>();

      doc_2["value3"] = sens2arr;
      doc_2["guid"] = "550e8400-e29b-41d4-a716-446655440003";

      JsonObject doc_3 = doc.add<JsonObject>();

      doc_3["value4"] = sens3arr;
      doc_3["guid"] = "550e8400-e29b-41d4-a716-446655440004";

      JsonObject doc_4 = doc.add<JsonObject>();

      doc_4["value5"] = sens4arr;
      doc_4["guid"] = "550e8400-e29b-41d4-a716-446655440005";

      JsonObject doc_5 = doc.add<JsonObject>();

      doc_5["value6"] = sens5arr;
      doc_5["guid"] = "550e8400-e29b-41d4-a716-446655440006";

      JsonObject doc_6 = doc.add<JsonObject>();

      doc_6["value7"] = sens6arr;
      doc_6["guid"] = "550e8400-e29b-41d4-a716-446655440007";

      JsonObject doc_7 = doc.add<JsonObject>();

      doc_7["value8"] = sens7arr;
      doc_7["guid"] = "550e8400-e29b-41d4-a716-446655440008";

      JsonObject doc_8 = doc.add<JsonObject>();

      doc_8["timestamp"] = timestampCPU;

      // doc.shrinkToFit(); // optional

      serializeJson(doc, dataFile); // Send over Json

      dataFile.close();
    }
    else
    {
      Serial.println("Error opening file!");
    }

    sens0arr.clear();
    sens1arr.clear();
    sens2arr.clear();
    sens3arr.clear();
    sens4arr.clear();
    sens5arr.clear();
    sens6arr.clear();
    sens7arr.clear();
    timestampCPU.clear();

    // Clears every array to be filled again later.

    makejson = false;
  }
}