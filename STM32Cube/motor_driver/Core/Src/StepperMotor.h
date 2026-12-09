/*
 * stepper_motor.h
 *
 *  Created on: Dec 8, 2026
 *      Author: Anna
 */

#ifndef SRC_STEPPERMOTOR_H_
#define SRC_STEPPERMOTOR_H_

#include "PinoutInfo.h"


typedef enum {
	ACCELERATION_STEP,
	BASIC_STEP,
	BRAKING_STEP
} step_type;


class StepperMotor {
public:
	StepperMotor(PinoutInfo step, PinoutInfo dir, PinoutInfo en, PinoutInfo rst);
	virtual ~StepperMotor();

	void motor_start();
	void motor_stop(void);

	void set_speed();
	void set_acc_dist();
	void set_brk_dist();
	void set_attempt_time_limit();

private:
	const uint32_t MAX_PERIOD = 65535; // Согласно "Counter Period (AutoReload Register - 16 bits value ) must be between 0 and 65 535."
	const uint8_t DEB_LIMIT = 100;     // Минимальное время между разными нажатиями кнопки
	const uint32_t ATTEMPT_TIME_LIMIT = 20000; // Максимальное время одной попытки

	volatile uint32_t steps_goal = 0;
	volatile uint32_t steps_count = 0; // Номер текущего шага
	uint32_t speed = 0;
	// ускорение
	uint32_t acc_dist = 0;
	uint32_t acc_start = 0;
	uint32_t acc_stop = 0;
	// торможение
	uint32_t brk_dist = 0;
	uint32_t brk_start = 0;
	uint32_t brk_stop = 0;
	volatile uint32_t attempt_time_start = 0;
	step_type step_t = ACCELERATION_STEP;
private:
	void turnon_stepper_motor(void);
	void turnoff_stepper_motor(void);

	uint32_t base_period(uint32_t base_period);
	uint32_t acc_period(uint32_t base_period);
	uint32_t brk_period(uint32_t base_period);

	void make_step(void);
	void move_stepper_motor();



};

#endif /* SRC_STEPPERMOTOR_H_ */
