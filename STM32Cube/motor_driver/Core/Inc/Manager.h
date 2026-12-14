/*
 *	Manager. Управляет StepperMotor, LedIndication и др.
 */

#ifndef INC_Manager_H_
#define INC_Manager_H_

#include <stdbool.h>
#include "stm32h7xx_hal.h"
#include "main.h"

#include "StepperMotor.h"
#include "LedIndication.h"
#include "PinoutInfo.h"
#include "Button.h"

class Manager;

// Чтобы можно было писать "Motor motor;" и задавать его параметры потом. С остальными классами - аналогично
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

class Btn: public Button {
	friend class Manager;
public:
	using Button::Button;
private:
	Btn() = default;
};


class Manager {
public:
	Manager(void) = default;
	~Manager(void);

	// Обязательные настройки //
	void setup_motor(const PinoutInfo &dir_pinout, const PinoutInfo &en_pinout, const PinoutInfo &rst_pinout,
					 float freq, uint32_t acc_dist, uint32_t brk_dist,
					 TIM_HandleTypeDef* htim, uint32_t tim_channel, IRQn_Type irqn);
	void setup_leds(const PinoutInfo &green_led, const PinoutInfo &yellow_led, const PinoutInfo &red_led);
	void setup_button(const PinoutInfo &btn);
	void set_attempt_time_limit(uint32_t attempt_time_limit); // Максимальное время одной попытки, мс
	void set_dir_steps(bool move_dir, uint32_t steps_goal);
	//-------------//

	// Повторные (для перенастройки) //
	void set_freq(float freq);
	void set_acc_dist(uint32_t acc_dist);
	void set_brk_dist(uint32_t brk_dist);
	//-------------//

	// Запуск задания по управлению шаговым двигателем//
	void run(void);
private:
	Motor motor;
	LedInd Green_led;
	LedInd Yellow_led;
	LedInd Red_led;
	Btn button;

	TIM_HandleTypeDef *_htim;

	uint32_t _attempt_time_limit = 60000; 	// Максимальное время одной попытки, мс
	volatile uint32_t _attempt_time_start = 0;

	uint32_t _steps_goal = 12000;			// Целевое количество шагов (N)
	bool _move_dir = false;

	void motion_start(void);
	void motion_pause(void);
	void motion_resume(void);
	void motion_emergency_stop(void);
};



#endif /* INC_Manager_H_ */
