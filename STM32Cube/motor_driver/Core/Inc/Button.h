/*
 * Button.h
 *
 */

#ifndef SRC_BUTTON_H_
#define SRC_BUTTON_H_

class Button {
public:
	Button();
	~Button(){};
private:
	static constexpr uint_8 DEB_LIMIT = 100;     // Минимальное время между разными нажатиями кнопки, мс
};

#endif /* SRC_BUTTON_H_ */
