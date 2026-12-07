/*
 * StepperMotor.h
 *
 *  Created on: Dec 7, 2026
 *      Author: Anna
 */

#ifndef SRC_STEPPERMOTOR_H_
#define SRC_STEPPERMOTOR_H_


//typedef pin (GPIOx, GPIO_Pin);
//typedef pwm_pin (TIM_HandleTypeDef, GPIO_Pin);


class StepperMotor {
public:
	StepperMotor();
	virtual ~StepperMotor();
	void move_stepper_motor(uint8_t dir, uint32_t steps_g);
	void turnon_stepper_motor(void);
	void turnoff_stepper_motor(void);void move_stepper_motor(uint8_t dir, uint32_t steps_g);
	void turnon_stepper_motor(void);
	void turnoff_stepper_motor(void);
//private:
//	pin en_pin;
//	pin rst_pin;
//	pin dir_pin;
//	pwm_timer_pin
//	make_step(void);
};

#endif /* SRC_STEPPERMOTOR_H_ */
