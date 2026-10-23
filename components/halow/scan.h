#ifndef SCAN_H
#define SCAN_H

#include "esp_log.h"
#include "esp_err.h"
#include "mmwlan.h"
#include "protocol.h"

esp_err_t scan_rx_callback(const struct mmwlan_scan_result *result, void *arg);
esp_err_t scan_full_scan_callback(enum mmwlan_scan_state state, void *arg);

#endif // SCAN_H