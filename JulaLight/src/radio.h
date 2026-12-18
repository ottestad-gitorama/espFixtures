#pragma once
#include "constants.h"
#include <string.h>
#include "esp_wifi.h"
#include "esp_now.h"
#include "freertos/FreeRTOS.h"
#include "protocol.h"
#include "fixture.h"
#include "esp_random.h"
#include "esp_ota_ops.h"
#include "esp_system.h" 


void radioSetup();
void sendMessage(message_enum, uint16_t parameter, uint16_t value);
void sendStatus();
void print_mac_address();
void changeWifiChannel(uint8_t wifiChannel);
bool isLegalWifiChannel(uint8_t wifiChannel);
extern bool doDiscoverBeaconing;
extern int16_t rssi;
extern uint16_t packet_loss;

void ota_setPendingMessage(const uint8_t *peer_address, const uint8_t *message, int len);
void ota_doPendingMessage();
bool ota_Acknowledge(const uint8_t *peer_address, uint8_t type, uint8_t status);
void ota_begin(const uint8_t *peer_address, ota_begin_t *msg);
void ota_data(const uint8_t *peer_address, ota_data_t *msg);
void ota_end(const uint8_t *peer_address, ota_control_t *msg);
void ota_reboot(const uint8_t *peer_address, ota_control_t *msg);
void ota_abort(const uint8_t *peer_address, ota_control_t *msg);
