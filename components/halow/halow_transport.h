#ifndef HaLOW_TRANSPORT_H
#define HaLOW_TRANSPORT_H

#include "esp_log.h"
#include "esp_err.h"
#include "protocol.h"
#include "mmhal.h"
#include "link.h"
#include "scan.h"
#include <string.h>
#include "mmwlan_regdb.def"
#include "fpga_spi.h"
#include "esp_pm.h"



esp_err_t halow_transport_init(void);
esp_err_t halow_transport_scan(void);
esp_err_t connect_halow_device(void);
esp_err_t halow_transport_send(void);
esp_err_t halow_transport_send_payload(const uint8_t *data, size_t len);
void wait_for_reconnection(void);

#endif // HaLOW_TRANSPORT_H