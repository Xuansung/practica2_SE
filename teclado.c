/**
 * @file teclado.c
 * @brief Implementación de la librería del teclado matricial.
 *
 * Lee las pulsaciones del teclado mediante el barrido de sus filas
 * y la lectura de las columnas. Incluye esperas para evitar los
 * rebotes que se producen al pulsar y soltar las teclas.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 26-11-2026
 */

#include <teclado.h>
/* Puerto utilizado para conectar el teclado */
#define PUERTO 'H'

/* Máscaras de los pines correspondientes a filas y columnas */
#define FILAS 0x56   /* bits 1, 2, 4, 6 */
#define COLUMNAS 0xA8   /* bits 3, 5, 7    */

/* Tiempo de espera para eliminar los rebotes */
#define REBOTE_MS 20

/* Pines de cada fila y columna, en orden */
static const uint8_t filas[4]    = {6, 1, 2, 4};
static const uint8_t columnas[3] = {5, 7, 3};

/* Distribución de los caracteres del teclado matricial */
static const char teclas[4][3] = {
  {'1', '2', '3'},
  {'4', '5', '6'},
  {'7', '8', '9'},
  {'*', '0', '#'}
};


/* Recorre las filas y devuelve la tecla pulsada, o 'A' si no hay */
static char buscar_tecla(void) {
  uint8_t f;
  uint8_t c;
  char tecla = 'A';

  /* Activar cada fila por separado y comprobar sus columnas */
  for (f = 0; f < 4 && tecla == 'A'; f++) {
    /* Poner a 0 la fila actual y mantener las demás a 1 */
    gpio_setPort(PUERTO, FILAS & ~(1 << filas[f]));

    /* Comprobar si alguna de las columnas está a nivel bajo */
    for (c = 0; c < 3; c++)
      if (gpio_getPin(PUERTO, columnas[c]) == 0) {
        tecla = teclas[f][c];
      }
  }

  /* Dejar todas las filas en su estado de reposo */
  gpio_setPort(PUERTO, 0);
  return tecla;
}


/* Configura los pines del puerto utilizados por el teclado */
void teclado_init(void) {
  /* Configurar las filas como salidas y las columnas como entradas */
  gpio_setDDRPort(PUERTO, FILAS); 

  /* Activar las resistencias pull-up de las columnas */
  gpio_setPullUp(PUERTO, 1); 
  
  /* Mantener todas las filas a nivel bajo en reposo */
  gpio_setPort(PUERTO, 0);
}


/* Espera indefinidamente hasta que se pulse una tecla */
char teclado_getch(void) {
  return teclado_getch_timeout(0);
}


/* Espera una pulsación o devuelve 'T' si se agota el tiempo */
char teclado_getch_timeout(uint32_t ms) {
  uint32_t inicio = timer_get_ms();
  char tecla = 'A';

  /* Esperar a que se suelte una posible tecla anterior */
  while ((gpio_getPort(PUERTO) & COLUMNAS) != COLUMNAS) {
    if (ms && timer_get_ms() - inicio >= ms) return 'T';
  }

  /* Esperar para evitar detectar el rebote al soltar la tecla */
  timer_sleep_ms(REBOTE_MS);

  while (tecla == 'A') {
    /* Repetir el proceso hasta detectar una pulsación válida */
    while (!(gpio_getPort(PUERTO) & COLUMNAS) != COLUMNAS) {
      /* Esperar mientras no haya ninguna tecla pulsada */
      if ((gpio_getPort(PUERTO) & COLUMNAS) != COLUMNAS)
        break; 
      if (ms && timer_get_ms() - inicio >= ms) return 'T';
    }

    /* Esperar para evitar detectar el rebote al pulsar */
    timer_sleep_ms(REBOTE_MS);

    /* Identificar la tecla mediante el barrido de las filas */
    tecla = buscar_tecla();
  }

  /* Devolver el carácter detectado */
  return tecla;
}
