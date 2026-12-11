/*
 * Класс для управления светодиодами
 */

#ifndef SRC_LEDINDICATION_H_
#define SRC_LEDINDICATION_H_

#include "stm32h7xx_hal.h"

#include "PinoutInfo.h"

class LedIndication;
class LedPinoutInfo: public PinoutInfo {
	friend class LedIndication;
public:
	using PinoutInfo::PinoutInfo;
private:
	LedPinoutInfo() = default;
};


class LedIndication {
public:
	LedIndication(const LedPinoutInfo &led_pinout);
	virtual ~LedIndication() {};
	void init(const LedPinoutInfo &led_pinout);
	void write_led(GPIO_PinState pin_state);
	void blink_led(uint32_t delay);
	void toggle_led();
protected:
	LedIndication() = default;
private:
	LedPinoutInfo _led_pinout;
};

#endif /* SRC_LEDINDICATION_H_ */
