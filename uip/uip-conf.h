#ifndef __UIP_CONF_H__
#define __UIP_CONF_H__
#include <stdint.h>
typedef uint8_t u8_t;typedef uint16_t u16_t;typedef uint16_t uip_stats_t;
#define UIP_CONF_MAX_CONNECTIONS 4
#define UIP_CONF_MAX_LISTENPORTS 5
#define UIP_CONF_BUFFER_SIZE 1500
#define UIP_CONF_BYTE_ORDER UIP_LITTLE_ENDIAN
#define UIP_CONF_LOGGING 0
#define UIP_CONF_UDP 0
typedef int uip_tcp_appstate_t;
void echo_appcall(void);
#define UIP_APPCALL echo_appcall
#endif
