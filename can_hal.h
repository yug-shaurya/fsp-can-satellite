#ifndef CAN_HAL_H
#define CAN_HAL_H

#include <stdint.h>

#define CAN_MAX_DATA_LEN 8

typedef struct {
    uint16_t id;                // 11-bit standard ID
    uint8_t  dlc;               // 0–8
    uint8_t  data[CAN_MAX_DATA_LEN];
} can_frame_t;

// Initialize CAN peripheral
void can_init(void);

// Send CAN frame
int can_send(can_frame_t *frame);

// RX callback (called from ISR)
void can_rx_isr(can_frame_t *frame);

#endif
