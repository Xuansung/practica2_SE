/**
 * @file test_sieteseg_serial.c
 * @brief Programa de prueba interactivo de los displays de
 * 7 segmentos.
 *
 * Permite seleccionar mediante un menú por la comunicación serie
 * qué se quiere mostrar: un número, cuatro dígitos o un contador.
 *
 * Los displays continúan refrescándose mientras se espera la
 * entrada del usuario, ya que su actualización se realiza
 * mediante interrupciones.
 *
 * IMPORTANTE: la función sieteSeg_digitos() necesita recibir
 * el array de dígitos en orden inverso. La posición 0 corresponde
 * al display de la derecha (unidades) y la posición 3 al de la
 * izquierda (millares). Por tanto, si se quiere mostrar 1234,
 * hay que pasar {4, 3, 2, 1}. En la opción 2, el usuario introduce
 * los dígitos de izquierda a derecha, pero se guardan en el array
 * en orden inverso para que se muestren correctamente.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 21-11-2026
 */

#include <sieteseg.h>
#include <timer.h>

/* Periodo del contador: 500 ms, equivalente a 2 Hz */
#define CONTADOR_MS 500


/* Lee un número decimal por la comunicación serie hasta pulsar Enter.
   Solo acepta dígitos, permite borrar y comprueba el valor máximo. */
static uint16_t leer_numero(uint16_t maximo) {
  uint32_t numero;
  uint8_t cifras;
  char c;

  while (1) {
    numero = 0;
    cifras = 0;

    while (1) {
      c = serial_get();

      /* Finalizar la entrada al pulsar Enter */
      if (c == '\r' || c == '\n') {
        if (cifras > 0)
          break;
      } 
      /* Borrar el último dígito introducido */
      else if ((c == '\b' || c == 127) && cifras > 0) {
        numero /= 10;
        cifras--;
        serial_print("\b \b");
      } 
      /* Aceptar únicamente números de hasta cinco cifras */
      else if (c >= '0' && c <= '9' && cifras < 5) {
        numero = numero * 10 + (c - '0');
        cifras++;
        serial_send(c);
      }
    }

    /* Devolver el número si está dentro del rango permitido */
    if (numero <= maximo) {
      return (uint16_t) numero;
    }
    
    /* Informar al usuario si el número supera el máximo */
    serial_print("\r\n  Fuera de rango (max ");
    serial_print_dec_uint32(maximo);
    serial_print("). Otra vez: ");
  }
}


/* Opción 1: pide un número y lo muestra en los displays */
static void opcion_numero(void) {
  uint16_t n;

  serial_print("\r\n  Numero (0 - 65535): ");
  n = leer_numero(65535);

  sietesSeg_valor(n);

  serial_print("\r\n  Mostrando ");
  serial_print_dec_uint32(n);

  if (n > 9999) {
    serial_print(" (solo se ven las 4 ultimas cifras)");
  }
}


/* Opción 2: pide 4 dígitos uno a uno y los muestra en los displays.
   El usuario los escribe de izquierda a derecha (como se leen), pero
   sieteSeg_digitos() necesita el array en orden INVERTIDO.
   Por eso, el primer dígito escrito se guarda en la posición 3 y el 
   último en la posición 0. 
*/
static void opcion_digitos(void) {
  static uint8_t digitos[4];
  uint8_t i;

  /* Pedir los cuatro dígitos en el orden habitual */
  for (i = 0; i < 4; i++) {
    serial_print("\r\n  Digito ");
    serial_print_dec_uint32(i + 1);
    serial_print(" (0 - 9): ");

    /* Guardar cada dígito en la posición inversa del array */
    digitos[3 - i] = (uint8_t) leer_numero(9);
  }

  /* Pasar el array en orden inverso a la función de los displays */
  sieteSeg_digitos(digitos);

  /* Mostrar por la serial los dígitos en su orden habitual,
     recorriendo el array desde la posición 3 hasta la 0 */
  serial_print("\r\n  Mostrando ");

  for (i = 0; i < 4; i++) {
    serial_send('0' + digitos[3 - i]);
  }
}


/* Opción 3: Cuenta desde el valor inicial hasta el final a una 
   frecuencia de 2 Hz */
static void opcion_contador(void) {
  uint16_t inicio;
  uint16_t fin;
  uint16_t n;

  serial_print("\r\n  Desde (0 - 9999): ");
  inicio = leer_numero(9999);

  serial_print("\r\n  Hasta (0 - 9999): ");
  fin = leer_numero(9999);

  serial_print("\r\n  Contando... (pulsa una tecla para parar)");

  /* Eliminar una posible tecla pendiente antes de empezar */
  if (serial_receive_pending()) {
    serial_get();
  }

  n = inicio;

  while (1) {
    /* Mostrar el valor actual del contador */
    sietesSeg_valor(n);
    timer_sleep_ms(CONTADOR_MS);

    /* Comprobar si el usuario quiere detener el contador */
    if (serial_receive_pending()) {
      serial_get();
      serial_print("\r\n  Parado en ");
      serial_print_dec_uint32(n);
      return;
    }

    /* Comprobar si se ha alcanzado el valor final */
    if (n == fin) {
      serial_print("\r\n  Fin del contador");
      return;
    }

    /* Incrementar o decrementar según los valores introducidos */
    if (inicio <= fin) {
      n++;
    } else {
      n--;
    }
  }
}

/**
 * @brief Programa principal de la prueba interactiva de los displays.
 * Permite seleccionar mediante un menú qué se quiere mostrar: un número,
 * cuatro dígitos o un contador. Los displays continúan refrescándose
 * mientras se espera la entrada del usuario, ya que su actualización se
 * realiza mediante interrupciones.
 */
int main(void) {
  char opcion;

  /* Inicializar la comunicación serie y los displays */
  serial_init();
  sieteSeg_init();

  serial_print("\r\n===== Prueba interactiva de los 7 segmentos =====");

  /* Mostrar el menú hasta que termine el programa */
  while (1) {
    serial_print("\r\n\r\n--- Menu ---");
    serial_print("\r\n 1 - Mostrar un numero");
    serial_print("\r\n 2 - Mostrar 4 digitos");
    serial_print("\r\n 3 - Contador");
    serial_print("\r\nOpcion: ");

    opcion = serial_get();
    serial_send(opcion);

    /* Ejecutar la opción seleccionada */
    switch (opcion) {
      case '1': 
        opcion_numero();
        break;

      case '2':
        opcion_digitos();
        break;

      case '3':
        opcion_contador();
        break;

      default:
        serial_print("\r\n  Opcion no valida");
        break;
    }
  }
}
