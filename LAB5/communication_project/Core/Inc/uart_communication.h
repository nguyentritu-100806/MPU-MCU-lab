#ifndef INC_UART_COMMUNICATION_H_
#define INC_UART_COMMUNICATION_H_

#define ACK_TIMEOUT_MS 3000
#define TX_BUFFER_SIZE 30

void uart_communication_init(void);
void uart_communication_fsm(void);

#endif