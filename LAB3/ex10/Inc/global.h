#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include "main.h"
#include <stdint.h>

// Ex5/Ex6: các mode
#define MODE_NORMAL  1
#define MODE_RED     2
#define MODE_AMBER   3
#define MODE_GREEN   4

typedef enum { COLOR_RED = 0, COLOR_AMBER = 1, COLOR_GREEN = 2 } LightColor;

// Ex5: 3 nút bấm
#define NO_OF_BUTTONS 3
#define BTN_MODE 0   //PB0 change mode
#define BTN_INC  1   //PB1 increase value
#define BTN_SET  2   //PB2 set value

extern uint8_t mode;                              // current mode
extern uint8_t red_time, amber_time, green_time;  // durations in seconds
extern uint8_t temp_value;                        // value being edited

#endif /* INC_GLOBAL_H_ */
