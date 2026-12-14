/*
 * Button.cpp
 *
 */

#include "Button.h"

Button::Button(const PinoutInfo &bth_pinout) {
	init(bth_pinout);
}

void Button::init(const PinoutInfo &bth_pinout){
	_bth_pinout = bth_pinout;
}

bool Button::is_pressed(void){
	_is_signal = HAL_GPIO_ReadPin(_bth_pinout._GPIOx, _bth_pinout._GPIO_Pin);
	if (_is_signal != GPIO_PIN_SET) return false;						// Кнопка не нажата

	_button_time_finish = HAL_GetTick();
	if(_button_time_start = 0 ||
	   _button_time_finish - _button_time_start > DEB_LIMIT) {			// Проверка, новое ли это нажатие или дребезг:
		  _is_even_clicks = !_is_even_clicks;							// достаточно ли времени прошло от прошлого сигнала
		  _button_time_start = _button_time_finish;
		  return true;
	}
	_button_time_start = _button_time_finish;
	return false;
}

bool Button::is_even_clicks(void){
	return _is_even_clicks;
}

void Button::write_even_clicks(bool is_even_clicks){
	_is_even_clicks = is_even_clicks;
}
