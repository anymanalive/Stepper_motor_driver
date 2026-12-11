/*
 *	Manager. Управляет StepperMotor, LedIndication и др.
 */

#ifndef INC_Manager_H_
#define INC_Manager_H_

#include "stm32h7xx_hal.h"
#include "main.h"

#include "StepperMotor.h"
#include "LedIndication.h"
#include "PinoutInfo.h"
#include "Button.h"

class Manager;

class Motor: public StepperMotor {
	friend class Manager;
public:
	using StepperMotor::StepperMotor;
private:
	Motor() = default;
};

class LedInd: public LedIndication {
	friend class Manager;
public:
	using LedIndication::LedIndication;
private:
	LedInd() = default;
};

class Manager {
public:
	Manager(TIM_HandleTypeDef* htim);
	virtual ~Manager(void);

	void setup_motor(); // Не для пользователя пока что
	void setup_leds();
	void setup_button(); //
	void set_attempt_time_limit(uint32_t attempt_time_limit); // Максимальное время одной попытки, мс
	void run(uint32_t cmd_imp_count); //TODO Сделать setdir, cmd_imp_count и run(void);
private:
	Motor motor;
	LedInd Green_led;
	LedInd Yellow_led;
	LedInd Red_led;
	Button button;

	TIM_HandleTypeDef *_htim;

	uint32_t _attempt_time_limit = 60000; // Максимальное время одной попытки, мс
	volatile uint32_t _attempt_time_start = 0;

	uint32_t _steps_goal = 12000;		// Целевое количество шагов (N)
	uint8_t _move_dir = 0;

};



#endif /* INC_Manager_H_ */
