#ifndef _WIFI_POWER_OFFSET_CFG_H_
#define _WIFI_POWER_OFFSET_CFG_H_

#define PWR_TABLE_GET_VAL(val) (((float)(val) / 10.0))

void wifi_select_table(int16_t **rf_tpc_tab);

int wifi_set_power_offset(uint16_t freq, int16_t *power_oft, uint8_t rate_num);

int wifi_pwr_oft_find_ch_column(uint16_t ch, bool is_6ghz);

/* set power table */
int wifi_set_power_table(int16_t *power_table);

/* get power table */
int wifi_get_power_table(int16_t *power_table);

#endif

