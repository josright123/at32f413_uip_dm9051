
#include "at32f413.h"
#include "uip.h"
#include "uip_arp.h"
#include "uip_timer.h"
#include "enc28j60.h"
#include "uart.h"
#include "dm9051.h"
uint32_t counter = 0;
volatile uint32_t sys_ms;
void system_clock_config(void);
void SysTick_Handler(void){sys_ms++;}
clock_time_t clock_time(void){return sys_ms;}
void echo_appcall(void){if(uip_newdata())uip_send(uip_appdata,uip_datalen());}
void probe_log(uint16_t pid)
{
	if (pid == DM9051_PID) {
		app_hal_print("DM9051 found: %04x\r\n", pid);
	} else {
		app_hal_print("DM9051 not found: %04x\r\n", pid);
		while (1)
		  ; /* System halt — DM9051 not found */
	}
}

void mac_log(const uint8_t *mac)
{
	hal_print("[DM9051] MAC %02X:%02X:%02X:%02X:%02X:%02X\r\n",
		mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}
void ip_log(const uip_ipaddr_t ip)
{
	hal_print("[PING] IP %u.%u.%u.%u\r\n",
		uip_ipaddr1(ip), uip_ipaddr2(ip),
		uip_ipaddr3(ip), uip_ipaddr4(ip));
}
int main(void){
	uint16_t pid;
 system_clock_config(); /* BSP: set to your HEXT/HICK config, check SPI1 APB2 divider <=20MHz */
 systick_clock_source_config(SYSTICK_CLOCK_SOURCE_AHBCLK_NODIV);
 SysTick_Config(system_core_clock/1000);
 hal_usart_at_command_trans_init_std(115200,USART_DATA_8BITS,USART_PARITY_NONE,USART_STOP_1_BIT);
 app_hal_print("AT32F413_UIP_DM9051\r\n");
 static uint8_t mac[6]={0x00,0x11,0x22,0x33,0x44,0x55};
 dm9051_conf(); pid = dm9051_probe(); probe_log(pid); dm9051_init(mac); //enc28j60_init(mac);
 uip_init(); uip_arp_init(); uip_setethaddr((*(struct uip_eth_addr*)mac));
	mac_log(mac);
 uip_ipaddr_t ip;
 uip_ipaddr(ip,192, 168,  6, 100); uip_sethostaddr(ip);
	ip_log(ip);
 uip_ipaddr(ip,192, 168,  6, 254); uip_setdraddr(ip);
 uip_ipaddr(ip,255, 255, 255,  0); uip_setnetmask(ip);
 uip_listen(HTONS(1000));
 struct uip_timer periodic,arp; uip_timer_set(&periodic,CLOCK_SECOND/2); uip_timer_set(&arp,CLOCK_SECOND*10);
 while(1){
  uip_len= dm9051_rx(uip_buf); //enc28j60_packet_receive(uip_buf,UIP_BUFSIZE);
  if(uip_len>0){
   uint16_t t=((struct uip_eth_hdr*)uip_buf)->type;
   if(t==htons(UIP_ETHTYPE_IP)){uip_arp_ipin();uip_input();if(uip_len>0){uip_arp_out(); dm9051_tx(uip_buf, uip_len); /*enc28j60_packet_send(uip_buf,uip_len);*/}}
   else if(t==htons(UIP_ETHTYPE_ARP)){uip_arp_arpin();if(uip_len>0) dm9051_tx(uip_buf, uip_len); /*enc28j60_packet_send(uip_buf,uip_len);*/ }
  }
  if(uip_timer_expired(&periodic)){uip_timer_reset(&periodic);for(int i=0;i<UIP_CONNS;i++){uip_periodic(i);if(uip_len>0){uip_arp_out(); dm9051_tx(uip_buf, uip_len); /*enc28j60_packet_send(uip_buf,uip_len);*/}}}
  if(uip_timer_expired(&arp)){app_hal_print("uip_timer_expired(&arp) %lu\r\n", counter++); uip_timer_reset(&arp);uip_arp_timer();}
 }
}
