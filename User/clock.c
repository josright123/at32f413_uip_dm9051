#include "at32f413.h"

/* HEXT 8MHz x18 = 144MHz sysclk, APB2 = 72MHz so SPI1 DIV_4 = 18MHz (<=20MHz) */
void system_clock_config(void)
{
  crm_reset();
  crm_clock_source_enable(CRM_CLOCK_SOURCE_HEXT, TRUE);
  while(crm_hext_stable_wait() == ERROR);
  crm_pll_config(CRM_PLL_SOURCE_HEXT, CRM_PLL_MULT_18, CRM_PLL_OUTPUT_RANGE_GT72MHZ);
  crm_clock_source_enable(CRM_CLOCK_SOURCE_PLL, TRUE);
  while(crm_flag_get(CRM_PLL_STABLE_FLAG) != SET);
  crm_ahb_div_set(CRM_AHB_DIV_1);
  crm_apb2_div_set(CRM_APB2_DIV_2);
  crm_apb1_div_set(CRM_APB1_DIV_2);
  crm_auto_step_mode_enable(TRUE);
  crm_sysclk_switch(CRM_SCLK_PLL);
  while(crm_sysclk_switch_status_get() != CRM_SCLK_PLL);
  crm_auto_step_mode_enable(FALSE);
  system_core_clock_update();
}
