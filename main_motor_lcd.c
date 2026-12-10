/**
 * @file main_motor_lcd.c
 * @brief Programa principal de la practica 2 con el display LCD.
 *
 * Hace lo mismo que main_motor.c, pero utiliza el display LCD en
 * lugar de los displays de 7 segmentos. Integra el teclado
 * numérico, el LCD, los pulsadores y el control del motor.
 * Permite seleccionar el sentido del giro e introducir una
 * velocidad entre 0 y 100, que se muestra en el LCD a medida que
 * se escribe. Mientras el motor está en marcha, muestra las RPM
 * y el sentido real detectado con el encoder, y permite cambiar
 * el sentido y la velocidad sin pararlo.
 *
 * Por la comunicación serie se indica al usuario en cada momento
 * lo que tiene que hacer y lo que está haciendo el programa.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 09-12-2026
 */
#include <types.h>
#include <gpio.h>
#include <sys/sio.h>
#include <timer.h>
#include <lcd.h>
#include <teclado.h>
#include <motor.h>

/* Pines de los pulsadores */
#define BOTON_CONFIRMAR 2
#define BOTON_CANCELAR 3

/* Columna del LCD donde empieza la velocidad introducida */
#define COL_VELOCIDAD 11

/* Columna del LCD donde empiezan las RPM */
#define COL_RPM 5

/* Columna del LCD donde empieza el nombre del sentido */
#define COL_SENTIDO 6

/* Periodo de actualización del display (ms) */
#define REFRESCO_MS 500


/**
 * @brief Espera hasta que se suelte un pulsador.
 *
 * Comprueba el estado del pin indicado y espera mientras el
 * pulsador está presionado.
 *
 * @param pin Pin del pulsador que se quiere comprobar (0-7).
 */
void esperar_soltar(uint8_t pin) {
  while (gpio_getPin('G', pin)) {
    timer_sleep_ms(10);
  }
}


/**
 * @brief Devuelve el nombre de un sentido de giro.
 *
 * Todos los nombres ocupan 10 caracteres para que, al cambiar de
 * sentido, se sobrescriba por completo el nombre anterior.
 *
 * @param sentido PARADO, HORARIO o ANTIHORARIO.
 * @return Cadena con el nombre del sentido.
 */
const char* nombre_sentido(uint8_t sentido) {
  if (sentido == HORARIO) {
    return "Horario   ";
  }
  if (sentido == ANTIHORARIO) {
    return "Antihorar.";
  }
  return "Parado    ";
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

  /* Mostrar las opciones en el LCD */
  display_borrar();
  display_print("Sentido de giro:");
  display_posicion(1, 0);
  display_print("1=Hor  2=Antihor");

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
 * @brief Escribe la velocidad introducida en la segunda fila.
 *
 * @param numero Velocidad que se quiere mostrar (0 - 100).
 */
void mostrar_velocidad(uint16_t numero) {
  display_posicion(1, COL_VELOCIDAD);
  display_print_num(numero, 3);
  display_putc(' ');
  display_putc('%');
  display_posicion(1, COL_VELOCIDAD + 3);
}


/**
 * @brief Lee la velocidad introducida mediante el teclado.
 *
 * Permite introducir un número entre 0 y 100, que se muestra en el
 * LCD a medida que se escribe, borrar el último dígito con la
 * tecla # y confirmar la velocidad con el pulsador.
 *
 * @param velocidad Puntero donde se guarda la velocidad introducida.
 * @param sentido Puntero al sentido de giro seleccionado.
 * @return 1 si se confirma la velocidad y 0 si se cancela.
 */
uint8_t leer_velocidad(uint8_t* velocidad, uint8_t* sentido) {
  /* Explicar al usuario qué tiene que hacer */
  serial_print("\r\n\r\nIntroduce la velocidad (0 - 100).");
  serial_print("\r\n  # = Borrar el ultimo digito");
  serial_print("\r\n  Confirmar = Aplicar la velocidad");
  serial_print("\r\n  Cancelar = Descartar los cambios");

  /* Mostrar el sentido elegido y la velocidad, empezando en 0 */
  display_borrar();
  display_print("Sent: ");
  display_print(nombre_sentido(*sentido));
  display_posicion(1, 0);
  display_print("Velocidad:");

  uint16_t numero = 0;
  uint8_t digitos = 0;
  mostrar_velocidad(numero);
  display_cursor(1);
  while (1) {
    /* Abandonar si se pulsa cancelar */
    if (gpio_getPin('G', BOTON_CANCELAR)) {
      esperar_soltar(BOTON_CANCELAR);
      serial_print("\r\nVelocidad cancelada.");
      display_cursor(0);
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
        display_cursor(0);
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

        /* Actualizar la velocidad mostrada en el LCD */
        mostrar_velocidad(numero);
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
      mostrar_velocidad(numero);
      serial_print("\r\nVelocidad: ");
      serial_print_dec_uint32(numero);
    }
  }
}


/**
 * @brief Prepara la pantalla del motor en marcha.
 *
 * Escribe los textos fijos. Los valores los actualiza
 * mostrar_motor() sin borrar la pantalla, para evitar parpadeos.
 */
void pantalla_marcha(void) {
  display_borrar();
  display_print("Real:");
  display_posicion(1, 0);
  display_print("RPM:");
}


/**
 * @brief Muestra el sentido real y las RPM en el LCD.
 *
 * El sentido aparece en la primera fila y las RPM en la segunda.
 * A diferencia de los 7 segmentos, no hay límite de 999 RPM.
 *
 * @param rpm Velocidad actual del motor en revoluciones por minuto.
 * @param sentido Sentido de giro detectado por el encoder.
 */
void mostrar_motor(uint16_t rpm, uint8_t sentido) {
  display_posicion(0, COL_SENTIDO);
  display_print(nombre_sentido(sentido));
  display_posicion(1, COL_RPM);
  display_print_num(rpm, 5);
}


/**
 * @brief Programa principal de control del motor con el LCD.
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
  serial_print("\r\n\r\n===== Control del motor (LCD) =====");

  /* Sin los 7 segmentos hay que inicializar aquí el temporizador,
         antes que el LCD y el motor, que lo utilizan */
  timer_init(3);

  /* Inicializar el LCD y el teclado */
  display_init();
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
    pantalla_marcha();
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
          serial_print("\r\nSe mantiene la configuracion anterior.");
        }

        /* Volver a la pantalla del motor en marcha */
        pantalla_marcha();
      }

      /* Actualizar el display si ha pasado el tiempo de refresco */
      if (timer_get_ms() - ultima_actualizacion >= REFRESCO_MS) {
        ultima_actualizacion = timer_get_ms();
        
        /* Obtener las RPM y el sentido detectado */
        uint16_t rpm;
        uint8_t sentido_real;
        motor_get_rpm(&rpm, &sentido_real);

        /* Mostrar los datos en el LCD */
        mostrar_motor(rpm, sentido_real);
      }
    }
  }
}