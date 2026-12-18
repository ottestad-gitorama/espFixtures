#pragma once
#include "constants.h"
#include <string.h>
#include "esp_wifi.h"
#include "esp_now.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "protocol.h"
#include "utils.h"


void radioSetup();
void sendLightFrame();
void print_mac_address();
// void sendCommand(uint8_t peerNo, uint8_t message, uint16_t par);
void sendMessage(const uint8_t *peer_address,message_enum msg_type, uint16_t parameter, uint16_t value);
// void sendDiscoverRequest();
bool waitForReply();
void changeWifiChannel(uint8_t wifiChannel);
bool isLegalWifiChannel(uint8_t wifiChannel);
void removeAllPeers(void);


bool ota_send_begin(const uint8_t *peer_address, 
                         uint32_t session_id,
                         uint32_t firmware_size);

void ota_send_data(const uint8_t *peer_address, 
                        uint32_t session_id,
                         uint8_t *data, 
                        uint16_t data_length, 
                        uint32_t offset);

void ota_send_control(const uint8_t *peer_address, uint32_t session_id, uint8_t message_type);
