/**
 * @file lcd.c
 * @brief Implementación de la librería del display LCD.
 *
 * Permite inicializar y controlar un display LCD de 2 filas y 16
 * columnas con el controlador HD44780U. Gestiona las operaciones 
 * de lectura y escritura, la posición del cursor, la representación
 * de números y los caracteres personalizados.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 02-12-2026
 */
#include <lcd.h>

/* Puertos y pines utilizados por el display */
#define PUERTO_DATOS 'T'
#define PUERTO_CTRL 'G'
#define PIN_RS 5
#define PIN_RW 6
#define PIN_E 7
#define PIN_BF 7

/* Órdenes */
#define ORDEN_BORRAR 0x01     
#define ORDEN_MODO 0x06      
#define ORDEN_APAGAR 0x08  
#define ORDEN_ENCENDER 0x0C  
#define ORDEN_FUNCION 0x38    
#define ORDEN_CGRAM 0x40 
#define ORDEN_DDRAM 0x80    
#define ORDEN_PARPADEO 0x0F

/* Dirección DDRAM del comienzo de la segunda fila */
#define DIR_FILA_2 0x40

/* Tiempo máximo de espera del indicador de ocupado */
#define MAX_OCUPADO_US 5000


/* Realiza un ciclo de escritura de una orden o un dato */
static void escribir(uint8_t rs, uint8_t valor) {
  /* Seleccionar si se envía una orden o un carácter */
  gpio_setPin(PUERTO_CTRL, PIN_RS, rs);
  gpio_setPin(PUERTO_CTRL, PIN_RW, 0);

  /* Configurar el bus como salida y colocar el valor */
  gpio_setDDRPortAll(PUERTO_DATOS, 1);
  gpio_setPort(PUERTO_DATOS, valor);

  /* Generar el pulso de habilitación para que el LCD lea el valor
     presente en el bus */
  gpio_setPin(PUERTO_CTRL, PIN_E, 1);
  timer_sleep_us(1);
  gpio_setPin(PUERTO_CTRL, PIN_E, 0);
}


/* Espera a que el display termine la orden anterior */
static uint8_t esperar_libre(void) {
  /* Configurar el bus como entrada para consultar BF */
  gpio_setDDRPortAll(PUERTO_DATOS, 0);
  gpio_setPin(PUERTO_CTRL, PIN_RS, 0);
  gpio_setPin(PUERTO_CTRL, PIN_RW, 1);

  uint32_t inicio = timer_get_us();
  uint8_t ocupado = 1;

  /* Consultar BF hasta que el LCD quede libre o se agote
     el tiempo máximo de espera */
  while (ocupado && timer_get_us() - inicio < MAX_OCUPADO_US) {
    gpio_setPin(PUERTO_CTRL, PIN_E, 1);
    timer_sleep_us(1);
    ocupado = gpio_getPin(PUERTO_DATOS, PIN_BF);
    gpio_setPin(PUERTO_CTRL, PIN_E, 0);

    /* Respetar el tiempo mínimo entre ciclos de lectura */
    timer_sleep_us(1);
  }

  /* Dejar el LCD preparado para la siguiente escritura */
  gpio_setPin(PUERTO_CTRL, PIN_RW, 0);

  return !ocupado;
}


/* Envía una orden cuando el display está disponible */
static void orden(uint8_t codigo) {
  if (esperar_libre()) {
    escribir(0, codigo);
  }
}


/* Envía un carácter o dato cuando el display está disponible */
static void dato(uint8_t valor) {
  if (esperar_libre()) {
    escribir(1, valor);
  }
}


/* Inicializa el LCD siguiendo la secuencia del HD44780U */
void display_init(void) {
  /* Configurar las señales de control como salidas */
  gpio_setDDRPin(PUERTO_CTRL, PIN_RS, 1);
  gpio_setDDRPin(PUERTO_CTRL, PIN_RW, 1);
  gpio_setDDRPin(PUERTO_CTRL, PIN_E, 1);

  /* Dejar las señales de control en estado de reposo */
  gpio_setPin(PUERTO_CTRL, PIN_E, 0);
  gpio_setPin(PUERTO_CTRL, PIN_RW, 0);
  gpio_setPin(PUERTO_CTRL, PIN_RS, 0);

  /* Secuencia inicial para activar el modo de 8 bits.
     Durante estos primeros pasos no se consulta BF */
  timer_sleep_ms(20);        
  escribir(0, 0x30);
  timer_sleep_ms(5);          
  escribir(0, 0x30);
  timer_sleep_us(200);          
  escribir(0, 0x30);
  timer_sleep_us(200);      

  /* Configurar el bus de 8 bits, las dos filas y los
     caracteres de 5x8 puntos */
  orden(ORDEN_FUNCION);

  /* Configurar el estado inicial del display */
  orden(ORDEN_APAGAR);
  orden(ORDEN_BORRAR);
  orden(ORDEN_MODO);
  orden(ORDEN_ENCENDER);
}


/* Borra el contenido del LCD y sitúa el cursor al principio */
void display_borrar(void) {
  orden(ORDEN_BORRAR);
}


/* Selecciona la posición del cursor dentro del display */
void display_posicion(uint8_t fila, uint8_t columna) {
  uint8_t direccion;

  /* Comprobar que la posición pertenece a las 2 filas
     y las 16 columnas disponibles */
  if (fila > 1 || columna > 15) {
    return;
  }

  /* Calcular la dirección DDRAM correspondiente */
  direccion = columna;

  if (fila == 1) {
    direccion += DIR_FILA_2;
  }

  orden(ORDEN_DDRAM | direccion);
}


/* Escribe un carácter en la posición actual del cursor */
void display_putc(char c) {
  dato(c);
}


/* Escribe una cadena de texto carácter a carácter */
void display_print(const char* texto) {
  while (*texto != '\0') {
    display_putc(*texto);
    texto++;
  }
}


/* Escribe un número alineado a la derecha en el ancho indicado */
void display_print_num(uint16_t numero, uint8_t ancho) {
  char cifras[5];
  uint8_t n = 0;

  /* Separar las cifras empezando por las unidades */
  do {
    cifras[n] = '0' + numero % 10;
    numero /= 10;
    n++;
  } while (numero > 0);

  /* Comprobar que el número cabe en el espacio disponible */
  if (ancho < n || ancho > 5) {
    return;
  }

  /* Completar con espacios por la izquierda */
  for (uint8_t i = n; i < ancho; i++) {
    display_putc(' ');
  }

  /* Escribir las cifras desde la más significativa */
  while (n > 0) {
    n--;
    display_putc(cifras[n]);
  }
}


/* Crea un carácter personalizado a partir de un patrón de 8 filas */
void display_crear_caracter(uint8_t codigo, const uint8_t* patron) {
  /* Seleccionar la posición del carácter en la CGRAM */
  orden(ORDEN_CGRAM | ((codigo & 0x07) << 3));

  /* Escribir las ocho filas del patrón utilizando los cinco
     bits inferiores, que representan las columnas de puntos */
  for (uint8_t fila = 0; fila < 8; fila++) {
    dato(patron[fila] & 0x1F);
  }

  /* Volver a la memoria DDRAM para continuar escribiendo texto */
  orden(ORDEN_DDRAM);
}

void display_cursor(uint8_t activo) {
  if (activo) {
    orden(ORDEN_PARPADEO);
  } else {
    orden(ORDEN_ENCENDER);
  }
}