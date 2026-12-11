/*
 * Button.cpp
 *
 */

#include "Button.h"

Button::Button() {
	seckond_press = false;

	button_time_start = -DEB_LIMIT; // Чтобы при первом нажатии не было проблем
	button_time_finish = 0;

}


