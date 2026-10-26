#ifndef LINK_H
#define LINK_H
#include "mmwlan.h"
#include "esp_log.h"
#include "esp_err.h"
#include "protocol.h"

void link_state_change_hanndler(enum mmwlan_link_state link_state, void *arg);
void status_handler(enum mmwlan_sta_state sta_state);
static bool mac_address_is_valid(const uint8_t mac[6]);
bool halow_transport_is_link_up();
#endif