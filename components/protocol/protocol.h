#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define MAC_ADDRESS_LENGTH 18
#define PAYLOAD_LENGTH 19
#define PACKET_HEADER_SIZE 13
#define PACKET_LENGTH (PACKET_HEADER_SIZE + PAYLOAD_LENGTH)

#define COUNTRY_CODE "AU"

#define SSID "Halow"
#define PASSPHRASE "Halow123"

static bool event_id_changed = false;
static const uint8_t OWN_MAC_ADDRESS[MAC_ADDRESS_LENGTH] = {
    0x00, 0x1A, 0x11, 0xFF, 0xEE, 0xDD
};

static const uint8_t DESTINATION_MAC_ADDRESS[MAC_ADDRESS_LENGTH] = {
    0x00, 0x1A, 0x11, 0xAA, 0xBB, 0xCC
};

static const uint8_t ETHERTYPE[2] = {
    0x88, 0xB5
};
#endif

