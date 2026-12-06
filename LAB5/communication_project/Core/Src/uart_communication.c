#include "uart_communication.h"
#include "command_parser.h"
#include "software_timer.h"
#include "sensor.h"
#include "main.h"

#include <stdio.h>

extern UART_HandleTypeDef huart2;

typedef enum
{
    IDLE = 0,
    SEND_DATA,
    WAIT_ACK
} CommunicationState;

static CommunicationState state = IDLE;

static uint32_t ADC_value = 0;
static char tx_buffer[TX_BUFFER_SIZE];
static uint16_t tx_length = 0;

void uart_communication_init(void)
{
    state = IDLE;
    ADC_value = 0;
    tx_length = 0;
    stopTimer();
}

static void create_packet(void)
{
    ADC_value = sensor_read();

    tx_length = snprintf(
        tx_buffer,
        TX_BUFFER_SIZE,
        "!ADC=%lu#\r\n",
        (unsigned long)ADC_value
    );
}

static HAL_StatusTypeDef send_packet(void)
{
    return HAL_UART_Transmit(
        &huart2,
        (uint8_t *)tx_buffer,
        tx_length,
        100
    );
}

void uart_communication_fsm(void)
{
    switch (state)
    {
        case IDLE:
            if (command_flag == 1) {
                HAL_UART_Transmit(&huart2, (uint8_t *)"\r\n", 2, 100);
                if (command_data == CMD_RST) {
                    state = SEND_DATA;
                }
                command_flag = 0;
                command_data = CMD_NONE;
            }
            break;

        case SEND_DATA:
            create_packet();

            if (send_packet() == HAL_OK) {
                setTimer(ACK_TIMEOUT_MS);
                state = WAIT_ACK;
            } else {
                state = IDLE;
            }
            break;

        case WAIT_ACK:
            if (command_flag == 1) {
                HAL_UART_Transmit(&huart2, (uint8_t *)"\r\n", 2, 100);
                if (command_data == CMD_OK) {
                    stopTimer();
                    state = IDLE;
                }
                command_flag = 0;
                command_data = CMD_NONE;
            }
            if (state == WAIT_ACK && timer_flag == 1)
            {
                send_packet();
                setTimer(ACK_TIMEOUT_MS);
            }
            break;

        default:

            stopTimer();

            state = IDLE;

            break;
    }
}
