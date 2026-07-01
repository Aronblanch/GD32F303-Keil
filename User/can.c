#include "can.h"

#include <stddef.h>
#include <stdio.h>
#include "gd32f30x_gpio.h"
#include "gd32f30x_misc.h"
#include "gd32f30x_rcu.h"

#define CAN0_FILTER_LOW_STANDARD_DATA 0x0000U
#define CAN0_FILTER_MASK_LOW_STRICT 0x0006U

volatile can0_runtime_t g_can0_runtime = {0};

static uint8_t can0_payload_checksum(const uint8_t *data, uint8_t len)
{
    uint8_t checksum = 0U;
    uint8_t index;

    for (index = 0U; index < len; index++)
    {
        checksum ^= data[index];
    }

    return checksum;
}

void can0_fill_test_payload(uint32_t sequence, uint8_t *data)
{
    data[0] = (uint8_t)(sequence >> 24);
    data[1] = (uint8_t)(sequence >> 16);
    data[2] = (uint8_t)(sequence >> 8);
    data[3] = (uint8_t)(sequence);
    data[4] = 0xA5U;
    data[5] = 0x5AU;
    data[6] = (uint8_t)(sequence ^ 0x3CU);
    data[7] = can0_payload_checksum(data, CAN0_TEST_DLC - 1U);
}

void can0_print_payload(const uint8_t *data, uint8_t len)
{
    uint8_t index;

    for (index = 0U; index < len; index++)
    {
        printf("%02X", data[index]);
        if ((index + 1U) < len)
        {
            printf(" ");
        }
    }
}

uint8_t can0_verify_received(const can0_frame_t *rx_frame, const uint8_t *expected_payload)
{
    uint8_t checksum_ok = 0U;
    uint8_t payload_ok = 0U;
    uint8_t index;

    if (NULL == rx_frame || NULL == expected_payload)
    {
        return 0U;
    }

    checksum_ok = (can0_payload_checksum(rx_frame->data, CAN0_TEST_DLC - 1U) == rx_frame->data[CAN0_TEST_DLC - 1U]);
    payload_ok = (rx_frame->len == CAN0_TEST_DLC);

    if (payload_ok)
    {
        for (index = 0U; index < CAN0_TEST_DLC; index++)
        {
            if (rx_frame->data[index] != expected_payload[index])
            {
                payload_ok = 0U;
                break;
            }
        }
    }

    return (checksum_ok && payload_ok) ? 1U : 0U;
}

static void can0_gpio_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_AF);

    gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_11);
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_12);
}

static void can0_filter_config(void)
{
    can_filter_parameter_struct filter_parameter;

    can_struct_para_init(CAN_FILTER_STRUCT, &filter_parameter);
    filter_parameter.filter_number = 0U;
    filter_parameter.filter_mode = CAN_FILTERMODE_MASK;
    filter_parameter.filter_bits = CAN_FILTERBITS_32BIT;
    filter_parameter.filter_fifo_number = CAN_FIFO0;
    filter_parameter.filter_list_high = (uint16_t)(CAN0_TEST_STD_ID << 5);
    filter_parameter.filter_list_low = CAN0_FILTER_LOW_STANDARD_DATA;
    filter_parameter.filter_mask_high = (uint16_t)(CAN_SFID_MASK << 5);
    filter_parameter.filter_mask_low = CAN0_FILTER_MASK_LOW_STRICT;
    filter_parameter.filter_enable = ENABLE;
    can_filter_init(&filter_parameter);
}

int can0_init(void)
{
    can_parameter_struct can_parameter;

    g_can0_runtime.rx_pending = 0U;
    g_can0_runtime.last_rx_len = 0U;
    g_can0_runtime.last_rx_filter_index = 0U;
    g_can0_runtime.last_rx_id = 0U;
    g_can0_runtime.tx_ok_count = 0U;
    g_can0_runtime.tx_fail_count = 0U;
    g_can0_runtime.rx_count = 0U;
    g_can0_runtime.rx_overrun_count = 0U;
    g_can0_runtime.error_count = 0U;
    g_can0_runtime.init_failed = 0U;

    rcu_periph_clock_enable(RCU_CAN0);
    can0_gpio_init();

    can_deinit(CAN0);
    can_struct_para_init(CAN_INIT_STRUCT, &can_parameter);
    can_parameter.working_mode = CAN_SILENT_LOOPBACK_MODE;
    can_parameter.resync_jump_width = CAN_BT_SJW_1TQ;
    can_parameter.time_segment_1 = CAN_BT_BS1_12TQ;
    can_parameter.time_segment_2 = CAN_BT_BS2_2TQ;
    can_parameter.time_triggered = DISABLE;
    can_parameter.auto_bus_off_recovery = DISABLE;
    can_parameter.auto_wake_up = DISABLE;
    can_parameter.auto_retrans = ENABLE;
    can_parameter.rec_fifo_overwrite = DISABLE;
    can_parameter.trans_fifo_order = DISABLE;
    can_parameter.prescaler = 8U;

    if (SUCCESS != can_init(CAN0, &can_parameter))
    {
        g_can0_runtime.init_failed = 1U;
        return -1;
    }

    can0_filter_config();

    can_interrupt_enable(CAN0, CAN_INT_RFNE0);
    can_interrupt_enable(CAN0, CAN_INT_RFO0);
    can_interrupt_enable(CAN0, CAN_INT_ERR);

    nvic_irq_enable(USBD_LP_CAN0_RX0_IRQn, 1U, 1U);
    nvic_irq_enable(CAN0_EWMC_IRQn, 1U, 2U);

    return 0;
}

int can0_send_frame(const uint8_t *data, uint8_t len)
{
    can_trasnmit_message_struct tx_message;
    can_transmit_state_enum tx_state;
    uint8_t mailbox_number;
    uint32_t timeout;
    uint8_t index;

    if ((NULL == data) || (0U == len) || (len > CAN0_TEST_DLC))
    {
        g_can0_runtime.tx_fail_count++;
        return -1;
    }

    can_struct_para_init(CAN_TX_MESSAGE_STRUCT, &tx_message);
    tx_message.tx_sfid = CAN0_TEST_STD_ID;
    tx_message.tx_ff = CAN_FF_STANDARD;
    tx_message.tx_ft = CAN_FT_DATA;
    tx_message.tx_dlen = len;

    for (index = 0U; index < len; index++)
    {
        tx_message.tx_data[index] = data[index];
    }

    mailbox_number = can_message_transmit(CAN0, &tx_message);
    if (CAN_NOMAILBOX == mailbox_number)
    {
        g_can0_runtime.tx_fail_count++;
        return -1;
    }

    timeout = 0xFFFFU;
    do
    {
        tx_state = can_transmit_states(CAN0, mailbox_number);
        timeout--;
    } while ((CAN_TRANSMIT_PENDING == tx_state) && (0U != timeout));

    if (CAN_TRANSMIT_OK == tx_state)
    {
        g_can0_runtime.tx_ok_count++;
        return 0;
    }

    g_can0_runtime.tx_fail_count++;
    return -1;
}

int can0_fetch_last_rx(can0_frame_t *frame)
{
    uint8_t index;

    if ((NULL == frame) || (0U == g_can0_runtime.rx_pending))
    {
        return -1;
    }

    __disable_irq();
    frame->id = g_can0_runtime.last_rx_id;
    frame->len = g_can0_runtime.last_rx_len;
    frame->filter_index = g_can0_runtime.last_rx_filter_index;
    for (index = 0U; index < g_can0_runtime.last_rx_len; index++)
    {
        frame->data[index] = g_can0_runtime.last_rx_data[index];
    }
    g_can0_runtime.rx_pending = 0U;
    __enable_irq();

    return 0;
}

void can0_rx0_irq_handler(void)
{
    can_receive_message_struct rx_message;
    uint8_t index;

    while (0U != can_receive_message_length_get(CAN0, CAN_FIFO0))
    {
        can_struct_para_init(CAN_RX_MESSAGE_STRUCT, &rx_message);
        can_message_receive(CAN0, CAN_FIFO0, &rx_message);

        g_can0_runtime.last_rx_id = rx_message.rx_sfid;
        g_can0_runtime.last_rx_len = rx_message.rx_dlen;
        g_can0_runtime.last_rx_filter_index = rx_message.rx_fi;
        for (index = 0U; index < rx_message.rx_dlen; index++)
        {
            g_can0_runtime.last_rx_data[index] = rx_message.rx_data[index];
        }
        g_can0_runtime.rx_pending = 1U;
        g_can0_runtime.rx_count++;

        can_fifo_release(CAN0, CAN_FIFO0);
    }

    if (SET == can_interrupt_flag_get(CAN0, CAN_INT_FLAG_RFO0))
    {
        can_interrupt_flag_clear(CAN0, CAN_INT_FLAG_RFO0);
        g_can0_runtime.rx_overrun_count++;
    }
}

void can0_error_irq_handler(void)
{
    if (SET == can_interrupt_flag_get(CAN0, CAN_INT_FLAG_ERRIF))
    {
        can_interrupt_flag_clear(CAN0, CAN_INT_FLAG_ERRIF);
        g_can0_runtime.error_count++;
    }

    if (SET == can_interrupt_flag_get(CAN0, CAN_INT_FLAG_RFO0))
    {
        can_interrupt_flag_clear(CAN0, CAN_INT_FLAG_RFO0);
        g_can0_runtime.rx_overrun_count++;
    }
}
