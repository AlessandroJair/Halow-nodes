#ifndef HaLOW_TRANSPORT_H
#define HaLOW_TRANSPORT_H

#include "esp_log.h"
#include "esp_err.h"
#include "protocol.h"
#include "mmhal.h"
#include "mmwlan.h"
#include "scan.h"
#include <string.h>
#include "mmwlan_regdb.def"


esp_err_t halow_transport_init();
esp_err_t connect_halow_device();
esp_err_t halow_transport_send(uint8_t *data, size_t length);
#endif // HaLOW_TRANSPORT_H