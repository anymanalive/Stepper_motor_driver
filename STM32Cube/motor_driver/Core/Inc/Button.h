/*
 * Button.h
 *
 */

#ifndef SRC_BUTTON_H_
#define SRC_BUTTON_H_

#include <stdbool.h>
#include "stm32h7xx_hal.h"

// todo требуются доработки
class Button {
public:
	Button();
	~Button(){};
public:
	static constexpr uint8_t DEB_LIMIT = 100;     // Минимальное время между разными нажатиями кнопки, мс
	GPIO_PinState button_pushed;

	bool seckond_press;

	uint32_t button_time_start;
	uint32_t button_time_finish;
};

#endif /* SRC_BUTTON_H_ */
