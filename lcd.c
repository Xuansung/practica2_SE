/**
 * @file display.c
 * @brief Implementación de la librería del display LCD.
 *
 * Genera los ciclos de escritura y lectura del bus del HD44780U y
 * consulta el indicador de ocupado antes de cada orden.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 02-12-2026
 */
#include <display.h>

/* Puertos y pines utilizados */
#define PUERTO_DATOS 'T'
#define PUERTO_CTRL 'G'
#define PIN_RS 4
#define PIN_RW 5
#define PIN_E 6

/* Línea del bus por la que el display devuelve el indicador BF */
#define PIN_BF 7

/* Órdenes del HD44780U (tabla 6 de la hoja de datos) */
#define ORDEN_BORRAR 0x01     /* clear display */
#define ORDEN_MODO 0x06       /* entry mode: I/D = 1, S = 0 */
#define ORDEN_APAGAR 0x08     /* display off */
#define ORDEN_ENCENDER 0x0C   /* display on, sin cursor */
#define ORDEN_FUNCION 0x38    /* DL = 1 (8 bits), N = 1, F = 0 */
#define ORDEN_CGRAM 0x40      /* set CGRAM address (6 bits) */
#define ORDEN_DDRAM 0x80      /* set DDRAM address (7 bits) */

/* Dirección DDRAM del primer carácter de la segunda fila */
#define DIR_FILA_2 0x40

/* Tiempo máximo esperando a BF, por si el display no responde */
#define MAX_OCUPADO_US 5000


/* Realiza un ciclo de escritura: orden (rs = 0) o dato (rs = 1) */
static void escribir(uint8_t rs, uint8_t valor) {
  /* Fijar RS y R/W antes de subir E (tAS >= 60 ns) */
  gpio_setPin(PUERTO_CTRL, PIN_RS, rs);
  gpio_setPin(PUERTO_CTRL, PIN_RW, 0);

  /* Poner el dato en el bus antes de bajar E (tDSW >= 195 ns) */
  gpio_setDDRPortAll(PUERTO_DATOS, 1);
  gpio_setPort(PUERTO_DATOS, valor);

  /* Pulso en E de al menos 450 ns (PWEH). El display lee el dato
         en el flanco de bajada */
  gpio_setPin(PUERTO_CTRL, PIN_E, 1);
  timer_sleep_us(1);
  gpio_setPin(PUERTO_CTRL, PIN_E, 0);

  /* Cada llamada a gpio dura más que tH (10 ns) y tAH (20 ns),
         así que no hace falta otra espera para mantener el dato */
}


/* Espera a que el display termine la orden anterior (BF = 0) */
static void esperar_libre(void) {
  /* Bus como entrada y ciclo de lectura de BF: RS = 0, R/W = 1 */
  gpio_setDDRPortAll(PUERTO_DATOS, 0);
  gpio_setPin(PUERTO_CTRL, PIN_RS, 0);
  gpio_setPin(PUERTO_CTRL, PIN_RW, 1);

  uint32_t inicio = timer_get_us();
  uint8_t ocupado = 1;

  while (ocupado && timer_get_us() - inicio < MAX_OCUPADO_US) {
    /* Con E a 1 el display pone BF en D7 (tDDR <= 360 ns) */
    gpio_setPin(PUERTO_CTRL, PIN_E, 1);
    timer_sleep_us(1);
    ocupado = gpio_getPin(PUERTO_DATOS, PIN_BF);
    gpio_setPin(PUERTO_CTRL, PIN_E, 0);

    /* Respetar el tiempo de ciclo de E (tcycE >= 1000 ns) */
    timer_sleep_us(1);
  }

  /* Volver a escritura; el bus pasa a salida en escribir() */
  gpio_setPin(PUERTO_CTRL, PIN_RW, 0);
}


/* Envía una orden cuando el display está libre */
static void orden(uint8_t codigo) {
  esperar_libre();
  escribir(0, codigo);
}


/* Envía un dato (carácter o fila de CGRAM) cuando está libre */
static void dato(uint8_t valor) {
  esperar_libre();
  escribir(1, valor);
}


/* Configura los pines y sigue la secuencia de la figura 25 */
void display_init(void) {
  /* Señales de control como salidas, en reposo a 0 */
  gpio_setDDRPin(PUERTO_CTRL, PIN_RS, 1);
  gpio_setDDRPin(PUERTO_CTRL, PIN_RW, 1);
  gpio_setDDRPin(PUERTO_CTRL, PIN_E, 1);
  gpio_setPin(PUERTO_CTRL, PIN_E, 0);
  gpio_setPin(PUERTO_CTRL, PIN_RW, 0);

  /* Las tres primeras órdenes no permiten consultar BF, así que
         se esperan los tiempos indicados en la hoja de datos */
  timer_sleep_ms(20);           /* más de 15 ms tras alimentar */
  escribir(0, ORDEN_FUNCION);
  timer_sleep_ms(5);            /* más de 4,1 ms */
  escribir(0, ORDEN_FUNCION);
  timer_sleep_us(200);          /* más de 100 us */
  escribir(0, ORDEN_FUNCION);

  /* A partir de aquí se espera a BF antes de cada orden */
  orden(ORDEN_FUNCION);
  orden(ORDEN_APAGAR);
  orden(ORDEN_BORRAR);
  orden(ORDEN_MODO);
  orden(ORDEN_ENCENDER);
}


/* Borra todo el display y vuelve a la posición 0 */
void display_borrar(void) {
  orden(ORDEN_BORRAR);
}


/* Calcula la dirección DDRAM de la posición y mueve el cursor */
void display_posicion(uint8_t fila, uint8_t columna) {
  uint8_t direccion = columna;

  if (fila == 1) {
    direccion += DIR_FILA_2;
  }
  orden(ORDEN_DDRAM | direccion);
}


/* Escribe un carácter en la posición actual del cursor */
void display_putc(char c) {
  dato(c);
}


/* Escribe los caracteres de la cadena uno a uno */
void display_print(const char* texto) {
  while (*texto != '\0') {
    display_putc(*texto);
    texto++;
  }
}


/* Escribe el número alineado a la derecha en "ancho" caracteres */
void display_print_num(uint16_t numero, uint8_t ancho) {
  char cifras[5];
  uint8_t n = 0;

  /* Separar las cifras empezando por las unidades */
  do {
    cifras[n] = '0' + numero % 10;
    numero /= 10;
    n++;
  } while (numero > 0);

  /* Rellenar con espacios por la izquierda */
  for (uint8_t i = n; i < ancho; i++) {
    display_putc(' ');
  }

  /* Escribir las cifras desde la más significativa */
  while (n > 0) {
    n--;
    display_putc(cifras[n]);
  }
}


/* Escribe las 8 filas del patrón en la CGRAM del carácter */
void display_crear_caracter(uint8_t codigo, const uint8_t* patron) {
  /* Dirección CGRAM de 6 bits: los 3 bits altos son el código del
         carácter (0 - 7) y los 3 bajos la fila del patrón (0 - 7) */
  orden(ORDEN_CGRAM | ((codigo & 0x07) << 3));

  /* La dirección avanza sola tras cada fila (I/D = 1). De cada
         fila solo se usan los 5 bits bajos: 5 columnas de puntos */
  for (uint8_t fila = 0; fila < 8; fila++) {
    dato(patron[fila] & 0x1F);
  }

  /* Volver a la DDRAM para que lo siguiente se escriba como texto */
  orden(ORDEN_DDRAM);
}