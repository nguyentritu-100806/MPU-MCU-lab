#include "command_parser.h"
#include "uart_buffer.h"
#include <string.h>

typedef enum
{
    WAIT_START,
    RECEIVE_DATA
} ParserState;

static ParserState state = WAIT_START;
static char command_buffer[MAX_COMMAND_SIZE];
static uint8_t command_index = 0;

uint8_t command_flag = 0;

CommandType command_data = CMD_NONE;

void command_parser_init(void)
{
    state = WAIT_START;
    command_index = 0;
    command_flag = 0;
    command_data = CMD_NONE;
}

void command_parser_fsm(void) {
    uint8_t data;

    if (command_flag == 1) {
        return;
    }

    if (!uart_buffer_pop(&data))
    {
        return;
    }

    switch (state)
    {
        case WAIT_START:
            if (data == '!') {
                command_index = 0;
                
                state = RECEIVE_DATA;
            }
            break;

        case RECEIVE_DATA:
            if (data == '!'){
                command_index = 0;
            } else if (data == '#') {
                // Neu ket thuc thi check xem lenh thuoc rst hay ok
                command_buffer[command_index] = '\0';

                if (strcmp(command_buffer, "RST") == 0) {
                    command_data = CMD_RST;
                    command_flag = 1;
                }
                else if (strcmp(command_buffer, "OK") == 0) {
                    command_data = CMD_OK;
                    command_flag = 1;
                }

                command_index = 0;
                state = WAIT_START;
            } else {
                if (command_index < MAX_COMMAND_SIZE - 1) {
                    command_buffer[command_index++] = data;
                } else {
                    command_index = 0;
                    state = WAIT_START;
                }
            }
            break;

        default:

            state = WAIT_START;
            command_index = 0;
            break;
    }
}
