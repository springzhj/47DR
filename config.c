#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include "config.h"
#include "control.h"
#include "hw_access.h"

#define CONFIG_FILE "/home/xilinx/app_config.bin"
uint16_t Buffer_16;
uint32_t Buffer_32;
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
    char echo_buffer[64];
    uint8_t cmd = entry->cmd_type;
    uint8_t *data = entry->data;
    int len = sizeof(entry->data);
    printf("[CONFIG] Applying config for cmd 0x%02X, data: ", cmd);
    for (int i = 0; i < len; i++) {
        printf("%02X ", data[i]);
    }
    printf("\n");
    switch (cmd) {
        // case ARP_MAC_OFF:
        //     hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x801D * 4, 1);
        //     printf("\r\nARP MAC is not being used!");
		// 	sprintf(echo_buffer, "\r\nARP MAC is not being used!\r\n");
		// 	network_send(0, echo_buffer, strlen(echo_buffer));
        //     break;
        // case ARP_MAC_ON:
        //     hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x801D * 4, 0);
        //     printf("\r\nARP MAC is being used!");
        //     sprintf(echo_buffer, "\r\nARP MAC is being used!\r\n");
        //     network_send(0, echo_buffer, strlen(echo_buffer));
        //     break;
        case ETHERNET_LOCAL_IP_0:
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8005 * 4,
                       (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3]);
            printf("QSFP 1 local IP:   %d.%d.%d.%d\r\n", data[0], data[1], data[2], data[3]);
            sprintf(echo_buffer, "QSFP 1 local IP:   %d.%d.%d.%d\r\n", data[0], data[1], data[2], data[3]);
            network_send(0, echo_buffer, strlen(echo_buffer));                        
            break;
        case ETHERNET_LOCAL_PORT_0:
            Buffer_16  = data[0] << 8 | data[1];
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8004 * 4, Buffer_16);
            printf("QSFP 1 local PORT: %04d\r\n", Buffer_16);
            sprintf(echo_buffer, "QSFP 1 local PORT: %04d\r\n", Buffer_16);
            network_send(0, echo_buffer, strlen(echo_buffer));        
            break;
        case ETHERNET_LOCAL_MAC_0:
            Buffer_16  = data[0] << 8 | data[1];
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8007 * 4, Buffer_16);
            Buffer_32  = (data[2] << 24) | (data[3] << 16) | (data[4] << 8) | data[5];
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8006 * 4, Buffer_32);
            printf("QSFP 1 local MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", data[0], data[1], data[2], data[3], data[4], data[5]);
            sprintf(echo_buffer, "QSFP 1 local MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", data[0], data[1], data[2], data[3], data[4], data[5]);
            network_send(0, echo_buffer, strlen(echo_buffer));
            break;
        case ETHERNET_DEST_IP_0:
            Buffer_32  = (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8009 * 4, Buffer_32);
            printf("QSFP 1 dest IP:    %d.%d.%d.%d\r\n", data[0], data[1], data[2], data[3]);
            sprintf(echo_buffer, "QSFP 1 dest IP:    %d.%d.%d.%d\r\n", data[0], data[1], data[2], data[3]);
            network_send(0, echo_buffer, strlen(echo_buffer));
            break;
        case ETHERNET_DEST_PORT_0:
            Buffer_16  = data[0] << 8 | data[1];
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8008 * 4, Buffer_16);
            printf("QSFP 1 dest PORT:  %04d\r\n", Buffer_16);
            sprintf(echo_buffer, "QSFP 1 dest PORT:  %04d\r\n", Buffer_16);
            network_send(0, echo_buffer, strlen(echo_buffer));
            break;
        // case ETHERNET_DEST_MAC_0:
        //     Buffer_16  = data[0] << 8 | data[1];
        //     hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x800B * 4, Buffer_16);
        //     Buffer_32  = (data[2] << 24) | (data[3] << 16) | (data[4] << 8) | data[5];
        //     hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x800A * 4, Buffer_32);
        //     printf("QSFP 1 dest MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", data[0], data[1], data[2], data[3], data[4], data[5]);
        //     sprintf(echo_buffer, "QSFP 1 dest MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", data[0], data[1], data[2], data[3], data[4], data[5]);
        //     network_send(0, echo_buffer, strlen(echo_buffer));
        //     break;
        case ETHERNET_GATEWAY_IP_0:
            Buffer_32  = (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x800C * 4, Buffer_32);
            printf("QSFP 1 gateway IP: %d.%d.%d.%d\r\n", data[0], data[1], data[2], data[3]);
            sprintf(echo_buffer, "QSFP 1 gateway IP: %d.%d.%d.%d\r\n", data[0], data[1], data[2], data[3]);
            network_send(0, echo_buffer, strlen(echo_buffer));
            break;
        case ETHERNET_LOCAL_IP_1:
            Buffer_32  = (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8015 * 4, Buffer_32);
            printf("QSFP 2 local IP:   %d.%d.%d.%d\r\n", data[0], data[1], data[2], data[3]);
            sprintf(echo_buffer, "QSFP 2 local IP:   %d.%d.%d.%d\r\n", data[0], data[1], data[2], data[3]);
            network_send(0, echo_buffer, strlen(echo_buffer));
            break;
        case ETHERNET_LOCAL_PORT_1:
            Buffer_16  = data[0] << 8 | data[1];
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8014 * 4, Buffer_16);
            printf("QSFP 2 local PORT: %04d\r\n", Buffer_16);
            sprintf(echo_buffer, "QSFP 2 local PORT: %04d\r\n", Buffer_16);
            network_send(0, echo_buffer, strlen(echo_buffer));
            break;
        case ETHERNET_LOCAL_MAC_1:
            Buffer_16  = data[0] << 8 | data[1];
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8017 * 4, Buffer_16);
            Buffer_32  = (data[2] << 24) | (data[3] << 16) | (data[4] << 8) | data[5];
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8016 * 4, Buffer_32);
            printf("QSFP 2 local MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", data[0], data[1], data[2], data[3], data[4], data[5]);
            sprintf(echo_buffer, "QSFP 2 local MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", data[0], data[1], data[2], data[3], data[4], data[5]);
            network_send(0, echo_buffer, strlen(echo_buffer));
            break;
        case ETHERNET_DEST_IP_1:
            Buffer_32  = (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8019 * 4, Buffer_32);
            printf("QSFP 2 dest IP:    %d.%d.%d.%d\r\n", data[0], data[1], data[2], data[3]);
            sprintf(echo_buffer, "QSFP 2 dest IP:    %d.%d.%d.%d\r\n", data[0], data[1], data[2], data[3]);
            network_send(0, echo_buffer, strlen(echo_buffer));
            break;
        case ETHERNET_DEST_PORT_1:
            Buffer_16  = data[0] << 8 | data[1];
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8018 * 4, Buffer_16);
            printf("QSFP 2 dest PORT:  %04d\r\n", Buffer_16);
            sprintf(echo_buffer, "QSFP 2 dest PORT:  %04d\r\n", Buffer_16);
            network_send(0, echo_buffer, strlen(echo_buffer));
            break;
        // case ETHERNET_DEST_MAC_1:
        //     Buffer_16  = data[0] << 8 | data[1];
        //     hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x801B * 4, Buffer_16);
        //     Buffer_32  = (data[2] << 24) | (data[3] << 16) | (data[4] << 8) | data[5];
        //     hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x801A * 4, Buffer_32);
        //     printf("QSFP 2 dest MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", data[0], data[1], data[2], data[3], data[4], data[5]);
        //     sprintf(echo_buffer, "QSFP 2 dest MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", data[0], data[1], data[2], data[3], data[4], data[5]);
        //     network_send(0, echo_buffer, strlen(echo_buffer));
        //     break;
        case ETHERNET_GATEWAY_IP_1:
            Buffer_32  = (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
            hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x801C * 4, Buffer_32);
            printf("QSFP 2 gateway IP: %d.%d.%d.%d\r\n", data[0], data[1], data[2], data[3]);
            sprintf(echo_buffer, "QSFP 2 gateway IP: %d.%d.%d.%d\r\n", data[0], data[1], data[2], data[3]);
            network_send(0, echo_buffer, strlen(echo_buffer));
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
            apply_config_entry(&g_config.entry_0C);
            apply_config_entry(&g_config.entry_0D);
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

            printf("[CONFIG] Config loaded successfully\n");
        }
    } else {
        printf("[CONFIG] No config file found, creating default config...\n");
        
        // 设置默认配置，与init_47DR_PLL.c中的默认值一致
        char send_buffer[256];
        // ARP_MAC_OFF (0x801D = 0)
        g_config.entry_0D.valid = 1;
        g_config.entry_0D.cmd_type = 0x0D;

        // ETHERNET_LOCAL_IP_0 (192.168.10.100 = 0xC0A80A64)
        g_config.entry_20.valid = 1;
        g_config.entry_20.cmd_type = 0x20;
        g_config.entry_20.data[0] = 0xC0;
        g_config.entry_20.data[1] = 0xA8;
        g_config.entry_20.data[2] = 0x0A;
        g_config.entry_20.data[3] = 0x64;
        sprintf(send_buffer, "QSFP 1 local IP:   192.168.10.100\n");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));       
        // ETHERNET_LOCAL_PORT_0 (1001)
        g_config.entry_21.valid = 1;
        g_config.entry_21.cmd_type = 0x21;
        g_config.entry_21.data[0] = 0x10;
        g_config.entry_21.data[1] = 0x01;
        sprintf(send_buffer, "QSFP 1 local PORT: 1001\n");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
        // ETHERNET_LOCAL_MAC_0 (02:10:11:D0:E0:30)
        g_config.entry_22.valid = 1;
        g_config.entry_22.cmd_type = 0x22;
        g_config.entry_22.data[0] = 0x02;
        g_config.entry_22.data[1] = 0x10;
        g_config.entry_22.data[2] = 0x11;
        g_config.entry_22.data[3] = 0xD0;
        g_config.entry_22.data[4] = 0xE0;
        g_config.entry_22.data[5] = 0x30;
        sprintf(send_buffer, "QSFP 1 local MAC:  02:10:11:D0:E0:30\n");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
        // ETHERNET_DEST_IP_0 (192.168.10.10 = 0xC0A86464)
        g_config.entry_23.valid = 1;
        g_config.entry_23.cmd_type = 0x23;
        g_config.entry_23.data[0] = 0xC0;
        g_config.entry_23.data[1] = 0xA8;
        g_config.entry_23.data[2] = 0x64;
        g_config.entry_23.data[3] = 0x64;
        sprintf(send_buffer, "QSFP 1 dest IP:    192.168.10.10\n\r");
        printf("%s",send_buffer);
	    network_send(0, send_buffer, strlen(send_buffer));
        // ETHERNET_DEST_PORT_0 (8001)
        g_config.entry_24.valid = 1;
        g_config.entry_24.cmd_type = 0x24;
        g_config.entry_24.data[0] = 0x80;
        g_config.entry_24.data[1] = 0x01;
        sprintf(send_buffer, "QSFP 1 dest PORT: 8001\n\r");
        printf("%s",send_buffer);
	    network_send(0, send_buffer, strlen(send_buffer));
        // ETHERNET_GATEWAY_IP_0 (192.168.10.1 = 0xC0A86401)
        g_config.entry_26.valid = 1;
        g_config.entry_26.cmd_type = 0x26;
        g_config.entry_26.data[0] = 0xC0;
        g_config.entry_26.data[1] = 0xA8;
        g_config.entry_26.data[2] = 0x64;
        g_config.entry_26.data[3] = 0x01;
        sprintf(send_buffer, "QSFP 1 gateway IP: 192.168.10.1\n\r");
        printf("%s",send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
        // ETHERNET_LOCAL_IP_1 (192.168.10.10 = 0xC0A86464)
        g_config.entry_30.valid = 1;
        g_config.entry_30.cmd_type = 0x30;
        g_config.entry_30.data[0] = 0xC0;
        g_config.entry_30.data[1] = 0xA8;
        g_config.entry_30.data[2] = 0x64;
        g_config.entry_30.data[3] = 0x64;
        sprintf(send_buffer, "QSFP 2 local IP:   192.168.10.10\n\r");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
        // ETHERNET_LOCAL_PORT_1 (8001)
        g_config.entry_31.valid = 1;
        g_config.entry_31.cmd_type = 0x31;
        g_config.entry_31.data[0] = 0x80;
        g_config.entry_31.data[1] = 0x01;
        sprintf(send_buffer, "QSFP 2 local PORT: 8001\n\r");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
        // ETHERNET_LOCAL_MAC_1 (02:10:11:D0:E0:31)
        g_config.entry_32.valid = 1;
        g_config.entry_32.cmd_type = 0x32;
        g_config.entry_32.data[0] = 0x02;
        g_config.entry_32.data[1] = 0x10;
        g_config.entry_32.data[2] = 0x11;
        g_config.entry_32.data[3] = 0xD0;
        g_config.entry_32.data[4] = 0xE0;
        g_config.entry_32.data[5] = 0x31;
        sprintf(send_buffer, "QSFP 2 local MAC:  02:10:11:D0:E0:31\n\r");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
        // ETHERNET_DEST_IP_1 (192.168.10.100 = 0xC0A80A64)
        g_config.entry_33.valid = 1;
        g_config.entry_33.cmd_type = 0x33;
        g_config.entry_33.data[0] = 0xC0;
        g_config.entry_33.data[1] = 0xA8;
        g_config.entry_33.data[2] = 0x0A;
        g_config.entry_33.data[3] = 0x64;
        sprintf(send_buffer, "QSFP 2 dest IP:    192.168.10.100\n\r");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
        // ETHERNET_DEST_PORT_1 (1001)
        g_config.entry_34.valid = 1;
        g_config.entry_34.cmd_type = 0x34;
        g_config.entry_34.data[0] = 0x10;
        g_config.entry_34.data[1] = 0x01;
        sprintf(send_buffer, "QSFP 2 dest PORT:  1001\n\r");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
        // ETHERNET_GATEWAY_IP_1 (192.168.10.1 = 0xC0A80A01)
        g_config.entry_36.valid = 1;
        g_config.entry_36.cmd_type = 0x36;
        g_config.entry_36.data[0] = 0xC0;
        g_config.entry_36.data[1] = 0xA8;
        g_config.entry_36.data[2] = 0x0A;
        g_config.entry_36.data[3] = 0x01;
        sprintf(send_buffer, "QSFP 2 gateway IP: 192.168.10.1\n\n\r");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    
        // 保存默认配置到文件
        write_config_file();
        
        // 应用默认配置
        apply_config_entry(&g_config.entry_0D);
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
        
        
        printf("[CONFIG] Default config created and applied\n");
    }
}

void print_current_config(int client_idx) {
    char echo_buffer[64];
    
    printf("\r\n=== Current Configuration ===\r\n");
    sprintf(echo_buffer, "\r\n=== Current Configuration ===\r\n");
    network_send(client_idx, echo_buffer, strlen(echo_buffer));
    
    if (g_config.entry_0C.valid) {
        printf("\r\nARP MAC is being used!");
        sprintf(echo_buffer, "\r\nARP MAC is being used!\r\n");
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    } else if (g_config.entry_0D.valid) {
        printf("\r\nARP MAC is not being used!");
        sprintf(echo_buffer, "\r\nARP MAC is not being used!\r\n");
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_20.valid) {
        printf("QSFP 1 local IP:   %d.%d.%d.%d\r\n", g_config.entry_20.data[0], g_config.entry_20.data[1], g_config.entry_20.data[2], g_config.entry_20.data[3]);
        sprintf(echo_buffer, "QSFP 1 local IP:   %d.%d.%d.%d\r\n", g_config.entry_20.data[0], g_config.entry_20.data[1], g_config.entry_20.data[2], g_config.entry_20.data[3]);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_21.valid) {
        uint16_t port = (g_config.entry_21.data[0] << 8) | g_config.entry_21.data[1];
        printf("QSFP 1 local PORT: %04d\r\n", port);
        sprintf(echo_buffer, "QSFP 1 local PORT: %04d\r\n", port);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_22.valid) {
        printf("QSFP 1 local MAC:  %02X:%02X:%02X:%02X:%02X:%02X\r\n", 
               g_config.entry_22.data[0], g_config.entry_22.data[1], g_config.entry_22.data[2], 
               g_config.entry_22.data[3], g_config.entry_22.data[4], g_config.entry_22.data[5]);
        sprintf(echo_buffer, "QSFP 1 local MAC:  %02X:%02X:%02X:%02X:%02X:%02X\r\n", 
                g_config.entry_22.data[0], g_config.entry_22.data[1], g_config.entry_22.data[2], 
                g_config.entry_22.data[3], g_config.entry_22.data[4], g_config.entry_22.data[5]);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_23.valid) {
        printf("QSFP 1 dest IP:    %d.%d.%d.%d\r\n", g_config.entry_23.data[0], g_config.entry_23.data[1], g_config.entry_23.data[2], g_config.entry_23.data[3]);
        sprintf(echo_buffer, "QSFP 1 dest IP:    %d.%d.%d.%d\r\n", g_config.entry_23.data[0], g_config.entry_23.data[1], g_config.entry_23.data[2], g_config.entry_23.data[3]);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_24.valid) {
        uint16_t port = (g_config.entry_24.data[0] << 8) | g_config.entry_24.data[1];
        printf("QSFP 1 dest PORT:  %04d\r\n", port);
        sprintf(echo_buffer, "QSFP 1 dest PORT:  %04d\r\n", port);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_25.valid) {
        printf("QSFP 1 dest MAC:  %02X:%02X:%02X:%02X:%02X:%02X\r\n", 
               g_config.entry_25.data[0], g_config.entry_25.data[1], g_config.entry_25.data[2], 
               g_config.entry_25.data[3], g_config.entry_25.data[4], g_config.entry_25.data[5]);
        sprintf(echo_buffer, "QSFP 1 dest MAC:  %02X:%02X:%02X:%02X:%02X:%02X\r\n", 
                g_config.entry_25.data[0], g_config.entry_25.data[1], g_config.entry_25.data[2], 
                g_config.entry_25.data[3], g_config.entry_25.data[4], g_config.entry_25.data[5]);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_26.valid) {
        printf("QSFP 1 gateway IP: %d.%d.%d.%d\r\n", g_config.entry_26.data[0], g_config.entry_26.data[1], g_config.entry_26.data[2], g_config.entry_26.data[3]);
        sprintf(echo_buffer, "QSFP 1 gateway IP: %d.%d.%d.%d\r\n", g_config.entry_26.data[0], g_config.entry_26.data[1], g_config.entry_26.data[2], g_config.entry_26.data[3]);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_30.valid) {
        printf("QSFP 2 local IP:   %d.%d.%d.%d\r\n", g_config.entry_30.data[0], g_config.entry_30.data[1], g_config.entry_30.data[2], g_config.entry_30.data[3]);
        sprintf(echo_buffer, "QSFP 2 local IP:   %d.%d.%d.%d\r\n", g_config.entry_30.data[0], g_config.entry_30.data[1], g_config.entry_30.data[2], g_config.entry_30.data[3]);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_31.valid) {
        uint16_t port = (g_config.entry_31.data[0] << 8) | g_config.entry_31.data[1];
        printf("QSFP 2 local PORT: %04d\r\n", port);
        sprintf(echo_buffer, "QSFP 2 local PORT: %04d\r\n", port);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_32.valid) {
        printf("QSFP 2 local MAC:  %02X:%02X:%02X:%02X:%02X:%02X\r\n", 
               g_config.entry_32.data[0], g_config.entry_32.data[1], g_config.entry_32.data[2], 
               g_config.entry_32.data[3], g_config.entry_32.data[4], g_config.entry_32.data[5]);
        sprintf(echo_buffer, "QSFP 2 local MAC:  %02X:%02X:%02X:%02X:%02X:%02X\r\n", 
                g_config.entry_32.data[0], g_config.entry_32.data[1], g_config.entry_32.data[2], 
                g_config.entry_32.data[3], g_config.entry_32.data[4], g_config.entry_32.data[5]);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_33.valid) {
        printf("QSFP 2 dest IP:    %d.%d.%d.%d\r\n", g_config.entry_33.data[0], g_config.entry_33.data[1], g_config.entry_33.data[2], g_config.entry_33.data[3]);
        sprintf(echo_buffer, "QSFP 2 dest IP:    %d.%d.%d.%d\r\n", g_config.entry_33.data[0], g_config.entry_33.data[1], g_config.entry_33.data[2], g_config.entry_33.data[3]);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_34.valid) {
        uint16_t port = (g_config.entry_34.data[0] << 8) | g_config.entry_34.data[1];
        printf("QSFP 2 dest PORT:  %04d\r\n", port);
        sprintf(echo_buffer, "QSFP 2 dest PORT:  %04d\r\n", port);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_35.valid) {
        printf("QSFP 2 dest MAC:  %02X:%02X:%02X:%02X:%02X:%02X\r\n", 
               g_config.entry_35.data[0], g_config.entry_35.data[1], g_config.entry_35.data[2], 
               g_config.entry_35.data[3], g_config.entry_35.data[4], g_config.entry_35.data[5]);
        sprintf(echo_buffer, "QSFP 2 dest MAC:  %02X:%02X:%02X:%02X:%02X:%02X\r\n", 
                g_config.entry_35.data[0], g_config.entry_35.data[1], g_config.entry_35.data[2], 
                g_config.entry_35.data[3], g_config.entry_35.data[4], g_config.entry_35.data[5]);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    if (g_config.entry_36.valid) {
        printf("QSFP 2 gateway IP: %d.%d.%d.%d\r\n", g_config.entry_36.data[0], g_config.entry_36.data[1], g_config.entry_36.data[2], g_config.entry_36.data[3]);
        sprintf(echo_buffer, "QSFP 2 gateway IP: %d.%d.%d.%d\r\n", g_config.entry_36.data[0], g_config.entry_36.data[1], g_config.entry_36.data[2], g_config.entry_36.data[3]);
        network_send(client_idx, echo_buffer, strlen(echo_buffer));
    }
    
    printf("=== End of Configuration ===\r\n");
    sprintf(echo_buffer, "=== End of Configuration ===\r\n");
    network_send(client_idx, echo_buffer, strlen(echo_buffer));
}
