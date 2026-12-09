/**
 * @file main_motor.c
 * @brief Programa principal de la practica 2.
 *
 * Integra el teclado numérico, los displays de 7 segmentos, los
 * pulsadores y el control del motor. Permite seleccionar el sentido
 * del giro, introducir una velocidad entre 0 y 100 y controlar el
 * funcionamiento del motor. Mientras el motor está en marcha, muestra
 * las RPM y el sentido detectado con el encoder.
 *
 * Por la comunicación serie se indica al usuario en cada momento lo
 * que tiene que hacer y lo que está haciendo el programa.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 01-12-2026
 */
#include <types.h>
#include <gpio.h>
#include <sys/sio.h>
#include <timer.h>
#include <sieteseg.h>
#include <teclado.h>
#include <motor.h>

/* Pines de los pulsadores */
#define BOTON_CONFIRMAR 2
#define BOTON_CANCELAR 3

/* Tiempo de refresco en milisegundos */
#define REFRESCO_MS 500


/**
 * @brief Espera hasta que se suelte un pulsador.
 *
 * Comprueba el estado del pin indicado y espera mientras el pulsador
 * está presionado.
 *
 * @param pin Pin del pulsador que se quiere comprobar (0-7).
 */
void esperar_soltar(uint8_t pin) {
  while (gpio_getPin('G', pin)) {
    timer_sleep_ms(10);
  }
}


/**
 * @brief Lee el sentido de giro mediante el teclado.
 *
 * La tecla 1 selecciona el sentido horario y la tecla 2 el sentido
 * antihorario. Si se pulsa cancelar, se abandona la introducción.
 *
 * @param sentido Puntero donde se guarda el sentido seleccionado.
 * @return 1 si se selecciona un sentido y 0 si se cancela.
 */
uint8_t leer_sentido(uint8_t* sentido) {
  /* Explicar al usuario qué tiene que hacer */
  serial_print("\r\n\r\nSelecciona el sentido de giro:");
  serial_print("\r\n  1 = Horario");
  serial_print("\r\n  2 = Antihorario");
  serial_print("\r\nPulsa cancelar para volver al inicio.");

  while (1) {
    /* Comprobar si se ha pulsado cancelar */
    if (gpio_getPin('G', BOTON_CANCELAR)) {
      esperar_soltar(BOTON_CANCELAR);
      serial_print("\r\nSeleccion cancelada.");
      return 0;
    }

    /* Esperar una tecla durante 50 ms como máximo */
    char tecla = teclado_getch_timeout(50);

    /* La tecla 1 selecciona el sentido horario */
    if (tecla == '1') {
      *sentido = HORARIO;
      serial_print("\r\nSentido elegido: horario");
      return 1;
    }

    /* La tecla 2 selecciona el sentido antihorario */
    if (tecla == '2') {
      *sentido = ANTIHORARIO;
      serial_print("\r\nSentido elegido: antihorario");
      return 1;
    }
  }
}


/**
 * @brief Lee la velocidad introducida mediante el teclado.
 *
 * Permite introducir un número entre 0 y 100, borrar el último
 * dígito con la tecla # y confirmar la velocidad con el pulsador.
 *
 * @param velocidad Puntero donde se guarda la velocidad introducida.
 * @param sentido Puntero al sentido de giro seleccionado.
 * @return 1 si se confirma la velocidad y 0 si se cancela.
 */
uint8_t leer_velocidad(uint8_t* velocidad, uint8_t* sentido) {
  uint16_t numero = 0;
  uint8_t numero_array[4];
  numero_array[3] = *sentido;
  uint8_t digitos = 0;

  /* Explicar al usuario qué tiene que hacer */
  serial_print("\r\n\r\nIntroduce la velocidad (0 - 100).");
  serial_print("\r\n  # = Borrar el ultimo digito");
  serial_print("\r\n  Confirmar = Aplicar la velocidad");
  serial_print("\r\n  Cancelar = Descartar los cambios");

  /* Mostrar un 0 en los displays al empezar */
  numero_array[0] = 0;
  numero_array[1] = 0;
  numero_array[2] = 0;
  numero_array[3] = *sentido;

  sieteSeg_digitos(numero_array);

  while (1) {
    /* Abandonar si se pulsa cancelar */
    if (gpio_getPin('G', BOTON_CANCELAR)) {
      esperar_soltar(BOTON_CANCELAR);
      serial_print("\r\nVelocidad cancelada.");
      return 0;
    }

    /* Comprobar si se ha pulsado confirmar */
    if (gpio_getPin('G', BOTON_CONFIRMAR)) {
      esperar_soltar(BOTON_CONFIRMAR);

      /* Solo aceptar el número si se ha introducido algún dígito */
      if (digitos > 0) {
        *velocidad = numero;
        serial_print("\r\nVelocidad confirmada: ");
        serial_print_dec_uint32(numero);
        return 1;
      }
      serial_print("\r\nIntroduce al menos un digito.");
    }

    /* Esperar una tecla durante 50 ms como máximo */
    char tecla = teclado_getch_timeout(50);

    /* Comprobar si se ha introducido un número */
    if (tecla >= '0' && tecla <= '9' && digitos < 3) {
      /* Añadir el nuevo dígito al número anterior */
      uint16_t nuevo_numero = numero * 10 + (tecla - '0');

      /* La velocidad no puede ser mayor que 100 */
      if (nuevo_numero <= 100) {
        numero = nuevo_numero;
        digitos++;

        /* Actualizar las tres posiciones de la velocidad.
           La posición 3 guarda el sentido elegido. */
        uint8_t aux = numero;
        for (int i = 0; i < 3; i++) {
          numero_array[i] = aux % 10;
          aux /= 10; 
        }
        sieteSeg_digitos(numero_array);
        serial_print("\r\nVelocidad: ");
        serial_print_dec_uint32(numero);
      } else {
        serial_print("\r\nLa velocidad maxima es 100.");
      }
    }

    /* La tecla # permite borrar el último dígito */
    if (tecla == '#' && digitos > 0) {
      numero = numero / 10;
      digitos--;

      /* Mostrar el número después de borrar */
      uint8_t aux = numero;
      for (int i = 0; i < 3; i++) {
        numero_array[i] = aux % 10;
        aux /= 10; 
      }
      sieteSeg_digitos(numero_array);
      serial_print("\r\nVelocidad: ");
      serial_print_dec_uint32(numero);
    }

  }
}


/**
 * @brief Muestra el sentido y las RPM en los cuatro displays.
 *
 * Utiliza el display de la izquierda para indicar el sentido y los
 * tres restantes para mostrar las revoluciones por minuto.
 *
 * @param rpm Velocidad actual del motor en revoluciones por minuto.
 * @param sentido Sentido de giro detectado por el encoder.
 */
void mostrar_motor(uint16_t rpm, uint8_t sentido) {
  uint8_t digitos[4];

  /* Limitar la velocidad mostrada a 999 RPM */
  if (rpm > 999) {
    rpm = 999;
  }

  /* Separar las cifras de las RPM */
  digitos[0] = rpm % 10;
  digitos[1] = (rpm / 10) % 10;
  digitos[2] = (rpm / 100) % 10;

  /* El display de la izquierda muestra el sentido */
  digitos[3] = sentido;

  /* Actualizar los cuatro displays */
  sieteSeg_digitos(digitos);
}


/**
 * @brief Programa principal de control del motor.
 *
 * Inicializa los componentes y permite seleccionar el sentido y la
 * velocidad de giro. Una vez arrancado el motor, muestra
 * continuamente las RPM y el sentido detectado hasta que se pulsa
 * el botón de cancelar.
 *
 */
int main(void) {
  /* Inicializar la comunicación serie */
  serial_init();
  serial_print("\r\n\r\n===== Control del motor =====");

  /* Inicializar los displays y el teclado */
  sieteSeg_init();
  teclado_init();

  /* Inicializar el control del motor */
  motor_init();

  /* Configurar los dos pulsadores como entradas */
  gpio_setDDRPin('G', BOTON_CONFIRMAR, 0);
  gpio_setDDRPin('G', BOTON_CANCELAR, 0);

  serial_print("\r\nSistema inicializado.");

  while (1) {
    /* Asegurarse de que el motor está parado */
    motor_parar();

    /* Mostrar cero mientras se espera una nueva configuración */
    sietesSeg_valor(0);

    /* Seleccionar el sentido del giro */
    uint8_t sentido;
    if (!leer_sentido(&sentido)) {
      continue;
    }

    /* Introducir la velocidad deseada */
    uint8_t velocidad;
    if (!leer_velocidad(&velocidad, &sentido)) {
      continue;
    }

    /* Arrancar el motor con los valores introducidos */
    motor_girar(sentido, velocidad);
    serial_print("\r\n\r\n===== MOTOR EN MARCHA =====");
    serial_print("\r\nSe puede cambiar la configuracion:");
    serial_print("\r\n  1 = Horario");
    serial_print("\r\n  2 = Antihorario");
    serial_print("\r\nDespues introduce la nueva velocidad");
    serial_print("\r\ny pulsa confirmar para aplicarla.");
    serial_print("\r\nPulsa cancelar para parar el motor.");

    /* Instante de la última actualización del display */
    uint32_t ultima_actualizacion = timer_get_ms();

    /* Mientras el motor funciona, actualizar la información */
    while (1) {
      /* Si se pulsa cancelar, parar el motor */
      if (gpio_getPin('G', BOTON_CANCELAR)) {
        esperar_soltar(BOTON_CANCELAR);
        motor_parar();
        serial_print("\r\nMotor parado.");
        break;
      }

      /* Comprobar si se quiere cambiar la configuración */
      char tecla = teclado_getch_timeout(50);

      if (tecla == '1' || tecla == '2') {
        uint8_t nuevo_sentido;
        uint8_t nueva_velocidad;

        if (tecla == '1') {
          nuevo_sentido = HORARIO;
        } else {
          nuevo_sentido = ANTIHORARIO;
        }

        serial_print("\r\n\r\n===== CAMBIO DE CONFIGURACION =====");

        if (nuevo_sentido == HORARIO) {
          serial_print("\r\nNuevo sentido: Horario");
        } else {
          serial_print("\r\nNuevo sentido: Antihorario");
        }

        /* Introducir la velocidad nueva */
        if (leer_velocidad(&nueva_velocidad, &nuevo_sentido)) {
          /* Aplicar los valores nuevos al motor */
          sentido = nuevo_sentido;
          velocidad = nueva_velocidad;
          motor_girar(sentido, velocidad);

          serial_print("\r\nNueva configuracion aplicada.");
          serial_print("\r\nSentido: ");

          if (sentido == HORARIO) {
            serial_print("Horario");
          } else {
            serial_print("Antihorario");
          }

          serial_print("\r\nVelocidad: ");
          serial_print_dec_uint32(velocidad);
          serial_print(" %");
        } else {
          /* Mantener la configuración anterior */
          serial_print("\r\nCambio cancelado.");
          serial_print("\r\nSe mantiene la configuración anterior.");
        }
      }

      /* Actualizar el display si ha pasado el tiempo de refresco */
      if (timer_get_ms() - ultima_actualizacion >= REFRESCO_MS) {
        ultima_actualizacion = timer_get_ms();

        /* Obtener las RPM y el sentido detectado */
        uint16_t rpm;
        uint8_t sentido_real;
        motor_get_rpm(&rpm, &sentido_real);

        /* Mostrar los datos en los displays */
        mostrar_motor(rpm, sentido_real);
      }
    }
  }
}
