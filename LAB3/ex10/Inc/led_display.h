#ifndef INC_LED_DISPLAY_H_
#define INC_LED_DISPLAY_H_

#include "global.h"

#define BLINK_HALF_PERIOD_MS 250   // Ex6: toggle mỗi 250 ms -> 2 Hz
#define SCAN_PERIOD_MS       250    // quét led7 mỗi 10ms

void display_init(void);
void led_all_off(void);
void led_set_road1(LightColor c);
void led_set_road2(LightColor c);
void led_blink(LightColor c);       //Ex6: blink colour c of both roads at 2 Hz
void led_blink_reset(void);
void display_normal(uint8_t road1, uint8_t road2);   //Ex10
void display_mode(uint8_t mode_no, uint8_t value);   //Ex6
void display_scan(void);                              //call in super loop

#endif /* INC_LED_DISPLAY_H_ */
