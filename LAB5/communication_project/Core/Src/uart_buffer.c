#include "uart_buffer.h"

// Chi duoc truy cap qua ham api
static uint8_t buffer[MAX_BUFFER_SIZE];

uint8_t head = 0;
uint8_t tail = 0;

void uart_buffer_init(void) {
    head = 0;
    tail = 0;
}

void uart_buffer_push(uint8_t data) {
    uint8_t next_head;

    next_head = (head + 1) % MAX_BUFFER_SIZE;

    if (next_head != tail) {
        buffer[head] = data;
        head = next_head;
    }
}

uint8_t uart_buffer_pop(uint8_t *data) {
    if (head == tail) {
        return 0;
    }

    *data = buffer[tail];
    tail = (tail + 1) % MAX_BUFFER_SIZE;

    return 1;
}

uint8_t uart_buffer_available(void)
{
    return (head + MAX_BUFFER_SIZE - tail)
            % MAX_BUFFER_SIZE;
}