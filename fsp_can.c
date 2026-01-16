#include "fsp_can.h"
#include <string.h>

/*
 * CAN payload format:
 * byte 0 : fragment index
 * byte 1 : total fragments
 * byte 2–7 : FSP encoded bytes
 */

typedef struct {
    uint8_t frag_idx;
    uint8_t total_frags;
    uint8_t data[FSP_CAN_DATA_BYTES];
} fsp_can_payload_t;

// RX reassembly buffer
static uint8_t rx_buf[FSP_PKT_MAX_LENGTH];
static uint8_t rx_total_frags = 0;
static uint8_t rx_received_frags = 0;

/* Build CAN ID according to rules */
static uint16_t build_can_id(fsp_packet_t *fsp, uint8_t can_dst)
{
    uint16_t id = 0;

    uint8_t priority = (fsp->type == FSP_PKT_TYPE_CMD ||
                        fsp->type == FSP_PKT_TYPE_DATA_WITH_ACK) ? 1 : 0;

    id |= (priority & 0x01) << 10;
    id |= (fsp->type & 0x03) << 8;
    id |= (fsp->src_adr & 0x07) << 5;
    id |= (can_dst & 0x1F);

    return id;
}

/* TRANSMIT */
void fsp_can_send_packet(fsp_packet_t *fsp)
{
    uint8_t buf[FSP_PKT_MAX_LENGTH];
    uint8_t len;

    fsp_encode(fsp, buf, &len);

    uint8_t total_frags = (len + FSP_CAN_DATA_BYTES - 1) / FSP_CAN_DATA_BYTES;

    // Enforce routing rule
    uint8_t can_dst = FSP_ADR_OBDH;
    if (fsp->type == FSP_PKT_TYPE_NACK || fsp->type == FSP_PKT_TYPE_ACK)
        can_dst = fsp->dst_adr;

    for (uint8_t i = 0; i < total_frags; i++)
    {
        can_frame_t frame;
        fsp_can_payload_t payload = {0};

        payload.frag_idx    = i;
        payload.total_frags = total_frags;

        uint8_t copy_len = (len - i * FSP_CAN_DATA_BYTES >= FSP_CAN_DATA_BYTES)
                           ? FSP_CAN_DATA_BYTES
                           : (len - i * FSP_CAN_DATA_BYTES);

        memcpy(payload.data, &buf[i * FSP_CAN_DATA_BYTES], copy_len);

        frame.id  = build_can_id(fsp, can_dst);
        frame.dlc = 2 + FSP_CAN_DATA_BYTES;
        memcpy(frame.data, &payload, frame.dlc);

        can_send(&frame);
    }
}

/* RECEIVE */
void fsp_can_rx_frame(can_frame_t *frame)
{
    fsp_can_payload_t *pl = (fsp_can_payload_t *)frame->data;

    if (pl->frag_idx == 0)
    {
        rx_total_frags = pl->total_frags;
        rx_received_frags = 0;
    }

    memcpy(&rx_buf[pl->frag_idx * FSP_CAN_DATA_BYTES],
           pl->data,
           FSP_CAN_DATA_BYTES);

    rx_received_frags++;

    if (rx_received_frags == rx_total_frags)
    {
        fsp_packet_t pkt;

        for (uint16_t i = 0; i < FSP_PKT_MAX_LENGTH; i++)
        {
            uint8_t st = fsp_decode(rx_buf[i], &pkt);

            if (st == FSP_PKT_READY)
            {
                extern void fsp_packet_received(fsp_packet_t *);
                fsp_packet_received(&pkt);
                break;
            }
        }
    }
}
