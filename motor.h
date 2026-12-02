/**
 * @file motor.h
 * @brief Interfaz de la librería de control del motor.
 * 
 * Permite inicializar el motor, controlar su sentido y velocidad,
 * consultar las RPM detectadas con el encoder y parar el motor.
 * 
 * @defgroup motor Librería de control del Motor
 * @{
 * 
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 01-12-2026
 */

#ifndef MOTOR_H
#define MOTOR_H

#include <types.h>
#include <gpio.h>
#include <timer.h>
#include <pwm.h>
#include <sys/locks.h>

/**
 * @brief Indica que el motor está parado.
 */
#define PARADO 0

/**
 * @brief Sentido de giro antihorario. 
 */
#define ANTIHORARIO 1


/**
 * @brief Sentido de giro horario.
 */
#define HORARIO 2


/**
 * @brief Inicializa el control del motor y el encoder.
 * 
 * Configura los canales PWM utilizados y registra las funciones de 
 * atención a las interrupciones del encoder.
 * 
 * Requiere que el temporizador del sistema esté inicializado.
 */
void motor_init(void);

/**
 * @brief Hace girar el motor en el sentido y a la velocidad indicados.
 * 
 * Si se solicita un cambio de sentido, para primero el motor y espera
 * antes de aplicar el sentido nuevo.
 * 
 * @param sentido Sentido de giro (HORARIO o ANTIHORARIO)
 * @param velocidad Velocidad solicitada (entre 0 y 100)
 */
void motor_girar(uint8_t sentido, uint8_t velocidad);

/**
 * @brief Obtiene la velocidad y el sentido detectados por el encoder.
 * 
 * Calcula las RPM a partir de los pulsos recibidos desde la última
 * medición y determina el sentido de giro.
 * 
 * @param rpm Puntero donde se guarda la velocidad en RPM.
 * @param sentido Puntero donde se guarda el sentido detectado.
 */
void motor_get_rpm(uint16_t *rpm, uint8_t *sentido);

/**
 * @brief Para el motor.
 * 
 * Establece a 0 el ciclo de trabajo de los dos canales PWM.
 */
void motor_parar(void);

/** @} */

#endif // MOTOR_H
