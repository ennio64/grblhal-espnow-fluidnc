#include "../espnow_fluidnc_proto.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static efn_ctx_t *receiver;static uint8_t result[600];static size_t result_n;static bool send_wire(const uint8_t*m,const uint8_t*p,size_t n){(void)m;assert(n<=250);efn_receive(receiver,(const uint8_t*)"\x02\0\0\0\0\x01",p,n);return true;}static void got(const uint8_t*p,size_t n){memcpy(result,p,n);result_n=n;}
int main(void){efn_ctx_t tx,rx;efn_io_t a={0},b={0};uint8_t mac[6]={2,0,0,0,0,1},data[500];for(size_t i=0;i<sizeof(data);i++)data[i]=(uint8_t)i;a.send_packet=send_wire;b.on_rx_stream_bytes=got;efn_init(&tx,&a,mac,"tx");efn_init(&rx,&b,mac,"rx");receiver=&rx;tx.replay.nonce=0x12345678;rx.replay.nonce=0x12345678;assert(efn_send_stream(&tx,mac,data,sizeof(data)));assert(result_n==500&&!memcmp(data,result,500));puts("fragmentation/reassembly >250 bytes: PASS");return 0;}
