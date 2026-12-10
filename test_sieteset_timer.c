/**
 * @file test_sieteset_timer.c
 * @brief Programa de prueba de los displays con el temporizador.
 *
 * Muestra en los displays el tiempo transcurrido desde que se
 * inicializa el temporizador, expresado en segundos.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 21-11-2026
 */

#include <sieteseg.h>
#include <timer.h>

/**
 * @brief Programa principal de la prueba de los displays con el temporizador.
 * Muestra continuamente el tiempo transcurrido en segundos desde que se
 * inicializa el temporizador. La actualización de los displays se realiza
 * mediante interrupciones, por lo que no se bloquea la ejecución del programa.
 */
int main(void) {
  /* Inicializar la comunicación serie y los displays */
  sieteSeg_init();
  serial_init();
  serial_print("\r\n\nTemporizador inicializado.\n");

  /* Actualizar continuamente el tiempo mostrado */
  while (1) { 
    uint16_t tiempo = (timer_get_ms() / 1000);
    sietesSeg_valor(tiempo);
  }
}
