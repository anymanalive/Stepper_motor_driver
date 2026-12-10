/*
 * Класс для управления светодиодами
 */

#ifndef SRC_LEDINDICATION_H_
#define SRC_LEDINDICATION_H_

#include "stm32h7xx_hal.h"

#include "PinoutInfo.h"

class LedIndication {
public:
	LedIndication(PinoutInfo *led_pinout);
	virtual ~LedIndication();
	void write_led(GPIO_PinState pin_state);
	void blink_led(uint32_t delay);
	void toggle_led();
private:
	PinoutInfo *_led_pinout;
};

#endif /* SRC_LEDINDICATION_H_ */
