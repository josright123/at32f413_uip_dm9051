
#include "enc28j60.h"
#include "at32f413.h"
/* SPI1 PA5 SCK PA6 MISO PA7 MOSI PA4 CS */
#define CS_L() gpio_bits_reset(GPIOA,GPIO_PINS_4)
#define CS_H() gpio_bits_set(GPIOA,GPIO_PINS_4)
static uint8_t spi_rw(uint8_t d){while(spi_i2s_flag_get(SPI1,SPI_I2S_TDBE_FLAG)==RESET);spi_i2s_data_transmit(SPI1,d);while(spi_i2s_flag_get(SPI1,SPI_I2S_RDBF_FLAG)==RESET);return spi_i2s_data_receive(SPI1);}
static void delay_ms(volatile uint32_t n){while(n--){volatile uint32_t i=8000;while(i--);}}
/* ENC28J60 regs - banked, simplified driver */
static uint8_t bank;
#define RCR 0x00
#define WCR 0x40
#define BFS 0x80
#define BFC 0xA0
#define SRC 0xFF
enum{ERDPTL=0x00,ERDPTH, EWRPTL,EWRPTH, ETXSTL,ETXSTH, ETXNDL,ETXNDH, ERXSTL,ERXSTH, ERXNDL,ERXNDH, ERXRDPTL,ERXRDPTH, ERXWRPTL,ERXWRPTH, EDMASTL,EDMASTH, EDMANDL,EDMANDH, EDMADSTL,EDMADSTH, EDMACSL,EDMACSH, EIE=0x1B,EIR,ESTAT,ECON2,ECON1};
enum{ENC_B1=0x20,ENC_B2=0x40,ENC_B3=0x60};
#define EHT0 (0x00|ENC_B1)
#define MACON1 (0x00|ENC_B2)
#define MACON3 (0x02|ENC_B2)
#define MACON4 (0x03|ENC_B2)
#define MABBIPG (0x04|ENC_B2)
#define MAIPGL (0x06|ENC_B2)
#define MAIPGH (0x07|ENC_B2)
#define MAMXFLL (0x0A|ENC_B2)
#define MAMXFLH (0x0B|ENC_B2)
#define MICMD (0x12|ENC_B2)
#define MIREGADR (0x14|ENC_B2)
#define MIWRL (0x16|ENC_B2)
#define MIWRH (0x17|ENC_B2)
#define MIRDL (0x18|ENC_B2)
#define MIRDH (0x19|ENC_B2)
#define MAADR5 (0x00|ENC_B3)
#define MAADR6 (0x01|ENC_B3)
#define MAADR3 (0x02|ENC_B3)
#define MAADR4 (0x03|ENC_B3)
#define MAADR1 (0x04|ENC_B3)
#define MAADR2 (0x05|ENC_B3)
#define EREVID (0x12|ENC_B3)
#define ECOCON (0x15|ENC_B3)
#define EFLOCON (0x17|ENC_B3)
#define EPAUSL (0x18|ENC_B3)
#define EPAUSH (0x19|ENC_B3)
#define ERXFCON (0x18|ENC_B1)
#define EPKTCNT (0x19|ENC_B1)
#define PHCON1 0x00
#define PHSTAT1 0x01
#define PHID1 0x02
#define PHID2 0x03
#define PHCON2 0x10
#define PHSTAT2 0x11
#define PHIE 0x12
#define PHIR 0x13
#define PHLCON 0x14
static void set_bank(uint8_t a){uint8_t b=a&0x60;if(b!=bank){CS_L();spi_rw(BFC|ECON1);spi_rw(0x03);CS_H();CS_L();spi_rw(BFS|ECON1);spi_rw(b>>5);CS_H();bank=b;}}
static uint8_t read_reg(uint8_t a){set_bank(a);CS_L();spi_rw(RCR|(a&0x1F));uint8_t v=spi_rw(0xFF);if(a&0x80)v=spi_rw(0xFF);CS_H();return v;}
/* MAC/MII regs need dummy byte: mark by caller using read_reg_mii */
static uint8_t read_mii_reg(uint8_t a){set_bank(a);CS_L();spi_rw(RCR|(a&0x1F));spi_rw(0xFF);uint8_t v=spi_rw(0xFF);CS_H();return v;}
static void write_reg(uint8_t a,uint8_t v){set_bank(a);CS_L();spi_rw(WCR|(a&0x1F));spi_rw(v);CS_H();}
static void write_phy(uint8_t a,uint16_t v){write_reg(MIREGADR,a);write_reg(MIWRL,v&0xFF);write_reg(MIWRH,v>>8);while(read_mii_reg(0x0A|ENC_B2)&0x01);} /* MISTAT busy */
static uint16_t next_pkt;
#define RXSTART 0x0000
#define RXSTOP 0x19FF
#define TXSTART 0x1A00
void enc28j60_spi_init(void){
 crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK,TRUE);
 crm_periph_clock_enable(CRM_SPI1_PERIPH_CLOCK,TRUE);
 gpio_init_type g; gpio_default_para_init(&g);
 g.gpio_pins=GPIO_PINS_5|GPIO_PINS_6|GPIO_PINS_7; g.gpio_mode=GPIO_MODE_MUX; g.gpio_out_type=GPIO_OUTPUT_PUSH_PULL; g.gpio_drive_strength=GPIO_DRIVE_STRENGTH_STRONGER; g.gpio_pull=GPIO_PULL_NONE; gpio_init(GPIOA,&g);
 /* TODO check datasheet AF table: SPI1 on PA5/6/7 */
 gpio_pin_mux_config(GPIOA,GPIO_PINS_SOURCE5,GPIO_MUX_5);
 gpio_pin_mux_config(GPIOA,GPIO_PINS_SOURCE6,GPIO_MUX_5);
 gpio_pin_mux_config(GPIOA,GPIO_PINS_SOURCE7,GPIO_MUX_5);
 g.gpio_pins=GPIO_PINS_4; g.gpio_mode=GPIO_MODE_OUTPUT; gpio_init(GPIOA,&g); CS_H();
 spi_init_type s; spi_default_para_init(&s);
 s.transmission_mode=SPI_TRANSMIT_FULL_DUPLEX; s.master_slave_mode=SPI_MODE_MASTER; s.mclk_freq_division=SPI_MCLK_DIV_4; /* APB2/4 <=20MHz check your clock tree */
 s.first_bit_transmission=SPI_FIRST_BIT_MSB; s.frame_bit_num=SPI_FRAME_8BIT; s.clock_polarity=SPI_CLOCK_POLARITY_LOW; s.clock_phase=SPI_CLOCK_PHASE_1EDGE; s.cs_mode_selection=SPI_CS_SOFTWARE_MODE;
 spi_init(SPI1,&s); spi_enable(SPI1,TRUE);
}
uint8_t enc28j60_read_rev(void){return read_reg(EREVID);}
void enc28j60_init(uint8_t *mac){
 enc28j60_spi_init(); bank=0xFF;
 CS_L(); spi_rw(SRC); CS_H(); delay_ms(2);
 next_pkt=RXSTART;
 write_reg(ERXSTL,RXSTART&0xFF); write_reg(ERXSTH,RXSTART>>8);
 write_reg(ERXRDPTL,RXSTOP&0xFF); write_reg(ERXRDPTH,RXSTOP>>8);
 write_reg(ERXNDL,RXSTOP&0xFF); write_reg(ERXNDH,RXSTOP>>8);
 write_reg(ETXSTL,TXSTART&0xFF); write_reg(ETXSTH,TXSTART>>8);
 write_reg(ERXFCON,0xA1); /* UCEN|CRCEN|BCEN */
 write_reg(MACON1,0x0D); /* MARXEN|RXPAUS|TXPAUS */
 write_reg(MACON3,0x32); /* PADCFG0|TXCRCEN|FRMLNEN|FULDPX */
 write_reg(MABBIPG,0x15); write_reg(MAIPGL,0x12); write_reg(MAIPGH,0x0C);
 write_reg(MAMXFLL,1518&0xFF); write_reg(MAMXFLH,1518>>8);
 write_reg(MAADR1,mac[0]); write_reg(MAADR2,mac[1]); write_reg(MAADR3,mac[2]); write_reg(MAADR4,mac[3]); write_reg(MAADR5,mac[4]); write_reg(MAADR6,mac[5]);
 write_phy(PHCON1,0x0100); /* full duplex */
 write_phy(PHCON2,0x0100); /* HDLDIS */
 write_phy(PHLCON,0x0476);
 /* ECON1 RXEN */
 CS_L(); spi_rw(BFS|ECON1); spi_rw(0x04); CS_H();
}
static void read_buf(uint8_t *buf,uint16_t len){CS_L();spi_rw(0x3A);while(len--)*buf++=spi_rw(0xFF);CS_H();}
static void write_buf(uint8_t *buf,uint16_t len){CS_L();spi_rw(0x7A);while(len--)spi_rw(*buf++);CS_H();}
uint16_t enc28j60_packet_receive(uint8_t *buf,uint16_t maxlen){
 if(read_reg(EPKTCNT)==0) return 0;
 write_reg(ERDPTL,next_pkt&0xFF); write_reg(ERDPTH,next_pkt>>8);
 uint8_t hdr[6]; read_buf(hdr,6);
 next_pkt=hdr[0]|(hdr[1]<<8);
 uint16_t len=(hdr[2]|(hdr[3]<<8))-4; /* strip CRC */
 if(len>maxlen) len=maxlen;
 read_buf(buf,len);
 uint16_t rdpt=next_pkt-1; if(next_pkt==RXSTART) rdpt=RXSTOP;
 write_reg(ERXRDPTL,rdpt&0xFF); write_reg(ERXRDPTH,rdpt>>8);
 CS_L(); spi_rw(BFS|ECON2); spi_rw(0x40); CS_H(); /* PKTDEC */
 return len;
}
void enc28j60_packet_send(uint8_t *buf,uint16_t len){
 write_reg(EWRPTL,TXSTART&0xFF); write_reg(EWRPTH,TXSTART>>8);
 write_reg(ETXNDL,(TXSTART+len)&0xFF); write_reg(ETXNDH,(TXSTART+len)>>8);
 CS_L(); spi_rw(0x7A); spi_rw(0x00); CS_H(); /* per-packet control */
 write_buf(buf,len);
 CS_L(); spi_rw(BFS|ECON1); spi_rw(0x08); CS_H(); /* TXRTS */
 while(read_reg(ECON1)&0x08);
}
