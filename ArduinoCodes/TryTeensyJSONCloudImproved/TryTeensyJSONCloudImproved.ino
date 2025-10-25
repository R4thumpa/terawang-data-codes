#include <SPI.h>

#include <Arduino.h>

#include <ArduinoJson.h>

#include <StreamUtils.h>

#define ALLISWELL "ALLISWELL"         // All is well, buzzer one beep
#define EXCITEONE "EXCITE_BUZZER_1"   // Exception one. Do it again, retard, buzzer two beeps
#define EXCITETWO "EXCITE_BUZZER_2"   // Exception two. TBD
#define EXCITETHREE "EXCITE_BUZZER_3" // Exception three. TBD
#define EXCITEFOUR "EXCITE_BUZZER_4"  // Exception four. TBD

#define GUID "d4714642-7146-4b2c-bf19-853d412d448c" // Permanent GUID

#define SERIAL8_TX_BUFFER_SIZE 32768
DMAMEM byte serial8TXbuffer[SERIAL8_TX_BUFFER_SIZE];

const int sens0Pin = A7; // Pin for sensor sensor0
const int sens1Pin = A6; // Pin for sensor sensor1
const int sens2Pin = A5; // Pin for sensor sensor2
const int sens3Pin = A4; // Pin for sensor sensor3
const int sens4Pin = A3; // Pin for sensor sensor4
const int sens5Pin = A2; // Pin for sensor sensor5
const int sens6Pin = A1; // Pin for sensor sensor6
const int sens7Pin = A0; // Pin for sensor sensor7
const int totSamp = 500;
bool ketuk = false;
bool makejson = false;

const uint16_t threshold = 2500; // threshold value to see if bonked
uint32_t sens0arr[totSamp];
uint32_t sens1arr[totSamp];
uint32_t sens2arr[totSamp];
uint32_t sens3arr[totSamp];
uint32_t sens4arr[totSamp];
uint32_t sens5arr[totSamp];
uint32_t sens6arr[totSamp];
uint32_t sens7arr[totSamp];
uint32_t timestampCPU[totSamp];

uint16_t sens0;
uint16_t sens1;
uint16_t sens2;
uint16_t sens3;
uint16_t sens4;
uint16_t sens5;
uint16_t sens6;
uint16_t sens7;

uint32_t sampCount = 0; // Counting samples

WriteBufferingStream bufferedSerial8{Serial8, 32768}; // Buffered stream for sending JSON over Serial8

WriteLoggingStream loggingSerial8(bufferedSerial8, Serial); // Logging stream for data going to Serial8, logged in Serial Monitor

bool containsZero(uint32_t arr[], int len)
{
  for (int i = 0; i < len; i++)
  {
    if (arr[i] == 0)
    {
      return true; // Found a zero
    }
  }
  return false; // No zero found
}

void cleararr(uint32_t arr[], int len)
{
  for (int i = 0; i < len; i++)
    arr[i] = 0;
}

void setup()
{
  Serial.begin(115200);     // Serialmonitor only goes up to 115200, so we'll use that
  Serial8.begin(1000000);   // Start communication with ESP32
  Serial8.setTimeout(5000); // Timeout for 5 seconds
  Serial8.addMemoryForWrite(serial8TXbuffer, SERIAL8_TX_BUFFER_SIZE);
  analogReadResolution(12); // Set resolution to 12 bits, capture max 4095
  analogReadAveraging(1);   // Without averaging to speed things up

  ARM_DEMCR |= ARM_DEMCR_TRCENA;
  ARM_DWT_CTRL |= ARM_DWT_CTRL_CYCCNTENA;

  ketuk = false;
  makejson = false;
  sampCount = 0;
  cleararr(sens0arr, totSamp);
  cleararr(sens1arr, totSamp);
  cleararr(sens2arr, totSamp);
  cleararr(sens3arr, totSamp);
  cleararr(sens4arr, totSamp);
  cleararr(sens5arr, totSamp);
  cleararr(sens6arr, totSamp);
  cleararr(sens7arr, totSamp);
  cleararr(timestampCPU, totSamp);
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

    sens0arr[sampCount] = sens0;
    sens1arr[sampCount] = sens1;
    sens2arr[sampCount] = sens2;
    sens3arr[sampCount] = sens3;
    sens4arr[sampCount] = sens4;
    sens5arr[sampCount] = sens5;
    sens6arr[sampCount] = sens6;
    sens7arr[sampCount] = sens7;
    timestampCPU[sampCount] = clockcount; // Time counted in nanoseconds

    sampCount++;

    makejson = false;

    ketuk = true;
    Serial.print(sampCount);
    Serial.print(" ");
  }

  if (sampCount >= totSamp)
  {

    sampCount = 0;

    ketuk = false;

    makejson = true;
    Serial.println("Building JSON.");
  }

  if ((containsZero(sens0arr, totSamp) || containsZero(sens1arr, totSamp) || containsZero(sens2arr, totSamp) || containsZero(sens3arr, totSamp) || containsZero(sens4arr, totSamp) || containsZero(sens5arr, totSamp) || containsZero(sens6arr, totSamp) || containsZero(sens7arr, totSamp)) && makejson)
  {
    Serial.println("Array contains zero but makejson is true, resetting sampCount and makejson");
    Serial.print("Log:");
    loggingSerial8.println(EXCITEONE); // Do it again retard
    sampCount = 0;
    makejson = false;
  }

  if (makejson)
  { // Checks if makejson true

    JsonDocument doc;

    JsonObject doc_0 = doc.add<JsonObject>();

    JsonArray root_0_value1 = doc_0["value1"].to<JsonArray>();
    copyArray(sens0arr, totSamp, root_0_value1);

    doc_0["guid"] = "550e8400-e29b-41d4-a716-446655440001";

    JsonObject doc_1 = doc.add<JsonObject>();

    JsonArray root_1_value2 = doc_1["value2"].to<JsonArray>();
    copyArray(sens1arr, totSamp, root_1_value2);

    doc_1["guid"] = "550e8400-e29b-41d4-a716-446655440002";

    JsonObject doc_2 = doc.add<JsonObject>();

    JsonArray root_2_value3 = doc_2["value3"].to<JsonArray>();
    copyArray(sens2arr, totSamp, root_2_value3);
    doc_2["guid"] = "550e8400-e29b-41d4-a716-446655440003";

    JsonObject doc_3 = doc.add<JsonObject>();

    JsonArray root_3_value4 = doc_3["value4"].to<JsonArray>();
    copyArray(sens3arr, totSamp, root_3_value4);
    doc_3["guid"] = "550e8400-e29b-41d4-a716-446655440004";

    JsonObject doc_4 = doc.add<JsonObject>();

    JsonArray root_4_value5 = doc_4["value5"].to<JsonArray>();
    copyArray(sens4arr, totSamp, root_4_value5);
    doc_4["guid"] = "550e8400-e29b-41d4-a716-446655440005";

    JsonObject doc_5 = doc.add<JsonObject>();

    JsonArray root_5_value6 = doc_5["value6"].to<JsonArray>();
    copyArray(sens5arr, totSamp, root_5_value6);
    doc_5["guid"] = "550e8400-e29b-41d4-a716-446655440006";

    JsonObject doc_6 = doc.add<JsonObject>();

    JsonArray root_6_value7 = doc_6["value7"].to<JsonArray>();
    copyArray(sens6arr, totSamp, root_6_value7);
    doc_6["guid"] = "550e8400-e29b-41d4-a716-446655440007";

    JsonObject doc_7 = doc.add<JsonObject>();

    JsonArray root_7_value8 = doc_7["value8"].to<JsonArray>();
    copyArray(sens7arr, totSamp, root_7_value8);
    doc_7["guid"] = "550e8400-e29b-41d4-a716-446655440008";

    JsonArray root_8_timestamp = doc[8]["timestamp"].to<JsonArray>();
    copyArray(timestampCPU, totSamp, root_8_timestamp);

    doc[9]["guidteensy"] = GUID;

    doc.shrinkToFit(); // optional

    Serial.print("JSON built, Log: ");
    serializeJson(doc, loggingSerial8); // Send over Json
    Serial8.flush();
    Serial.println();

    doc.clear();

    cleararr(sens0arr, totSamp);
    cleararr(sens1arr, totSamp);
    cleararr(sens2arr, totSamp);
    cleararr(sens3arr, totSamp);
    cleararr(sens4arr, totSamp);
    cleararr(sens5arr, totSamp);
    cleararr(sens6arr, totSamp);
    cleararr(sens7arr, totSamp);
    cleararr(timestampCPU, totSamp);

    // Clears every array to be filled again later.

    makejson = false;
  }
}