/*
 * pinoutinfo.h
 *
 *  Created on: Dec 8, 2026
 *      Author: Anna
 */

#ifndef SRC_PINOUTINFO_H_
#define SRC_PINOUTINFO_H_

class PinoutInfo {
public:
	PinoutInfo();
	virtual ~PinoutInfo();
	GPIO_TypeDef * GPIOx;
	uint16_t GPIO_Pin;
};

#endif /* SRC_PINOUTINFO_H_ */
