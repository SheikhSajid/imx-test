/*
 * HDMI CEC Wake/Power-On Test Program
 * Sends CEC commands to wake up/power on the TV screen
 */

#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>

#include "hdmi-cec.h"
#include "../../include/soc_check.h"
#include "../../include/test_utils.h"

static int ready_flag = 0;

int my_hdmi_cec_callback(unsigned char event_type, void *parg)
{
    hdmi_cec_message *msg;
    if(HDMI_CEC_DEVICE_READY == event_type) {
        ready_flag = 1;
        printf("CEC device ready!\n");
    } else if(HDMI_CEC_RECEIVE_MESSAGE == event_type) {
        msg = (hdmi_cec_message *)parg;
        printf("Received CEC message - opcode: 0x%02x\n", msg->opcode);

        if(0x90 == msg->opcode) {
            printf("  Received Report Power Status!\n");
            if(msg->operand[0] == 0x00)
                printf("  TV Power Status: ON\n");
            else if(msg->operand[0] == 0x01)
                printf("  TV Power Status: STANDBY\n");
            else if(msg->operand[0] == 0x02)
                printf("  TV Power Status: IN TRANSITION TO ON\n");
            else if(msg->operand[0] == 0x03)
                printf("  TV Power Status: IN TRANSITION TO STANDBY\n");
            else
                printf("  TV Power Status: UNKNOWN (0x%02x)\n", msg->operand[0]);
        }
    }
    return 0;
}

int main(int argc, char *argv[])
{
    int ret;
    char *soc_list[] = {"i.MX6Q", "i.MX6QP", "i.MX6DL", " "};

    ret = soc_version_check(soc_list);
    if (ret == 0) {
        printf("mxc_cec_wake.out not supported on current soc\n");
        print_result(argv);
        return 0;
    }

    print_name(argv);

    printf("=== HDMI CEC TV Wake/Power-On Test ===\n");

    hdmi_cec_init();
    hdmi_cec_open(Playback_Device, my_hdmi_cec_callback);

    while(0 == ready_flag) {
        sleep(1);
        printf("Waiting for CEC device ready...\n");
    }

    printf("\n--- Checking current TV power status ---\n");
    hdmi_cec_send_message(0, 0x8F, 0, NULL); /* Give Power Status */
    sleep(2);

    printf("\n--- Sending Image View On command ---\n");
    hdmi_cec_send_message(0, 0x04, 0, NULL); /* Image View On */
    sleep(2);

    printf("\n--- Sending Active Source command ---\n");
    /* Active Source requires physical address parameters */
    uint8_t phys_addr[2] = {0x10, 0x00}; /* Physical address 1.0.0.0 */
    hdmi_cec_send_message(0, 0x82, 2, phys_addr); /* Active Source */
    sleep(2);

    printf("\n--- Sending Text View On command ---\n");
    hdmi_cec_send_message(0, 0x0D, 0, NULL); /* Text View On */
    sleep(2);

    printf("\n--- Alternative: One Touch Play sequence ---\n");
    /* One Touch Play is a sequence of Active Source + Image View On */
    printf("Sending Active Source again...\n");
    hdmi_cec_send_message(0, 0x82, 2, phys_addr); /* Active Source */
    sleep(1);

    printf("Sending Image View On again...\n");
    hdmi_cec_send_message(0, 0x04, 0, NULL); /* Image View On */
    sleep(2);

    printf("\n--- Final power status check ---\n");
    hdmi_cec_send_message(0, 0x8F, 0, NULL); /* Give Power Status */
    sleep(2);

    printf("\n=== Wake commands completed ===\n");

    hdmi_cec_close(Playback_Device);
    hdmi_cec_deinit();
    print_result(argv);
    return 0;
}