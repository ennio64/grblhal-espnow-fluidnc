#define ESP_PLATFORM 1
#include "../espnow_fluidnc_plugin.c"
#include <assert.h>
#include <stdio.h>

grbl_hal_t hal;
bool efn_transport_init(efn_ctx_t *ctx) { (void)ctx; return false; }
void efn_transport_start_pair_scan(void) {}
size_t efn_transport_peer_count(void) { return 1u; }
bool efn_transport_get_peer(size_t index, uint8_t mac[6]) { if (index) return false; memset(mac, 0x11, 6); return true; }
static unsigned rt_count, write_count, tx_count;
static bool send_stub(const uint8_t mac[6], const uint8_t *p, size_t n) { (void)mac; (void)p; assert(n <= 250u); tx_count++; return true; }
static int32_t base_read(void) { return SERIAL_NO_DATA; }
static void base_write(const char *s) { (void)s; write_count++; }
bool stream_enqueue_realtime_command(uint8_t c)
{
    if (c == 0x18u) { rt_count++; return true; }
    return false;
}
int main(void)
{
    uint8_t input[] = { 0x18u, 'G', '1', '0', '\n' };
    primary_stream.read = base_read;
    primary_stream.write = base_write;
    bridge_rx_bytes(input, sizeof(input));
    assert(rt_count == 1u);
    assert(bridge_read() == 'G');
    assert(bridge_read() == '1');
    assert(bridge_read() == '0');
    assert(bridge_read() == '\n');
    assert(bridge_read() == SERIAL_NO_DATA);
    plugin_ctx.io.send_packet = send_stub;
    bridge_write("ok\r\n");
    assert(write_count == 1u);
    assert(tx_count == 1u);
    puts("stream bridge realtime/text separation and non-blocking primary TX tee: PASS");
    return 0;
}
