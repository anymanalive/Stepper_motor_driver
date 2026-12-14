/*
 * Button.h
 *
 */

#ifndef SRC_BUTTON_H_
#define SRC_BUTTON_H_

#include <stdbool.h>
#include "stm32h7xx_hal.h"

#include "PinoutInfo.h"

class Button;
class BtnPinoutInfo: public PinoutInfo {		// разрешаем Button создавать пустые BtnPinoutInfo
	friend class Button;
public:
	using PinoutInfo::PinoutInfo;
private:
	BtnPinoutInfo(const PinoutInfo& base) : PinoutInfo(base) {}
	BtnPinoutInfo() = default;
};


class Button {
public:
	Button(const PinoutInfo &bth_pinout);
	~Button(){};
	void init(const PinoutInfo &bth_pinout);
protected:
	Button() = default;
public:
	bool is_pressed(void);							// Меняет значение _is_even_clicks на противоположное
	bool is_even_clicks(void);						// Кнопка была нажата чётное число: да или нет
	void write_even_clicks(bool is_even_clicks);
private:
	static constexpr uint8_t DEB_LIMIT = 100;     	// Минимальное время между разными нажатиями кнопки, мс

	BtnPinoutInfo _bth_pinout;
	GPIO_PinState _is_signal;						// Получилла ли кнопка сигнал о нажатии
	bool _is_even_clicks = true;					// Так как после первого клика должно быть false, значит до него - true

	uint32_t _button_time_start = -DEB_LIMIT; 		// TODO!!! Чтобы при первом нажатии не было проблем
	uint32_t _button_time_finish = 0;

};

#endif /* SRC_BUTTON_H_ */
