/**
 * @file motor.h
 * @brief Librería para el manejo del motor
 */

#ifndef MOTOR_H
#define MOTOR_H

#include <types.h>
#include <gpio.h>
#include <timer.h>
#include <pwm.h>
#include <sys/locks.h>

#define PARADO     0
#define ANTIHORARIO    1
#define HORARIO  2


void motor_init(void);
void motor_girar(uint8_t sentido, uint8_t velocidad);
void motor_get_rpm(uint16_t *rpm, uint8_t *sentido);
void motor_parar(void);

#endif // MOTOR_H
