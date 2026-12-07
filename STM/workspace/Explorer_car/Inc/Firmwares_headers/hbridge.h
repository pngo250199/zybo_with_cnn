#ifndef HBRIDGE_H
#define HBRIDGE_H

#include "stm32f1xx.h"

void hbridge_init(void);

void HBridge_Stop(void);
void HBridge_Forward(void);
void HBridge_Reverse(void);

void HBridge_SetSpeed(uint8_t duty);

#endif