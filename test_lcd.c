/**
 * @file test_lcd.c
 * @brief Programa de prueba del display LCD.
 *
 * Prueba por pasos las funciones de la librería del display. Antes
 * de cada paso indica por la comunicación serie qué se va a hacer
 * y qué debe verse en el display.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 02-12-2026
 */
#include <lcd.h>
#include <sys/sio.h>

/* Tiempo que se mantiene cada prueba en milisegundos */
#define ESPERA_MS 3000

/* Patrones de los caracteres propios (5 bits por fila) */
static const uint8_t cara[8] = {
  0x00, 0x0A, 0x0A, 0x00, 0x11, 0x0E, 0x00, 0x00
};
static const uint8_t corazon[8] = {
  0x00, 0x0A, 0x1F, 0x1F, 0x0E, 0x04, 0x00, 0x00
};
static const uint8_t flecha_der[8] = {
  0x00, 0x04, 0x02, 0x1F, 0x02, 0x04, 0x00, 0x00
};
static const uint8_t flecha_izq[8] = {
  0x00, 0x04, 0x08, 0x1F, 0x08, 0x04, 0x00, 0x00
};
static const uint8_t cara_guay[8] = {
  0x00, 0x1F, 0x1B, 0x00, 0x11, 0x0E, 0x00, 0x00
};
static const uint8_t fantasma[8] = {
  0x0E, 0x1F, 0x15, 0x1F, 0x1F, 0x1F, 0x15, 0x00
};



/**
 * @brief Programa principal de la prueba del display.
 */
int main(void) {
  serial_init();
  timer_init(3);
  serial_print("\r\n\r\n===== Prueba del display LCD =====");

  /* Paso 1: inicialización */
  serial_print("\r\n\r\n[1] Inicializando el display...");
  display_init();
  serial_print(" OK");
  serial_print("\r\n    Debe verse: display vacio, sin cursor.");
  serial_print("\r\n    Si no se ve nada, ajusta el contraste (P1).");
  timer_sleep_ms(ESPERA_MS);

  /* Paso 2: texto en las dos filas */
  serial_print("\r\n\r\n[2] Escribir texto en las dos filas.");
  serial_print("\r\n    Debe verse: 'Hola mundo' arriba y");
  serial_print("\r\n    'Sist. Empotrados' abajo.");
  display_print("Hola mundo");
  display_posicion(1, 0);
  display_print("Sist. Empotrados");
  timer_sleep_ms(ESPERA_MS);

  /* Paso 3: posiciones en las cuatro esquinas */
  serial_print("\r\n\r\n[3] Escribir en las cuatro esquinas.");
  serial_print("\r\n    Debe verse: A y B arriba, C y D abajo.");
  display_borrar();
  display_posicion(0, 0);
  display_putc('A');
  display_posicion(0, 15);
  display_putc('B');
  display_posicion(1, 0);
  display_putc('C');
  display_posicion(1, 15);
  display_putc('D');
  timer_sleep_ms(ESPERA_MS);

  /* Paso 4: números alineados a la derecha */
  serial_print("\r\n\r\n[4] Contador de 95 a 105 a 2 Hz.");
  serial_print("\r\n    Debe verse: el numero alineado a la");
  serial_print("\r\n    derecha, sin restos de cifras.");
  display_borrar();
  display_print("Contador:");
  for (uint16_t n = 95; n <= 105; n++) {
    display_posicion(0, 11);
    display_print_num(n, 5);
    timer_sleep_ms(500);
  }

    /* Paso 5: caracteres propios en la CGRAM */
  serial_print("\r\n\r\n[5] Caracteres propios de la CGRAM.");
  serial_print("\r\nDebe verse: cara, corazon, flecha a la");
  serial_print("\r\nderecha, flecha a la izquierda, cara");
  serial_print("\r\ncon gafas y fantasma.");
  display_crear_caracter(0, cara);
  display_crear_caracter(1, corazon);
  display_crear_caracter(2, flecha_der);
  display_crear_caracter(3, flecha_izq);
  display_crear_caracter(4, cara_guay);
  display_crear_caracter(5, fantasma);
  display_borrar();
  display_print("CG:");
  for (uint8_t codigo = 0; codigo < 6; codigo++) {
    display_putc(' ');
    display_putc(codigo);
  }
  timer_sleep_ms(ESPERA_MS);

  /* Fin de la prueba */
  serial_print("\r\n\r\nFin de la prueba.\r\n");
  display_posicion(1, 0);
  display_print("Fin de prueba");

  while (1) {
  }
}