#ifndef __DHT11_H
#define __DHT11_H

#include "main.h"
#include <stdint.h>

#define DHT11_PORT GPIOA
#define DHT11_PIN  GPIO_PIN_7

void DHT11_Init(void);
uint8_t DHT11_Start(void);
void DHT11_Task(void);
uint8_t DHT11_IsReady(void);
uint8_t DHT11_GetData(uint8_t *temp, uint8_t *humi);

#endif