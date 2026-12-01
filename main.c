/**
 * @file main.c
 * @brief Programa principal de la practica 2.
 *        Este programa integra el teclado numérico, los displays de 7
 *        segmentos, los pulsadores y el control del motor.
 *        Permite seleccionar el sentido del giro, introducir una
 *        velocidad entre 0 y 100 y controlar el funcionamiento del motor.
 *        Mientras el motor está en marcha, muestra las RPM y el sentido
 *        detectado con el encoder.
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 01-12-2026
 */
#include <types.h>
#include <gpio.h>
#include <timer.h>
#include <sieteseg.h>
#include <teclado.h>
#include <motor.h>

/* Pines de los pulsadores */
#define BOTON_CONFIRMAR 2
#define BOTON_CANCELAR 3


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
 * La tecla 1 selecciona el sentido horario y la tecla 2 selecciona el 
 * sentido antihorario. Si se pulsa cancelar, se abandona la introducción.
 *
 * @param sentido Puntero donde se guarda el sentido seleccionado.
 * @return 1 si se selecciona un sentido y 0 si se cancela.
 */
uint8_t leer_sentido(uint8_t* sentido) {
  char tecla;

  while (1) {
    /* Comprobar si se ha pulsado cancelar*/
    if (gpio_getPin('G', BOTON_CANCELAR)) {
      esperar_soltar(BOTON_CANCELAR);
      return 0;
    }

    /* Esperar una tecla para maximo 50 ms*/
    tecla = teclado_getch_timeout(50);

    /* La tecla 1 selecciona el sentido horario */
    if (tecla == '1') {
      *sentido = HORARIO;
      return 1;
    }

    /* La tecla 2 selecciona el sentido antihorario */
    if (tecla == '2') {
      *sentido = ANTIHORARIO;
      return 1;
    }
  }
}


/**
 * @brief Lee la velocidad introducida mediante el teclado.
 *
 * Permite introducir un numero entre 0 y 100, borrar el ultimo dígito 
 * con la tecla # y confirmar la velocidad con el pulsador.
 *
 * @param velocidad Puntero donde se guarda la velocidad introducida.
 * @return 1 si se confirma la velocidad y 0 si se cancela.
 */
uint8_t leer_velocidad(uint8_t* velocidad) {
  char tecla;
  uint16_t numero = 0;
  uint8_t digitos = 0;
  uint16_t nuevo_numero;

  /* Mostrar un 0 en los displays al empezar */
  sietesSeg_valor(0);

  while (1) {
    /* Abandonar si se pulsa cancelar */
    if (gpio_getPin('G', BOTON_CANCELAR)) {
      esperar_soltar(BOTON_CANCELAR);
      return 0;
    }

    /* Comprobar si se ha pulsado confirmar */
    if (gpio_getPin('G', BOTON_CONFIRMAR)) {
      esperar_soltar(BOTON_CONFIRMAR);

      /* Solo aceptar el numero si se ha introducido al menos un dígito */
      if (digitos > 0) {
        *velocidad = numero;
        return 1;
      }
    }

    tecla = teclado_getch_timeout(50);

    /* Comprobar si se ha introducido un número */
    if (tecla >= '0' && tecla <= '9') {
      /* Permitir introducir tres cifras como máximo */
      if (digitos < 3) {
        /* Añadir el nuevo dígito al número anterior */
        nuevo_numero = numero * 10 + (tecla - '0');

        /* La velocidad no puede ser mayor que 100 */
        if (nuevo_numero <= 100) {
          numero = nuevo_numero;
          digitos++;
          
          /* Actualizar el valor mostrado */
          sietesSeg_valor(numero);
        }
      }
    }

    /* La tecla # permite borrar el último dígito */
    if (tecla == '#' && digitos > 0) {
      numero = numero / 10;
      digitos--;

      /* Mostrar el número después de borrar */
      sietesSeg_valor(numero);
    }
  }
}


/**
 * @brief Muestra el sentido y las RPM en los cuatro displays.
 *
 * Utiliza el display de la izquierda para indicar el sentido y los tres 
 * restantes para mostrar las revoluciones por minuto.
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
 * velocidad de giro. Una vez arrancado el motor, muestra continuamente 
 * las RPM y el sentido detectado hasta que se pulsa el boton de cancelar.
 *
 * @return 0 al finalizar el programa.
 */
int main(void) {
  uint8_t sentido;
  uint8_t velocidad;
  uint8_t sentido_real;
  uint16_t rpm;

  /* Inicializar los displays y el teclado */
  sieteSeg_init();
  teclado_init();

  /* Inicializar el control del motor */
  motor_init();

  /* Configurar los dos pulsadores como entradas */
  gpio_setDDRPin('G', BOTON_CONFIRMAR, 0);
  gpio_setDDRPin('G', BOTON_CANCELAR, 0);

  while (1) {
    /* Asegurarnos que el motor está parado */
    motor_parar();

    /* Mostrar cero mientras esperamos una nueva configuración */
    sietesSeg_valor(0);

    /* Seleccionar el sentido del giro */
    if (!leer_sentido(&sentido)) {
      continue;
    }

    /* Introducir la velocidad deseada */
    if (!leer_velocidad(&velocidad)) {
      continue;
    }

    /* Arrancar el motor con los valores introducidos */
    motor_girar(sentido, velocidad);

    /* Mientras el motor funciona, actualizamos la información */
    while(1) {
      /* Si se pulsa cancelar, paramos el motor */
      if (gpio_getPin('G', BOTON_CANCELAR)) {
        esperar_soltar(BOTON_CANCELAR);
        motor_parar();
        break;
      }

      /* Obtener las RPM y el sentido detectado */
      motor_get_rpm(&rpm, &sentido_real);

      /* Mostrar los datos en los displays */
      mostrar_motor(rpm, sentido_real);

      /* Esperar 100 ms antes de volver a actualizar */
      timer_sleep_ms(100);
    }
  }
  return 0;
}
