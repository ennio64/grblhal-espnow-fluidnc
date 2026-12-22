#ifndef ESPNOW_FLUIDNC_TRANSPORT_H
#define ESPNOW_FLUIDNC_TRANSPORT_H
#include "espnow_fluidnc_proto.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ESP-IDF 4.3 transport. Peer channel=0 follows the active Wi-Fi interface,
 * matching FluidNC registerPeer(); no channel hopping is performed. */
bool efn_transport_init(efn_ctx_t *ctx);
void efn_transport_start_pair_scan(void);
bool efn_transport_set_peer(const uint8_t mac[6], const uint8_t lmk[16]);
bool efn_transport_del_peer(const uint8_t mac[6]);
uint8_t efn_transport_channel(void);
uint8_t efn_transport_ifidx(void);
void efn_transport_sync_wifi(void);
bool efn_transport_queue_tx(const uint8_t mac[6], const uint8_t *data, size_t len);
size_t efn_transport_peer_count(void);
bool efn_transport_get_peer(size_t index, uint8_t mac[6]);
#endif
