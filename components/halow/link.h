#ifndef LINK_H
#define LINK_H
#include "mmwlan.h"
#include "esp_log.h"
#include "esp_err.h"

void link_state_change_hanndler(enum mmwlan_link_state link_state, void *arg);
#endif