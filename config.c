#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include "config.h"
#include "control.h"
#include "hw_access.h"

#define CONFIG_FILE "/home/xilinx/app_config.bin"

#pragma pack(push, 1)
typedef struct {
    uint8_t valid;
    uint8_t cmd_type;
    uint8_t data[8];
} ConfigEntry;

typedef struct {
    ConfigEntry entry_20;  // ETHERNET_LOCAL_IP_0
    ConfigEntry entry_21;  // ETHERNET_LOCAL_PORT_0
    ConfigEntry entry_22;  // ETHERNET_LOCAL_MAC_0
    ConfigEntry entry_23;  // ETHERNET_DEST_IP_0
    ConfigEntry entry_24;  // ETHERNET_DEST_PORT_0
    ConfigEntry entry_25;  // ETHERNET_DEST_MAC_0
    ConfigEntry entry_26;  // ETHERNET_GATEWAY_IP_0
    ConfigEntry entry_30;  // ETHERNET_LOCAL_IP_1
    ConfigEntry entry_31;  // ETHERNET_LOCAL_PORT_1
    ConfigEntry entry_32;  // ETHERNET_LOCAL_MAC_1
    ConfigEntry entry_33;  // ETHERNET_DEST_IP_1
    ConfigEntry entry_34;  // ETHERNET_DEST_PORT_1
    ConfigEntry entry_35;  // ETHERNET_DEST_MAC_1
    ConfigEntry entry_36;  // ETHERNET_GATEWAY_IP_1
    ConfigEntry entry_0C;  // ARP_MAC_ON
    ConfigEntry entry_0D;  // ARP_MAC_OFF
} ConfigFile;
#pragma pack(pop)

static ConfigFile g_config;

static void write_config_file(void) {
    FILE *fp = fopen(CONFIG_FILE, "wb");
    if (fp) {
        fwrite(&g_config, sizeof(ConfigFile), 1, fp);
        fclose(fp);
        printf("[CONFIG] Saved to %s\n", CONFIG_FILE);
    } else {
        printf("[CONFIG] Failed to save config file\n");
    }
}

void save_ethernet_config(uint8_t cmd_type, const uint8_t *data, uint8_t len) {
    ConfigEntry *entry = NULL;
    uint8_t arp_on = 0, arp_off = 0;

    switch (cmd_type) {
        case 0x20: entry = &g_config.entry_20; break;
        case 0x21: entry = &g_config.entry_21; break;
        case 0x22: entry = &g_config.entry_22; break;
        case 0x23: entry = &g_config.entry_23; break;
        case 0x24: entry = &g_config.entry_24; break;
        case 0x25: entry = &g_config.entry_25; break;
        case 0x26: entry = &g_config.entry_26; break;
        case 0x30: entry = &g_config.entry_30; break;
        case 0x31: entry = &g_config.entry_31; break;
        case 0x32: entry = &g_config.entry_32; break;
        case 0x33: entry = &g_config.entry_33; break;
        case 0x34: entry = &g_config.entry_34; break;
        case 0x35: entry = &g_config.entry_35; break;
        case 0x36: entry = &g_config.entry_36; break;
    }

    if (entry) {
        entry->valid = 1;
        entry->cmd_type = cmd_type;
        memcpy(entry->data, data, len);
        printf("[CONFIG] Saved config for cmd 0x%02X\n", cmd_type);
        write_config_file();
    }
}

void save_arp_mac_config(uint8_t cmd_type) {
    g_config.entry_0C.valid = 0;
    g_config.entry_0D.valid = 0;

    if (cmd_type == 0x0C) {
        g_config.entry_0C.valid = 1;
        g_config.entry_0D.valid = 0;
        g_config.entry_0C.cmd_type = 0x0C;
        printf("[CONFIG] Saved ARP_MAC_ON\n");
    } else if (cmd_type == 0x0D) {
        g_config.entry_0D.valid = 1;
        g_config.entry_0C.valid = 0;
        g_config.entry_0D.cmd_type = 0x0D;
        printf("[CONFIG] Saved ARP_MAC_OFF\n");
    }
    write_config_file();
}

static void apply_config_entry(ConfigEntry *entry) {
    if (!entry || !entry->valid) return;

    uint8_t cmd = entry->cmd_type;
    uint8_t *data = entry->data;
    int len = sizeof(entry->data);
    printf("[CONFIG] Applying config for cmd 0x%02X, data: ", cmd);
    for (int i = 0; i < len; i++) {
        printf("%02X ", data[i]);
    }
    printf("\n");
    switch (cmd) {
        case 0x20:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8005 * 4,
                       (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3]);
            break;
        case 0x21:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8004 * 4, data[0] << 8 | data[1]);
            break;
        case 0x22:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8007 * 4, data[0] << 8 | data[1]);
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8006 * 4,
                       (data[2] << 24) | (data[3] << 16) | (data[4] << 8) | data[5]);
            break;
        case 0x23:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8009 * 4,
                       (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3]);
            break;
        case 0x24:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8008 * 4, data[0] << 8 | data[1]);
            break;
        case 0x25:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x800B * 4, data[0] << 8 | data[1]);
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x800A * 4,
                       (data[2] << 24) | (data[3] << 16) | (data[4] << 8) | data[5]);
            break;
        case 0x26:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x800C * 4,
                       (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3]);
            break;
        case 0x30:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8015 * 4,
                       (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3]);
            break;
        case 0x31:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8014 * 4, data[0] << 8 | data[1]);
            break;
        case 0x32:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8017 * 4, data[0] << 8 | data[1]);
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8016 * 4,
                       (data[2] << 24) | (data[3] << 16) | (data[4] << 8) | data[5]);
            break;
        case 0x33:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8019 * 4,
                       (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3]);
            break;
        case 0x34:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8018 * 4, data[0] << 8 | data[1]);
            break;
        case 0x35:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x801B * 4, data[0] << 8 | data[1]);
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x801A * 4,
                       (data[2] << 24) | (data[3] << 16) | (data[4] << 8) | data[5]);
            break;
        case 0x36:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x801C * 4,
                       (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3]);
            break;
    }
}

void load_and_apply_config(void) {
    memset(&g_config, 0, sizeof(ConfigFile));

    if (access(CONFIG_FILE, F_OK) == 0) {
        FILE *fp = fopen(CONFIG_FILE, "rb");
        if (fp) {
            fread(&g_config, sizeof(ConfigFile), 1, fp);
            fclose(fp);
            printf("[CONFIG] Loading saved config...\n");

            apply_config_entry(&g_config.entry_20);
            apply_config_entry(&g_config.entry_21);
            apply_config_entry(&g_config.entry_22);
            apply_config_entry(&g_config.entry_23);
            apply_config_entry(&g_config.entry_24);
            apply_config_entry(&g_config.entry_25);
            apply_config_entry(&g_config.entry_26);
            apply_config_entry(&g_config.entry_30);
            apply_config_entry(&g_config.entry_31);
            apply_config_entry(&g_config.entry_32);
            apply_config_entry(&g_config.entry_33);
            apply_config_entry(&g_config.entry_34);
            apply_config_entry(&g_config.entry_35);
            apply_config_entry(&g_config.entry_36);

            if (g_config.entry_0C.valid) {
                hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8002 * 4, 1);
                printf("[CONFIG] Applied ARP_MAC_ON\n");
            } else if (g_config.entry_0D.valid) {
                hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8002 * 4, 0);
                printf("[CONFIG] Applied ARP_MAC_OFF\n");
            }

            printf("[CONFIG] Config loaded successfully\n");
        }
    } else {
        printf("[CONFIG] No config file found, using defaults\n");
    }
}
