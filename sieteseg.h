/**
 * @file sieteseg.h
 * @brief Interfaz de la librería para el manejo de los cuatro
 * displays de 7 segmentos de la placa ADAPT912DT60.
 *
 * @defgroup sieteseg Displays de 7 segmentos
 * @{
 *
 * Funciones para mostrar dígitos y números decimales en los
 * cuatro displays de 7 segmentos.
 *
 * Los cuatro displays comparten un único decodificador, por lo que
 * solo se puede encender uno en cada instante. Se utiliza
 * multiplexación temporal mediante una función periódica del
 * temporizador que actualiza los displays por turnos.
 *
 * Recursos utilizados:
 * - El puerto T completo como salida.
 * - Un canal del temporizador para el refresco periódico.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 19-11-2026
 */
#ifndef SIETESEG_H
#define SIETESEG_H

#include <types.h>
#include <sys/param.h>
#include <sys/interrupts.h>
#include <sys/sio.h>
#include <sys/locks.h>
#include <timer.h>
#include <gpio.h>


/**
 * @brief Inicializa los displays de 7 segmentos.
 *
 * Configura como salida los pines del puerto utilizados por los
 * displays, inicializa el temporizador y programa el refresco
 * periódico. Al empezar se muestra 1234.
 *
 * @note Llama a timer_init(), por lo que cancela cualquier función de
 * timeout o periódica programada antes. Debe invocarse antes de
 * programar otras funciones del temporizador.
 */
void sieteSeg_init(void);

/**
 * @brief Muestra cuatro dígitos en los displays de 7 segmentos.
 *
 * Recibe un puntero a un array de al menos cuatro posiciones.
 * Cada posición contiene el valor que se mostrará en el display
 * correspondiente.
 *
 * El array debe proporcionarse en orden inverso: la posición 0
 * corresponde al display de la derecha (unidades) y la posición 3
 * al de la izquierda (millares).
 *
 * Para mostrar 1234 se debe pasar {4, 3, 2, 1}.
 * Se puede utilizar 0xFF para apagar una posición.
 *
 * @param array Puntero al array con los cuatro dígitos.
 *
 * @note El array se copia internamente, por lo que no es necesario
 * mantenerlo válido después de llamar a esta función.
 */
void sieteSeg_digitos(uint8_t* array);

/**
 * @brief Muestra un número decimal en los displays de 7 segmentos.
 *
 * Separa el número en sus cuatro últimas cifras y las muestra
 * en los displays. Los ceros a la izquierda no se muestran,
 * salvo cuando el número es 0.
 *
 * @param decimal Número decimal que se quiere mostrar. Si es mayor
 * que 9999, se muestran sus cuatro últimas cifras.
 */
void sietesSeg_valor(uint16_t decimal);

/**@}*/

#endif // SIETESEG_H
