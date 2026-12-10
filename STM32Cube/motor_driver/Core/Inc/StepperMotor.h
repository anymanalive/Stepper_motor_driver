/*
 * Для драйвера шагового двигателя Adafruit STSPIN220 и
 * управляющего микроконтроллера NUCLEO-H743ZI2 (использование режимов шагов
 * не предусмотренно)
 *
 */

#ifndef SRC_STEPPERMOTOR_H_
#define SRC_STEPPERMOTOR_H_

#include <stdbool.h>
#include "stm32h7xx_hal.h"

#include "PinoutInfo.h"
#include "LedIndication.h"


typedef enum {
	ACCELERATION_STEP,
	BASIC_STEP,
	BRAKING_STEP
} step_type;


class StepperMotor {
public:
	StepperMotor(PinoutInfo *step, PinoutInfo *dir, PinoutInfo *en, PinoutInfo *rst,
				 TIM_HandleTypeDef *htim, uint32_t tim_channel);
	virtual ~StepperMotor(void);

	void motor_start(void);
	void motor_stop(void);

	void set_speed(uint32_t speed);
	void set_acc_dist(uint32_t acceleration_dist);
	void set_brk_dist(uint32_t braking_dist);
	void set_attempt_time_limit(uint32_t attempt_time_limit);

private:
	const uint32_t MAX_PERIOD = 65535; // Согласно "Counter Period (AutoReload Register - 16 bits value ) must be between 0 and 65 535."
	const uint8_t DEB_LIMIT = 100;     // Минимальное время между разными нажатиями кнопки, мс

	PinoutInfo *_step;
	PinoutInfo *_dir;
	PinoutInfo *_en;
	PinoutInfo *_rst;
	TIM_HandleTypeDef *_htim;
	uint32_t _tim_channel;

	volatile uint32_t _steps_goal = 0;
	volatile uint32_t _steps_count = 0; // Номер текущего шага
	bool _move_dir = false;
	uint32_t _speed = 0;
	uint32_t _base_period = MAX_PERIOD;
	// ускорение
	uint32_t _acc_dist = 0;
	uint32_t _acc_start = 0;
	uint32_t _acc_stop = 0;
	// торможение
	uint32_t _brk_dist = 0;
	uint32_t _brk_start = 0;
	uint32_t _brk_stop = 0;

	uint32_t _attempt_time_limit = 20000; // Максимальное время одной попытки, мс
	volatile uint32_t _attempt_time_start = 0;
	step_type _current_step_type = ACCELERATION_STEP;
private:
	void turnon_motor(void);
	void turnoff_motor(void);
	void power_up_motor(void);
	void power_downf_motor(void);

	uint32_t calc_base_period(void);
	uint32_t calc_acc_period(void);
	uint32_t calc_brk_period(void);

	void make_step(void);
	void move_stepper_motor(bool move_dir, uint32_t steps_goal);



};

#endif /* SRC_STEPPERMOTOR_H_ */
