#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "protocol.h"

void ble_service_init(void);
bool ble_service_poll(protocol_rx_packet_t *packet);
bool ble_service_notify(const uint8_t *data, uint8_t length);
void ble_service_process(void);
bool ble_service_is_connected(void);
bool ble_service_take_overflow(void);
