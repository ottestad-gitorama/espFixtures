#pragma once

#pragma once
#include <stdio.h>
#include <stdint.h>

// #define TEST_RADIO_RANGE
#define PROTOCOL_VERSION 102 // 1.02
#define DISCOVER_REPLY_COUNT 10 // number of random replies for safer discovery
#define DISCOVER_REPLY_RANDOM_TIME 200 // in ms


// FIXTURE ///////////////////////////////////////////////////////////////////////////////////////
#define DMX_TRANSMITTED_UNIVERSE_SIZE 100
extern uint8_t dmx_universe[];

typedef struct
{
    uint16_t  dmx_address;         
    uint8_t wifi_channel;
    uint8_t  channel_count;   // 1 to 6
    uint8_t  personality;     // Future use
    float gamma[6];
} fixture_config_t;

// Master to light //////////////////////////////////////////////////////////////////////////////
typedef struct __attribute__((packed))
{
    uint8_t  protocol_version;    // Protocol compatibility
    uint8_t  message_type;        // MSG_LIGHT_FRAME
    uint16_t sequence;            // Incrementing frame counter for uncritical loss detection
    uint8_t  data[DMX_TRANSMITTED_UNIVERSE_SIZE]; // DMX values
    uint16_t crc;
} light_frame_t;


#define OTA_CHUNK_SIZE 236

typedef struct __attribute__((packed))
{
    uint8_t  protocol_version;
    uint8_t  message_type;
    uint32_t session_id;
    uint32_t firmware_size;
    uint16_t crc;
} ota_begin_t;

typedef struct __attribute__((packed))
{
    uint8_t  protocol_version;
    uint8_t  message_type;
    uint32_t session_id;
    uint32_t offset;
    uint16_t data_length;
    uint8_t  data[OTA_CHUNK_SIZE];
    uint16_t crc;
} ota_data_t;

typedef struct __attribute__((packed))
{
    uint8_t  protocol_version;
    uint8_t  message_type;
    uint32_t session_id;
    uint8_t  acknowledged_type;
    uint8_t  status;
    uint32_t next_offset;
    uint16_t crc;
} ota_ack_t;

// Used for END, REBOOT and ABORT
typedef struct __attribute__((packed))
{
    uint8_t  protocol_version;
    uint8_t  message_type;
    uint32_t session_id;
    uint16_t crc;
} ota_control_t;


// Both ways ////////////////////////////////////////////////////////////////////////////////////////////

typedef struct __attribute__((packed))
{
    uint8_t  protocol_version;    // Protocol compatibility
    uint8_t  message_type;        // ANY
    uint16_t parameter;
    uint16_t value;
    uint16_t crc;
} message_t;


typedef enum
{
    MSG_OTA_BEGIN = 0,          // m -> s
    MSG_OTA_DATA,           // m -> s
    MSG_OTA_ACK,            // s -> m
    MSG_OTA_END,            // m -> s
    MSG_OTA_REBOOT,         // m -> s
    MSG_OTA_ABORT,          // m -> s

    MSG_LIGHT_FRAME = 32,    // m -> s
    MSG_DISCOVER,           // m -> s
    MSG_DISCOVER_REPLY,     // s -> m 
    MSG_IDENTIFY,           // m -> s
    MSG_STATUS_REQUEST,     // m -> s
    MSG_STATUS_REPLY,       // s -> m
    MSG_CONFIG_SET,         // m -> s
    MSG_CONFIG_REQUEST,     // m -> s
    MSG_CONFIG_REPLY,       // s -> m
} message_enum;

typedef enum{
    CFG_ADDRESS = 0,
    CFG_WIFI_CHANNEL,
    CFG_CHANNEL_COUNT,
    CFG_PERSONALITY,
    CFG_GAMMA_0,
    CFG_GAMMA_1,
    CFG_GAMMA_2,
    CFG_GAMMA_3
} config_enum;

// Light to Master ////////////////////////////////////////////////////////////////////////////////////////
typedef struct __attribute__((packed)){
    uint8_t  protocol_version;    // Protocol compatibility
    uint8_t  message_type;        // MSG_STATUS_REPLY
    uint16_t firmware_version;  
    uint8_t  values[4];
    uint16_t battery_mv;
    int16_t rssi;
    uint16_t packet_loss;
    uint16_t crc;
} status_reply_t;




