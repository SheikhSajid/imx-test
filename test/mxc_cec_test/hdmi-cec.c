#include "hdmi-cec.h"
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <string.h>

/* MXC HDMI CEC ioctl definitions */
#define HDMICEC_IOC_MAGIC  'H'
#define HDMICEC_IOC_SETLOGICALADDR    _IOW(HDMICEC_IOC_MAGIC,  1, unsigned char)
#define HDMICEC_IOC_STARTDEVICE       _IO(HDMICEC_IOC_MAGIC,   2)
#define HDMICEC_IOC_STOPDEVICE        _IO(HDMICEC_IOC_MAGIC,   3)
#define HDMICEC_IOC_GETPHYADDR        _IOR(HDMICEC_IOC_MAGIC,  4, unsigned short)

/* MXC CEC message structure */
struct hdmi_cec_event {
    int event_type;
    int msg_len;
    unsigned char msg_data[16];
};

static int cec_fd = -1;
static int (*user_callback)(unsigned char, void*) = NULL;

int hdmi_cec_init(void) {
    printf("HDMI CEC: Initializing\n");
    return 0;
}

int hdmi_cec_deinit(void) {
    printf("HDMI CEC: Deinitializing\n");
    if (cec_fd >= 0) {
        close(cec_fd);
        cec_fd = -1;
    }
    return 0;
}

int hdmi_cec_open(hdmi_cec_device_type_t device_type, int (*callback)(unsigned char, void*)) {
    printf("HDMI CEC: Opening device type %d\n", device_type);

    /* Try to open MXC HDMI CEC device */
    cec_fd = open("/dev/mxc_hdmi_cec", O_RDWR);

    if (cec_fd < 0) {
        perror("HDMI CEC: Failed to open /dev/mxc_hdmi_cec");
        printf("HDMI CEC: No CEC device found, using stub mode\n");
    } else {
        printf("HDMI CEC: MXC HDMI CEC device opened successfully (fd=%d)\n", cec_fd);

        /* Try to set logical address for playback device */
        unsigned char logical_addr = 4; /* Playback device */
        if (ioctl(cec_fd, HDMICEC_IOC_SETLOGICALADDR, &logical_addr) < 0) {
            printf("HDMI CEC: Could not set logical address (may be using default)\n");
        } else {
            printf("HDMI CEC: Logical address set to %d\n", logical_addr);
        }

        /* Start the CEC device */
        if (ioctl(cec_fd, HDMICEC_IOC_STARTDEVICE) < 0) {
            perror("HDMI CEC: Failed to start device");
        } else {
            printf("HDMI CEC: Device started successfully\n");
        }
    }

    user_callback = callback;

    /* Simulate device ready */
    if (user_callback) {
        user_callback(HDMI_CEC_DEVICE_READY, NULL);
    }

    return 0;
}

int hdmi_cec_close(hdmi_cec_device_type_t device_type) {
    printf("HDMI CEC: Closing device type %d\n", device_type);
    if (cec_fd >= 0) {
        /* Stop the CEC device */
        if (ioctl(cec_fd, HDMICEC_IOC_STOPDEVICE) < 0) {
            perror("HDMI CEC: Failed to stop device");
        } else {
            printf("HDMI CEC: Device stopped successfully\n");
        }
        close(cec_fd);
        cec_fd = -1;
    }
    return 0;
}

int hdmi_cec_send_message(uint8_t initiator, uint8_t opcode, uint8_t length, uint8_t *data) {
    printf("HDMI CEC: Sending message - initiator: 0x%02x, opcode: 0x%02x, length: %d\n",
           initiator, opcode, length);

    if (cec_fd >= 0) {
        /* Proper CEC addressing - TV is logical address 0 */
        uint8_t tv_address = 0x0;
        uint8_t source_address = 0x4; /* Playback device */

        uint8_t raw_msg[16];
        int raw_len = 0;

        /* CEC message format: [src_dest][opcode][parameters...] */
        raw_msg[raw_len++] = (source_address << 4) | tv_address; /* 0x40 = playback to TV */
        raw_msg[raw_len++] = opcode;

        if (length > 0 && data) {
            for (int i = 0; i < length && raw_len < 16; i++) {
                raw_msg[raw_len++] = data[i];
            }
        }

        printf("HDMI CEC: Sending to TV (address 0x%x) from playback device (address 0x%x)\n",
               tv_address, source_address);
        printf("HDMI CEC: Message (%d bytes): [", raw_len);
        for (int i = 0; i < raw_len; i++) {
            printf("%02x%s", raw_msg[i], (i < raw_len-1) ? " " : "");
        }
        printf("]\n");

        ssize_t bytes_written = write(cec_fd, raw_msg, raw_len);
        if (bytes_written < 0) {
            perror("HDMI CEC: Failed to send message");
            return -1;
        } else {
            printf("HDMI CEC: Message sent successfully (%zd bytes)\n", bytes_written);
        }

        /* Wait a moment and try to read any response */
        usleep(100000); /* 100ms delay for CEC response */

        uint8_t response[16];
        ssize_t bytes_read = read(cec_fd, response, sizeof(response));
        if (bytes_read > 0) {
            printf("HDMI CEC: Received response (%zd bytes): [", bytes_read);
            for (int i = 0; i < bytes_read; i++) {
                printf("%02x%s", response[i], (i < bytes_read-1) ? " " : "");
            }
            printf("]\n");
        } else if (bytes_read == 0) {
            printf("HDMI CEC: No response received\n");
        } else {
            printf("HDMI CEC: Error reading response\n");
        }

        /* Additional delay for command execution */
        usleep(500000); /* 500ms delay for TV to process command */

    } else {
        printf("HDMI CEC: No CEC device available, message simulated\n");
    }

    return 0;
}