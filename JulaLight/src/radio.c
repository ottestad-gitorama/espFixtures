#include "radio.h"
 
uint8_t broadcastAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
uint8_t peerAddress[] = {0,0,0,0,0,0};
int16_t rssi;
uint16_t packet_loss;
bool first_packet_loss_scan = true;
uint16_t sequence = 0;
bool peerSet = false;
bool doDiscoverBeaconing = false;

uint16_t getCRC(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0x0000;

    while (len--) {
        crc ^= (uint16_t)(*data++) << 8;

        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

bool checkCRC(const uint8_t *data, uint16_t len){
  // Returns true if checksum stored in the last two bytes matches the crc of the rest of the buffer
  if (len < 2) return false;
  uint16_t crc = getCRC(data, len-2);
//  uint16_t expected_crc = ((uint16_t)data[len - 2] << 8) | data[len - 1];
  uint16_t expected_crc = data[len - 2] | ((uint16_t)data[len - 1] << 8);
  if (crc == expected_crc) return true; 
  printf("CRC Failed!\n");
  return false; 
}

void print_mac_address() {
    uint8_t mac[6];
    // Get the Station interface MAC address.
    if (esp_wifi_get_mac(WIFI_IF_STA, mac) == ESP_OK) {
        printf("Local MAC: %02x:%02x:%02x:%02x:%02x:%02x\n", 
                 mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    } else {
        printf("Failed to get MAC address\n");
    }
}

// Callback when data is sent
void on_data_sent(const esp_now_send_info_t *tx_info, esp_now_send_status_t status){
// void on_data_sent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  if (status == ESP_NOW_SEND_FAIL) {
    // I dont care.
  }
}

void setPeer(uint8_t * _peerAddress){
  // The first command or light frame received sets the master.
  peerSet = true;
  memcpy(peerAddress, _peerAddress, 6);
  // Add peer
  printf("Add peer\n");
  esp_now_peer_info_t peerInfo = {
      .channel = 0,
      .encrypt = false,
  };
  memcpy(peerInfo.peer_addr, _peerAddress, 6);
  ESP_ERROR_CHECK(esp_now_add_peer(&peerInfo));
}


// Callback when data is received
void on_data_recv(const esp_now_recv_info_t * esp_now_info, const uint8_t *incomingData, int len) {
  if (!checkCRC(incomingData, len)) return;

  // all messages shares same header, so this works for initial checks
  const message_t* message =  (message_t*) incomingData;
  if (message->protocol_version != PROTOCOL_VERSION) {printf("Wrong protocol\n"); return;}
  message_enum msg_type = message->message_type;
  switch(msg_type){
    case MSG_OTA_BEGIN:
      if (len != sizeof(ota_begin_t)) {printf("Wrong ota begin size\n"); return;}
      break;
    case MSG_OTA_DATA:
      if (len != sizeof(ota_data_t)) {printf("Wrong ota data size\n"); return;}
      break;
    case MSG_OTA_ACK:
      printf("unexpected ota ack\n"); return;
      break;
    case MSG_OTA_END:
    case MSG_OTA_REBOOT:
    case MSG_OTA_ABORT:
      if (len != sizeof(ota_control_t)) {printf("Wrong ota control size\n"); return;}    
      break;
    case MSG_LIGHT_FRAME:
      if (len != sizeof(light_frame_t)) {printf("Wrong light frame size\n"); return;}
      break;
    case MSG_DISCOVER:
    case MSG_IDENTIFY:
    case MSG_STATUS_REQUEST:
    case MSG_CONFIG_SET:
    case MSG_CONFIG_REQUEST:
      if (len != sizeof(message_t)) {printf("Wrong message size\n"); return;}
      break;
    default:
      printf("Illegal message: %i\n", msg_type); return;
      break;
  }

  if (!peerSet) setPeer(esp_now_info->src_addr); // First legal rx selects as master
  rssi = esp_now_info->rx_ctrl->rssi;


  switch (msg_type)
  {
    case MSG_OTA_BEGIN:
    case MSG_OTA_DATA:
    case MSG_OTA_END:
    case MSG_OTA_REBOOT:
    case MSG_OTA_ABORT:
      ota_setPendingMessage(esp_now_info->src_addr, incomingData, len);
      break;
    case MSG_LIGHT_FRAME:
      {
        const light_frame_t* light_frame = (const light_frame_t*) incomingData;
        memcpy(dmx_universe, light_frame->data, DMX_TRANSMITTED_UNIVERSE_SIZE);

        if (first_packet_loss_scan) {
            first_packet_loss_scan = false;
            sequence = light_frame->sequence + 1;
        }
        else {
            if (light_frame->sequence != sequence) {
                packet_loss += (uint16_t)(light_frame->sequence - sequence);
            }
            sequence = light_frame->sequence + 1;
        }        
        
        break;

      }
    case MSG_CONFIG_SET:
      setFixtureConfig((config_enum) message->parameter, message->value);
      break;
    case MSG_CONFIG_REQUEST:
      sendMessage(MSG_CONFIG_REPLY, message->parameter, getFixtureConfig((config_enum) message->parameter));
      break;
    case MSG_DISCOVER:
      doDiscoverBeaconing = true;
      break;
    case MSG_IDENTIFY:
      fixtureIdentify();
      break;
    case MSG_STATUS_REQUEST:
      sendStatus();
      break;
    default:
      printf("Wrong message type\n");
      break;
  }
}

void radioSetup() {
    // Initialize WiFi in Station mode
    printf("Initialize WiFi in Station mode\n");
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    esp_wifi_set_ps(WIFI_PS_MIN_MODEM ); // TESTCODE
    ESP_ERROR_CHECK(esp_wifi_start());

    // Initialize ESP-NOW
    printf("Initi ESP-now\n");
    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(on_data_sent));
    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_data_recv));
}

void sendMessage(message_enum msg_type, uint16_t parameter, uint16_t value){
  message_t message;
  message.protocol_version = PROTOCOL_VERSION;
  message.message_type = msg_type;
  message.parameter = parameter;
  message.value = value;
  message.crc = getCRC((const uint8_t *) &message, sizeof(message_t)-2);
  esp_err_t err = esp_now_send(peerAddress, (uint8_t *) &message, sizeof(message_t)); 
  if (err != ESP_OK) {
    // I dont care
  }
}

void sendStatus(){
  status_reply_t status;
  status.protocol_version = PROTOCOL_VERSION;
  status.message_type = MSG_STATUS_REPLY;
  status.firmware_version = FIRMWARE_VERSION;
  status.battery_mv = (uint16_t)(batteryVoltage*1000.0);
  status.rssi = rssi;
  status.packet_loss = packet_loss;
  status.values[0] = channelValues[0];
  status.values[1] = channelValues[1];
  status.values[2] = channelValues[2];
  status.values[3] = channelValues[3];
  status.crc = getCRC((const uint8_t *) &status, sizeof(status_reply_t)-2);
  esp_err_t err = esp_now_send(peerAddress, (uint8_t *) &status, sizeof(status_reply_t)); 
  if (err != ESP_OK) {
    // I dont care
  }
}


void changeWifiChannel(uint8_t wifiChannel) {
    wifi_country_t country;
    ESP_ERROR_CHECK(esp_wifi_get_country(&country));

    if (wifiChannel < country.schan ||
        wifiChannel >= country.schan + country.nchan) {
        printf("Wi-Fi channel %u is outside the configured range\n", wifiChannel);
        return;
    }

    ESP_ERROR_CHECK(esp_wifi_set_channel(wifiChannel, WIFI_SECOND_CHAN_NONE));
} 

bool isLegalWifiChannel(uint8_t wifiChannel){
  return ((wifiChannel>=1) && (wifiChannel<=11));
}


// OTA from here /////////////////////////////////////////////////


bool ota_pending;
uint8_t ota_pending_peer_address[6];
uint8_t ota_pending_message[250];

static esp_ota_handle_t ota_handle;
static const esp_partition_t *ota_partition;
bool ota_active = false;
uint32_t ota_session_id = 0;
uint32_t ota_offset = 0;
uint32_t ota_firmware_size;
bool ota_upload_successfull = false;

void ota_setPendingMessage(const uint8_t *peer_address, const uint8_t *message, int len){
  // Store ota message to perform them inside main loop
  if (__atomic_load_n(&ota_pending, __ATOMIC_ACQUIRE)) return; // ignore incomming if one in queue. Master will resend.
  if (len < 4 || len > sizeof(ota_pending_message)) return; // ignore because too long for buffer.
  memcpy(ota_pending_peer_address, peer_address, 6);
  memcpy(ota_pending_message, message, len);
  __atomic_store_n(&ota_pending, true, __ATOMIC_RELEASE);
}

void ota_doPendingMessage(){
  // perform the ota message in queueueueueue
  if (!__atomic_load_n(&ota_pending, __ATOMIC_ACQUIRE)) return;
  const ota_control_t* msg = (ota_control_t*) ota_pending_message; // same header for all
  switch(msg->message_type){
    case MSG_OTA_BEGIN:
      ota_begin(ota_pending_peer_address, (ota_begin_t*) ota_pending_message);
      break;
    case MSG_OTA_DATA:
      ota_data(ota_pending_peer_address, (ota_data_t*) ota_pending_message);
      break;
    case MSG_OTA_END:
      ota_end(ota_pending_peer_address, (ota_control_t*) ota_pending_message);
      break;
    case MSG_OTA_REBOOT:
      ota_reboot(ota_pending_peer_address, (ota_control_t*) ota_pending_message);
      break;
    case MSG_OTA_ABORT:
      ota_abort(ota_pending_peer_address, (ota_control_t*) ota_pending_message);
      break;
  }
  __atomic_store_n(&ota_pending, false, __ATOMIC_RELEASE);
  
}

bool ota_Acknowledge(const uint8_t *peer_address, uint8_t type, uint8_t status){
  ota_ack_t msg;
  msg.protocol_version = PROTOCOL_VERSION;
  msg.message_type = MSG_OTA_ACK;
  msg.acknowledged_type = type;
  msg.next_offset = ota_offset;
  msg.session_id = ota_session_id;
  msg.status = status;
  msg.crc = getCRC((const uint8_t *) &msg, sizeof(ota_ack_t)-2);
  esp_err_t err = esp_now_send(peer_address, (uint8_t *) &msg, sizeof(ota_ack_t)); 
  return (err == ESP_OK); // not used for now but who knows

}

void ota_begin(const uint8_t *peer_address, ota_begin_t *msg){
  if (ota_active){
    ota_Acknowledge(peer_address, msg->message_type, false);
    return;
  }
  
  ota_firmware_size = msg->firmware_size;
  ota_session_id = msg->session_id;
  ota_partition = esp_ota_get_next_update_partition(NULL);
  esp_err_t err = esp_ota_begin(
      ota_partition,
      msg->firmware_size,
      &ota_handle
  );
  ota_offset = 0;
  ota_upload_successfull = false;
  ota_active = (err == ESP_OK);
  ota_Acknowledge(peer_address, msg->message_type, err == ESP_OK);
}

void ota_data(const uint8_t *peer_address, ota_data_t *msg){
  if (msg->session_id != ota_session_id) return; // Ignore other sessions
  if (!ota_active){
    ota_Acknowledge(peer_address, msg->message_type, false); // No active session
    return;
  }
  if (msg->data_length > OTA_CHUNK_SIZE) {
    ota_Acknowledge(peer_address, msg->message_type, false); // Too long
    return;
  }
  if (msg->offset < ota_offset){ // ignore but send new ack if repeated data
    ota_Acknowledge(peer_address, msg->message_type, true);
    return;
  } 
  if (msg->offset > ota_offset){ // Fail - abort
    ota_Acknowledge(peer_address, msg->message_type, false);
    return;
  } 
  if (msg->offset + msg->data_length > ota_firmware_size){ // Fail - abort
    ota_Acknowledge(peer_address, msg->message_type, false);
    return;  
  }
  esp_err_t err = esp_ota_write(
      ota_handle,
      msg->data,
      msg->data_length
  );
  if (err == ESP_OK) ota_offset += msg->data_length;
  ota_Acknowledge(peer_address, msg->message_type, err == ESP_OK);
}

void ota_end(const uint8_t *peer_address, ota_control_t *msg){
  if (msg->session_id != ota_session_id) return; // Ignore other sessions
  if (!ota_active){
    ota_Acknowledge(peer_address, msg->message_type, false);
    return;
  }
  if (ota_upload_successfull){
    ota_Acknowledge(peer_address, msg->message_type, true); // send new ack
    return;    
  }
  if (ota_offset != ota_firmware_size) {
    ota_Acknowledge(peer_address, msg->message_type, false);
    return;
  }
  esp_err_t err = esp_ota_end(ota_handle);
  ota_upload_successfull = (err==ESP_OK);
  ota_Acknowledge(peer_address, msg->message_type, err == ESP_OK);
}

void ota_reboot(const uint8_t *peer_address, ota_control_t *msg){
  if (msg->session_id != ota_session_id) return; // Ignore other sessions
  if (!ota_upload_successfull){
    ota_Acknowledge(peer_address, msg->message_type, false);
    return;
  }
  esp_err_t err = esp_ota_set_boot_partition(ota_partition);
  ota_Acknowledge(peer_address, msg->message_type, err == ESP_OK);
  delay(50); // Give acknowledge time to transmit
  if (err == ESP_OK) esp_restart();
}

void ota_abort(const uint8_t *peer_address, ota_control_t *msg){
  if (msg->session_id != ota_session_id) return; // Ignore other sessions
  ota_upload_successfull = false;
  if (!ota_active){
    ota_Acknowledge(peer_address, msg->message_type, false);
    return;
  }
  esp_err_t err = esp_ota_abort(ota_handle);
  ota_active = false;
  ota_Acknowledge(peer_address, msg->message_type, err == ESP_OK);
}


