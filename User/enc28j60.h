#ifndef ENC28J60_H
#define ENC28J60_H
#include <stdint.h>
void enc28j60_init(uint8_t *mac);
uint16_t enc28j60_packet_receive(uint8_t *buf,uint16_t maxlen);
void enc28j60_packet_send(uint8_t *buf,uint16_t len);
uint8_t enc28j60_read_rev(void);
#endif
