/**
 * @file sieteseg.c
 * @brief Implementación de la librería de displays de 7 segmentos.
 *
 * Controla los cuatro displays mediante multiplexación temporal.
 * Una función periódica del temporizador selecciona el display
 * que se actualiza en cada ejecución.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 19-11-2026
 */

#include <sieteseg.h>
#include <gpio.h>
#include <timer.h>

/* Puerto utilizado por los displays */
#define PORT 'T'

/* Tiempo de activación de cada display en microsegundos */
#define PERIODO 2000 

/* Factor de configuración del temporizador */
#define FACTOR 3

/* Valor utilizado para indicar que un display debe apagarse */
#define APAGADO 0xFF

/* Número de displays disponibles */
#define NUM_DISPLAYS 4

/* Array con el número inicial 1234, almacenado en orden inverso */
static uint8_t array_pasado[NUM_DISPLAYS] = {4,3,2,1}; 

/* Indica la posición del display que se actualizará */
static uint8_t bit_display_actual = 0; 


/* Actualiza un display en cada ejecución del temporizador */
static void refrescar(void) {
  /* Obtener el número que corresponde al display actual */
  uint8_t num = array_pasado[bit_display_actual] & 0x0F;
  uint8_t valor = array_pasado[bit_display_actual];

  /* Seleccionar el display que se va a encender */
  uint8_t interruptor = 1 << (
    NUM_DISPLAYS + bit_display_actual
  );
  
  /* Encender el display y enviar el número al decodificador */
  if (valor == APAGADO) {
    gpio_setPort(PORT, 0);
  } else {
    gpio_setPort(PORT, interruptor | num);
  }

  /* Pasar al siguiente display */
  bit_display_actual++;

  /* Cuando se llega al último, se vuelve al primero */
  bit_display_actual %= NUM_DISPLAYS;
}


/* Inicializa los displays y programa su refresco periódico */
void sieteSeg_init(void){
  /* Configurar los pines del puerto como salidas */
  gpio_setDDRPortAll(PORT, 1);

  /* Inicializa el temporizador */
  timer_init(FACTOR);

  /* Apaga inicialmente todos los displays */
  gpio_setPort(PORT, 0); 

  /* Programa el refresco de los displays cada 2ms */
  timer_set_periodic(PERIODO, refrescar);
}


/* Selecciona el array de dígitos que se quiere mostrar */
void sieteSeg_digitos(uint8_t array[]){
  /*uint8_t *puntero_array = array;
  if (puntero_array != 0) {
    *array_pasado = *puntero_array;
  }*/
  /* Guardar los valores para que los utilice la función de refresco */
  for (int i=0; i < NUM_DISPLAYS; i++) {
    array_pasado[i] = array[i];
  }
}


/* Convierte un número decimal en sus cuatro últimas cifras */
void sietesSeg_valor(uint16_t decimal){
  /* Separar las cifras empezando por las unidades */
  for (int i=0; i < NUM_DISPLAYS; i++) {
    array_pasado[i] = decimal % 10;
    decimal /= 10;
  }

  /* Apagar los ceros situados a la izquierda del número */
  for (int i =NUM_DISPLAYS - 1; i > 0 && array_pasado[i] == 0; i--) {
    array_pasado[i] = APAGADO;
  }
}
