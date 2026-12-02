/**
 * @file prueba_sieteseg.c
 * @brief Programa de prueba de los displays de 7 segmentos.
 *
 * Muestra en los displays el tiempo transcurrido desde que se inicia 
 * el programa, expresado en segundos.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 21-11-2026
 */

#include "sieteseg.h"
#include "timer.h"

int main(void) {
  /* Inicializar los displays */
  sieteSeg_init();
  serial_print("\r\n\nTemporizador inicializado.\n");
  while (1) { 
    /* Obtener el tiempo transcurrido y convertirlo a segundos */
    uint16_t tiempo = (timer_get_ms() / 1000);

    /* Mostrar el tiempo en los displays de 7 segmentos */
    sietesSeg_valor(tiempo);
  }
}
