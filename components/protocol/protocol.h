#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>

#define MAC_ADDRESS_LENGTH_BYTES 6
#define MAC_ADDRESS_LENGTH 18
#define PAYLOAD_LENGTH 19
#define PACKET_HEADER_SIZE 14
#define PACKET_LENGTH (PACKET_HEADER_SIZE + PAYLOAD_LENGTH)

#define COUNTRY_CODE "AU"

#define SSID "Halow"
#define SSID_LENGTH sizeof(SSID)
#define PASSPHRASE "Halow123"

extern bool event_id_changed;

struct mac_address
{
    uint8_t OWN_MAC_ADDRESS[MAC_ADDRESS_LENGTH_BYTES];
    uint8_t DESTINATION_MAC_ADDRESS[MAC_ADDRESS_LENGTH_BYTES];
};

extern struct mac_address MAC_ADDRESS;

static const uint8_t ETHERTYPE[2] = {
    0x88, 0xB5
};
#endif

