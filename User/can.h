#ifndef __CAN_H
#define __CAN_H

#include <stdint.h>
#include "gd32f30x_can.h"

#define CAN0_TEST_STD_ID 0x123U
#define CAN0_TEST_DLC 8U
#define CAN0_TEST_BITRATE 500000UL

typedef struct
{
    uint32_t id;
    uint8_t len;
    uint8_t filter_index;
    uint8_t data[8];
} can0_frame_t;

typedef struct
{
    volatile uint8_t rx_pending;
    volatile uint8_t last_rx_len;
    volatile uint8_t last_rx_filter_index;
    volatile uint8_t last_rx_data[8];
    volatile uint32_t last_rx_id;
    volatile uint32_t tx_ok_count;
    volatile uint32_t tx_fail_count;
    volatile uint32_t rx_count;
    volatile uint32_t rx_overrun_count;
    volatile uint32_t error_count;
    volatile uint32_t init_failed;
} can0_runtime_t;

extern volatile can0_runtime_t g_can0_runtime;

int can0_init(void);
int can0_send_frame(const uint8_t *data, uint8_t len);
int can0_fetch_last_rx(can0_frame_t *frame);
void can0_rx0_irq_handler(void);
void can0_error_irq_handler(void);

/* Test payload generation and verification */
void can0_fill_test_payload(uint32_t sequence, uint8_t *data);
uint8_t can0_verify_received(const can0_frame_t *rx_frame, const uint8_t *expected_payload);
void can0_print_payload(const uint8_t *data, uint8_t len);

#endif
