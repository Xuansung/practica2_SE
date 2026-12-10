/**
 * @file pot_sieteseg.c
 * @brief Programa de prueba del potenciómetro y los displays.
 *
 * Lee el valor de un potenciómetro mediante el conversor A/D y lo 
 * representa en los displays de 7 segmentos. También muestra por la 
 * comunicación serie los valores que cambian.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 26-11-2026
 */

#include <types.h>
#include <sys/interrupts.h>
#include <sys/sio.h>
#include <ad.h>
#include <timer.h>
#include <sieteseg.h>

/* Configuración del conversor A/D y del potenciómetro */
#define CONVERSOR    0
#define CANAL_POT    0
#define RESOLUCION   10 
#define MUESTREO     16

/* Tiempo entre lecturas para facilitar la visualización */
#define REFRESCO_MS  500   


int main(void) {
  uint16_t valor;
  uint16_t valor_anterior = 0;   

  /* Inicializar la comunicación serie y los displays */
  serial_init();
  sieteSeg_init();    
  
  /* Configurar el conversor A/D */
  ad_set_start_pin(CONVERSOR, CANAL_POT);
  ad_set_conversion_resolution(CONVERSOR, RESOLUCION);
  ad_set_justification(CONVERSOR, 1);
  ad_set_sample_time(CONVERSOR, MUESTREO);
  ad_set_number_of_conversions(CONVERSOR, 1);
  ad_set_channel_mode(CONVERSOR, 0);       
  ad_set_continuous_conversion(CONVERSOR, 1);  

  /* Iniciar las conversiones del canal seleccionado */
  ad_start_conversion(CONVERSOR);

  /* Mostrar información sobre la configuración utilizada */
  serial_print("\r\n===== Potenciometro -> 7 segmentos =====");
  serial_print("\r\nConversor ");
  serial_print_dec_uint32(CONVERSOR);
  serial_print(", canal ");
  serial_print_dec_uint32(CANAL_POT);
  serial_print(", resolucion 10 bits (0 - 1023)\r\n");

  while (1) {
    /* Esperar a que termine la conversión y leer el resultado */
    ad_wait_to_finish(CONVERSOR);
    valor = ad_return_value(CONVERSOR);

    /* Representar el valor obtenido en los displays */
    sietesSeg_valor(valor);

    /* Mostrarlo por la serial solo si ha cambiado */
    if (valor != valor_anterior) {
      serial_print("  Valor = ");
      serial_print_dec_uint16(valor);
      serial_print("      \r");
      
      valor_anterior = valor;
    }

    /* Esperar antes de realizar la siguiente actualización */
    timer_sleep_ms(REFRESCO_MS);
  }
}
