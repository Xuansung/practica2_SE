/**
 * @file test_sieteseg_base.c
 * @brief Programa de prueba básico de los displays de 7 segmentos.
 *
 * Comprueba las funciones sieteSeg_digitos() y sietesSeg_valor()
 * mostrando diferentes números en los cuatro displays.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 21-11-2026
 */

#include <sieteseg.h>
#include <timer.h>

/* Tiempo que se mantiene cada prueba en milisegundos */
#define ESPERA_MS 3000

/**
 * @brief Programa principal de la prueba básica de los displays.
 * Muestra diferentes números en los cuatro displays utilizando
 * las funciones sieteSeg_digitos() y sietesSeg_valor().
 */
int main(void) {
  /* Orden invertido: posición 0 = display de la derecha.
     {4, 3, 2, 1} se ve como 1234 */
  uint8_t digitos[4] = {4, 3, 2, 1};

  /* Inicializar la comunicación serie */
  serial_init();
  serial_print("\r\n===== Prueba de los displays de 7 segmentos =====\r\n");

  /* Inicializar los displays */
  serial_print("\r\nInicializando displays...");
  sieteSeg_init();
  serial_print(" OK");

  /* Prueba 1: mostrar cuatro dígitos mediante un array (orden invertido) */
  serial_print("\r\n\r\n[1] sieteSeg_digitos({4, 3, 2, 1})");
  serial_print("\r\n    Debe verse: 1234 (el array va en orden invertido)");
  sieteSeg_digitos(digitos);
  timer_sleep_ms(ESPERA_MS);

  /* Prueba 2: mostrar un número de cuatro cifras */
  serial_print("\r\n\r\n[2] sietesSeg_valor(5678)");
  serial_print("\r\n    Debe verse: 5678");
  sietesSeg_valor(5678);
  timer_sleep_ms(ESPERA_MS);

  /* Prueba 3: mostrar un número de dos cifras */
  serial_print("\r\n\r\n[3] sietesSeg_valor(25)");
  serial_print("\r\n    Debe verse:   25 (los dos primeros apagados)");
  sietesSeg_valor(25);

  serial_print("\r\n\r\nFin de la prueba. Se queda mostrando 25.\r\n");

  /* El refresco continúa funcionando mediante interrupciones */
  while (1) {
  }
}
