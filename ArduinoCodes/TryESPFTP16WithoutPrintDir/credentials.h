#ifndef CREDENTIALS_H
#define CREDENTIALS_H

#define WIFI_SSID1 PROGMEM "RathumpaWiFi"
#define WIFI_PASSWORD1 PROGMEM "brucelee" // Use when I'm here

#define WIFI_SSID2 PROGMEM "TERAWANG_ORBIT"
#define WIFI_PASSWORD2 PROGMEM "terawang2025" // Backup when I'm not here

#define WIFI_SSID3 PROGMEM "TERAWANG"
#define WIFI_PASSWORD3 PROGMEM "terawang2025" // Use when I'm not here

#define WIFI_SSID4 PROGMEM "LSKK_Lantai2"
#define WIFI_PASSWORD4 PROGMEM "lskk12345" // Another backup

#define WIFI_SSID5 PROGMEM "LSKKWorks"
#define WIFI_PASSWORD5 PROGMEM "1234567890" // Last backup

#define GUID PROGMEM "aa5ac152-3379-4f0b-8253-7591669e4e82" // Permanent GUID

#define ftp_server PROGMEM "ftp-sth.pptik.id"
#define ftp_user PROGMEM "terawang"
#define ftp_pass PROGMEM "Terawang@#2025"
#define ftp_port PROGMEM 2121
#define dirName PROGMEM "/"
#define nxtdirName PROGMEM "/terawang"

#define MQTT_BROKER_ADDRESS PROGMEM "rmq230.pptik.id"
#define MQTT_PORT 1883
#define MQTT_CLIENT_ID PROGMEM "TerawangGlobal"
#define MQTT_USERNAME PROGMEM "/terawang:terawang"
#define MQTT_PASSWORD PROGMEM "Terawang@#2025"
#define PUBLISH_TOPIC PROGMEM "terawang"
#define SUBSCRIBE_TOPIC PROGMEM "terawang"

#endif // CREDENTIALS_H