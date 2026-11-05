#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"


#define MAC_ADDRESS_LENGTH_BYTES 6
#define MAC_ADDRESS_LENGTH 18
#define PAYLOAD_LENGTH 19
#define PACKET_HEADER_SIZE 14
#define PACKET_LENGTH (PACKET_HEADER_SIZE + PAYLOAD_LENGTH)

#define PAYLOAD_COMMAND_LENGTH 3

#define COUNTRY_CODE CONFIG_COUNTRY_CODE
#ifndef COUNTRY_CODE
#error COUNTRY_CODE must be defined to the appropriate 2 character country code. \
       See mmwlan_regdb.def for valid options.
#endif

#define HALOW_SSID CONFIG_HALOW_SSID
#define HALOW_SSID_LENGTH sizeof(HALOW_SSID)-1
#define PASSPHRASE CONFIG_HALOW_PASSWORD

#define MAX_TIME_LINK 30000
#define MAX_TIME_QUEUE_WAIT 100
#define ATTEMPS 3
#define MAX_TX_RETRIES 5

#define RECONNECT_BACKOFF_MIN_MS 100
#define RECONNECT_BACKOFF_MAX_MS 1000
#define LINK_DOWN_POLL_MS 100

#define CMD_EVENT_QUEUE_LEN 30
struct mac_address
{
    uint8_t OWN_MAC_ADDRESS[MAC_ADDRESS_LENGTH_BYTES];
    uint8_t DESTINATION_MAC_ADDRESS[MAC_ADDRESS_LENGTH_BYTES];
};

typedef struct{
    uint8_t payload[PAYLOAD_COMMAND_LENGTH];
} node_cmd_t;

extern struct mac_address MAC_ADDRESS;

extern volatile bool link_is_up;
extern volatile bool scan_completed;
extern volatile bool gateway_connected;
extern volatile bool gateway_found;

extern struct mmosal_semb *link_up_semaphore;
extern struct mmosal_semb *scan_done_semaphore;
extern struct mmosal_semb *gateway_connected_semaphore;

extern QueueHandle_t cmd_queue_event;

static const uint8_t ETHERTYPE[2] = {
    0x88, 0xB5
};
#endif

