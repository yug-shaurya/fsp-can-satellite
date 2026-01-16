#ifndef FSP_CAN_H
#define FSP_CAN_H

#include "fsp.h"
#include "can_hal.h"

#define FSP_CAN_DATA_BYTES   6     // bytes per CAN frame
#define FSP_CAN_MAX_FRAGS   50

void fsp_can_send_packet(fsp_packet_t *fsp);
void fsp_can_rx_frame(can_frame_t *frame);

#endif
