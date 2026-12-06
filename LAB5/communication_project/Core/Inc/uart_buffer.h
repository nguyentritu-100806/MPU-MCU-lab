#ifndef INC_UART_BUFFER_H_
#define INC_UART_BUFFER_H_

#include <stdint.h>

#define MAX_BUFFER_SIZE 30

void uart_buffer_init(void);
// Day mot byte vao dau
void uart_buffer_push(uint8_t data);
// Lay 1 byte o cuoi
uint8_t uart_buffer_pop(uint8_t *data);
// Kiem tra so byte buffer chua doc
uint8_t uart_buffer_available(void);

#endif