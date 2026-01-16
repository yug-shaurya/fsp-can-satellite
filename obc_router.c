#include "obc_router.h"
#include "fsp_can.h"
#include "comms_rf.h"

void fsp_packet_received(fsp_packet_t *pkt)
{
    // Packet meant for OBC
    if (pkt->dst_adr == FSP_ADR_OBDH)
    {
        // If packet is for ground
        if (pkt->type == FSP_PKT_TYPE_DATA)
        {
            comms_rf_send(pkt);
        }
        return;
    }

    // Forward to destination subsystem
    fsp_can_send_packet(pkt);
}
