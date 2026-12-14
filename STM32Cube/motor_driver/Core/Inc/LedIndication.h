/*
 * Класс для управления светодиодами
 */

#ifndef SRC_LEDINDICATION_H_
#define SRC_LEDINDICATION_H_

#include "stm32h7xx_hal.h"

#include "PinoutInfo.h"

class LedIndication;
class LedPinoutInfo: public PinoutInfo {		// разрешаем LedIndication создавать пустые LedPinoutInfo
	friend class LedIndication;
public:
	using PinoutInfo::PinoutInfo;
private:
	LedPinoutInfo(const PinoutInfo& base) : PinoutInfo(base) {}
	LedPinoutInfo() = default;
};


class LedIndication {
public:
	LedIndication(const PinoutInfo &led_pinout);
	virtual ~LedIndication() = default;
	void init(const PinoutInfo &led_pinout);
	void write_led(GPIO_PinState pin_state);
	void blink_led(uint32_t delay);
	void toggle_led();
protected:
	LedIndication() = default;
private:
	LedPinoutInfo _led_pinout;
	uint32_t _led_timer = 0;
};

#endif /* SRC_LEDINDICATION_H_ */
