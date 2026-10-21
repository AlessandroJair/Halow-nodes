#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define MAC_ADDRESS_LENGTH 18
#define payload_length 19


typedef struct {
    uint8_t payload[payload_length];
} event_payload_t;

#endif

