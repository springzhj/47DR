#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

#define CONFIG_FILE "/home/xilinx/app_config.bin"


void save_ethernet_config(uint8_t cmd_type, const uint8_t *data, uint8_t len);
void save_arp_mac_config(uint8_t cmd_type);
void load_and_apply_config(void);
void print_current_config(int client_idx);

#endif /* CONFIG_H */
