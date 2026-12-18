#include "radio.h"
#include "constants.h"
#include "terminal.h"
#include "storage.h"
#include "io.h"
#include "dmx.h"
#include "esp_random.h"

uint32_t lastDMXUpdateTime = 0;
bool receivingDMX = false;

void countFixtures(){
    removeAllPeers();
    ledOff();
    for (int i=0; i<5; i++){
        sendMessage(broadcastAddress, MSG_DISCOVER, 0, 0);
        delay(20);
    }
    uint32_t st = millis();
    while(millis()-st < DISCOVER_REPLY_COUNT*DISCOVER_REPLY_RANDOM_TIME){
        ledRed();
        delay(10);
        ledGreen();
        delay(10);
    }
    ledOff();
    delay(500);
    for (int i = 0; i<peerCount; i++){
        sendMessage(peerList[i], MSG_STATUS_REQUEST, 0, 0);
        if (waitForReply()){
            if(status_reply.battery_mv < LOW_BAT_WARNING){
                ledRed();
            } else {
                ledGreen();
            }
            delay(100);
            ledOff();
            delay(400);
        }
    }
}

uint32_t nextRandomBlinkTime[512] = {0};

void app_main() {
    initNVS();
    ioSetup();
    ledRed();
    delay(10);
    printf("Radio setup\n");
    radioSetup();
    delay(10);
    printf("Terminal setup\n");
    terminalSetup();
    delay(10);
    printf("DMX setup\n");
    dmxSetup();


    ledGreen();
    printf("Init randomBlink\n");

    while (true){
        ioUpdate();
        terminalUpdate();
        if (dmxUpdate()){
            lastDMXUpdateTime = millis();
            receivingDMX = true;
        }
        if (millis()-lastDMXUpdateTime > DMX_TIMEOUT){
            receivingDMX = false;
        }
        {
            // printf("%i\t%i\t%i\t%i\t\n", dmx_universe[0], dmx_universe[1], dmx_universe[2], dmx_universe[3]);
            // dmx_status_t s;
            // dmxGetStatus(&s);
            // printf("frames=%" PRIu32 " breaks=%" PRIu32 " slots=%u age=%" PRIu32
            //        "ms boundary_drops=%" PRIu32 " overflow=%" PRIu32
            //        " CH1=%u CH2=%u CH512=%u\n",
            //        s.frames_received, s.breaks_received, s.slots_received,
            //        s.age_ms, s.boundary_drops, s.fifo_overflows,
            //        dmx_universe[0], dmx_universe[1], dmx_universe[511]);
        }
        delay(10); 
        if (sw2a) {
            countFixtures();
            while(sw2a) ioUpdate(); // poor mans edge
        }
       if (sw1a){
        ledGreen();
        dmx_universe[1] = (uint8_t)(255*pots[0]);
        dmx_universe[2] = (uint8_t)(255*pots[0]);
        dmx_universe[3] = (uint8_t)(255*pots[0]);
        dmx_universe[4] = (uint8_t)(255*pots[0]);
        dmx_universe[5] = (uint8_t)(255*pots[1]);
        dmx_universe[6] = (uint8_t)(255*pots[1]);
        dmx_universe[7] = (uint8_t)(255*pots[1]);
        dmx_universe[8] = (uint8_t)(255*pots[1]);
        dmx_universe[9] = (uint8_t)(255*pots[2]);
        dmx_universe[10] = (uint8_t)(255*pots[2]);
        dmx_universe[11] = (uint8_t)(255*pots[2]);
        dmx_universe[12] = (uint8_t)(255*pots[2]);
        dmx_universe[13] = (uint8_t)(255*pots[3]);
        dmx_universe[14] = (uint8_t)(255*pots[3]);
        dmx_universe[15] = (uint8_t)(255*pots[3]);
        dmx_universe[16] = (uint8_t)(255*pots[3]);
        dmx_universe[17] = (uint8_t)(255*pots[3]);
        } else { // DMX MODE
            if (receivingDMX){
                ledGreen();
            } else {
                ledRed();
            }
        }
        if (sw1b){ // Random BLINK
            int randomBlinkLength = (uint32_t)(400.0*pots[0]);
            uint32_t randomBlinkRange = (uint32_t)(30000.0*pots[1]*pots[1]) + 200;
            for (int i=1; i<18; i++){
                uint32_t now = millis();
                uint32_t remaining = nextRandomBlinkTime[i] - now;
                if (now > nextRandomBlinkTime[i]) {
                    dmx_universe[i] = 255;

                    if (now > nextRandomBlinkTime[i] + randomBlinkLength) {
                        nextRandomBlinkTime[i] =
                            now + esp_random() % randomBlinkRange + 50 + randomBlinkLength;
                    }
                } else {
                    uint32_t remaining = nextRandomBlinkTime[i] - now;
                    uint32_t maxWait = randomBlinkRange + 400u + randomBlinkLength;

                    if (remaining > maxWait) {
                        nextRandomBlinkTime[i] = now - 1u;
                    }

                    dmx_universe[i] = 0;
                }            
            }
        }
        sendLightFrame();
    } 


}