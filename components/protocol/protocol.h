#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define MAC_ADDRESS_LENGTH 18
#define payload_length 19

#define MAC_ADDRESS "00:1A:7D:DA:71:13" //Replace with the actual MAC address of the device
#define COUNTRY_CODE "AU"

typedef struct {
    uint8_t payload[payload_length];
} event_payload_t;

#endif

