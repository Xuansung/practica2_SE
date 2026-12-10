/**
 * @file lcd.h
 * @brief Interfaz de la librería del display LCD de 2x16.
 *
 * @defgroup display Display LCD
 * @{
 *
 * Funciones para manejar el display LCD de la tarjeta DISEN-EXP,
 * gobernado por el controlador Hitachi HD44780U con un bus de
 * datos de 8 bits.
 *
 * El bus es síncrono: la señal E actúa como reloj. En cada ciclo
 * se fijan RS y R/W, se pone el dato en el bus y se genera un
 * pulso en E respetando los tiempos mínimos de la hoja de datos.
 * Antes de enviar cada orden se lee el indicador de ocupado (BF)
 * para esperar a que el display termine la anterior.
 *
 * Conexiones:
 * - D0-D7: puerto T completo (PT0-PT7).
 * - RS: PG5 (0 = orden, 1 = dato ASCII).
 * - R/W: PG6 (0 = escritura, 1 = lectura).
 * - E: PG7.
 *
 * Requiere haber llamado a timer_init() antes de display_init().
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 02-12-2026
 */
#ifndef LCD_H
#define LCD_H

#include <types.h>
#include <gpio.h>
#include <timer.h>

/**
 * @brief Inicializa el display.
 *
 * Sigue la secuencia de inicialización por instrucciones para
 * 8 bits: bus de 8 bits, 2 líneas, caracteres de 5x8 puntos,
 * display encendido y sin cursor.
 */
void display_init(void);

/**
 * @brief Borra el display y sitúa el cursor al principio.
 */
void display_borrar(void);

/**
 * @brief Sitúa el cursor en una fila y columna.
 *
 * @param fila Fila (0 o 1).
 * @param columna Columna (0 - 15).
 */
void display_posicion(uint8_t fila, uint8_t columna);

/**
 * @brief Escribe un carácter en la posición del cursor.
 *
 * @param c Código ASCII del carácter, o 0 - 7 para los
 * caracteres definidos con display_crear_caracter().
 */
void display_putc(char c);

/**
 * @brief Escribe una cadena en la posición del cursor.
 *
 * @param texto Cadena terminada en '\0'.
 */
void display_print(const char* texto);

/**
 * @brief Escribe un número decimal alineado a la derecha.
 *
 * Rellena con espacios por la izquierda para borrar las cifras de
 * un número anterior más largo.
 *
 * @param numero Número que se quiere escribir.
 * @param ancho Número mínimo de caracteres que se ocupan.
 */
void display_print_num(uint16_t numero, uint8_t ancho);

/**
 * @brief Define un carácter propio en la CGRAM.
 *
 * Cada carácter tiene 8 filas de 5 puntos. De cada byte del patrón
 * solo se usan los 5 bits bajos (bit 4 = columna de la izquierda).
 * Después se puede mostrar con display_putc(codigo).
 *
 * @param codigo Código del carácter (0 - 7).
 * @param patron Array con las 8 filas del carácter.
 *
 * @note Al terminar, el cursor vuelve a la posición (0, 0).
 */
void display_crear_caracter(uint8_t codigo, const uint8_t* patron);

/**
 * @brief Muestra u oculta el cursor parpadeante.
 *
 * El cursor aparece en la posición donde se escribirá el siguiente
 * carácter, así que hay que colocarlo con display_posicion()
 * después de la última escritura.
 *
 * @param activo 1 para mostrarlo, 0 para ocultarlo.
 */
void display_cursor(uint8_t activo);

#endif // LCD_H