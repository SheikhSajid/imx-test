#ifndef HDMI_CEC_H
#define HDMI_CEC_H

#include <stdint.h>

/* HDMI CEC Device Types */
typedef enum {
    Playback_Device = 4
} hdmi_cec_device_type_t;

/* HDMI CEC Event Types */
#define HDMI_CEC_DEVICE_READY      1
#define HDMI_CEC_RECEIVE_MESSAGE   2

/* HDMI CEC Message Structure */
typedef struct {
    uint8_t initiator;
    uint8_t destination;
    uint8_t opcode;
    uint8_t length;
    uint8_t operand[16];  /* CEC message operands/data */
} hdmi_cec_message;

/* Function prototypes */
int hdmi_cec_init(void);
int hdmi_cec_deinit(void);
int hdmi_cec_open(hdmi_cec_device_type_t device_type, int (*callback)(unsigned char, void*));
int hdmi_cec_close(hdmi_cec_device_type_t device_type);
int hdmi_cec_send_message(uint8_t initiator, uint8_t opcode, uint8_t length, uint8_t *data);

#endif /* HDMI_CEC_H */