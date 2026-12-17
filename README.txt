AT32F413 Keil + ENC28J60 + uIP
SPI1 PA5=SCK PA6=MISO PA7=MOSI PA4=CS
Copy from UIPEthernet utility/: uip.c uip.h uip_arp.c uip_arp.h uipopt.h timer.c timer.h into uip/
Keil add User/main.c User/enc28j60.c uip/*.c Include: ..\User;..\uip (project in Projects\)
Check GPIO_MUX_5 for SPI1 PA5/6/7 and SPI divider <=20MHz.
