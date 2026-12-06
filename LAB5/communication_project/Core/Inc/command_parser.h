#ifndef INC_COMMAND_PARSER_H_
#define INC_COMMAND_PARSER_H_

#include <stdint.h>

#define MAX_COMMAND_SIZE 10

typedef enum
{
    CMD_NONE = 0, // Không có lệnh nào được gửi tới
    CMD_RST, // Yêu cầu gửi lệnh ADC
    CMD_OK // Ok đã gửi data
} CommandType;

extern uint8_t command_flag; // = 0 chua co lenh moi = 1 da nhan lệnh
extern CommandType command_data;

void command_parser_init(void);

void command_parser_fsm(void);

#endif