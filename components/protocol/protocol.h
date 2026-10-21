#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define MAC_ADDRESS_LENGTH 18
#define payload_length 19


typedef struct {
    uint8_t payload[payload_length];
} event_payload_t;

typedef struct {
    uint8_t version;
    uint8_t type;
    uint16_t sequence_number;
    uint16_t payload_length;
} message_header_t;

#endif