/**
 * @file motor.c
 * @brief Implementación de la librería de control del motor.
 *
 * Controla el motor mediante dos canales PWM y obtiene información
 * sobre su velocidad y sentido de giro utilizando un encoder.
 *
 * @author Alba Hidalgo Martín
 * @author Xuan Sun
 * @author Juhi Kamal Chatani Mansukhani
 * @date 01-12-2026
 */
#include <motor.h>

/* Canales PWM utilizados */
#define CANAL_IZQ 0
#define CANAL_DER 1

/* Configuración de la señal PWM */
#define PWM_PRESCALER 3
#define PWM_PASOS 249

/* Pines del encoder */
#define PUERTO_OA 'G'
#define PUERTO_OB 'G'
#define PIN_OA 0
#define PIN_OB 1

/* Guarda el último sentido de giro solicitado */
static uint8_t sentido_actual = PARADO;

/* Variables compartidas con las interrupciones del encoder */
static volatile uint32_t t_oa;
static volatile uint32_t t_ob;
static volatile uint8_t b_visto;
static volatile uint8_t periodos;
static volatile uint8_t a_mayor;
static volatile uint8_t a_menor;

/* Guarda el instante de la última medición de RPM */
static uint32_t ultima_medicion;


/* Registra el instante en el que se produce un cambio en la señal B */
static void flancob(char puerto, uint8_t pin){ 
  (void)puerto;
  (void)pin;

  t_ob = timer_get_us();
  b_visto = 1;
}


/* Compara los tiempos entre las señales A y B para detectar el sentido */
static void flancoa(char puerto, uint8_t pin){
  (void)puerto;
  (void)pin;

  uint32_t ahora = timer_get_us();

  /* Comprobar si previamente se ha detectado un cambio en la señal B*/
  if (b_visto) {
    uint32_t a = t_ob - t_oa;
    uint32_t b = ahora - t_ob;

    /* Comparar los intervalos para determinar el sentido de giro */
    if (a > 0) {
      if (a > b) {
        a_mayor++;
      } else {
        a_menor++;
      }
    }

    /* Contar el número de periodos detectados */
    periodos++;
  }

  /* Preparar la siguiente medición */
  b_visto = 0;
  t_oa = ahora;
}


/* Inicializa los canales PWM y las señales del encoder */
void motor_init(void) {
  /* Configurar los canales PWM de forma independiente */
  pwm_set_mode(0, 0);
  pwm_set_alignment(0);

  /* Configurar el reloj y la polaridad de los canales */
  pwm_set_clock(CANAL_DER, PWM_PRESCALER, 0, 0);
  pwm_set_clock(CANAL_IZQ, PWM_PRESCALER, 0, 0);

  pwm_set_polarity(CANAL_DER, 1);
  pwm_set_polarity(CANAL_IZQ, 1);

  /* Establecer el periodo y dejar inicialmente el motor parado */
  pwm_set_period_state(CANAL_DER, PWM_PASOS);
  pwm_set_period_state(CANAL_IZQ, PWM_PASOS);

  pwm_chg_duty_percent(CANAL_DER, 0);
  pwm_chg_duty_percent(CANAL_IZQ, 0);

  /* Habilitar los dos canales PWM */
  pwm_enable_chanel(CANAL_DER, 1);
  pwm_enable_chanel(CANAL_IZQ, 1);

  sentido_actual = PARADO;
  
  /* Configurar los pines del encoder como entradas */
  gpio_setDDRPin(PUERTO_OA, PIN_OA, 0);
  gpio_setDDRPin(PUERTO_OB, PIN_OB, 0);

  /* Registrar las funciones que atienden los cambios del encoder */
  gpio_handler(PUERTO_OA, PIN_OA, flancoa);
  gpio_handler(PUERTO_OB, PIN_OB, flancob);

  /* Guarda el instante inicial para calcular las RPM */
  ultima_medicion = timer_get_ms();
}


/* Detiene el motor poniendo a cero los dos canales PWM */
void motor_parar(void){
  pwm_chg_duty_percent(CANAL_DER, 0);
  pwm_chg_duty_percent(CANAL_IZQ, 0);
  sentido_actual = PARADO;
}


/* Controla el sentido y la velocidad de giro del motor */
void motor_girar(uint8_t sentido, uint8_t velocidad){
  if (velocidad > 100) {
    velocidad = 100;
  }

  /* Detener el motor antes de cambiar el sentido de giro */
  if ((sentido != PARADO) && (sentido != sentido_actual)) {
    motor_parar();
    timer_sleep_ms(100);
  }

  /* Activar el canal correspondiente al sentido solicitado */
  if (sentido == HORARIO) {
    pwm_chg_duty_percent(CANAL_IZQ, 0);
    pwm_chg_duty_percent(CANAL_DER, velocidad);
  } else if (sentido == ANTIHORARIO) {
    pwm_chg_duty_percent(CANAL_DER, 0);
    pwm_chg_duty_percent(CANAL_IZQ, velocidad);
  } else {
    /* Si se solicita parar, desactivar ambos canales */
    motor_parar();
  }

  /* Actualizar el sentido solicitado */
  sentido_actual = sentido;
}


/* Calcula las RPM y el sentido de giro a partir de los datos del encoder */
void motor_get_rpm(uint16_t *rpm, uint8_t *sentido){
  uint16_t rpm_local = 0;
  uint8_t sentido_local = PARADO;

  /* Copiar los contadores y reiniciarlos sin interrupciones intermedias */
  unsigned short mascara = lock();

  uint8_t periodos_local = periodos;
  uint8_t a_mayor_local = a_mayor;
  uint8_t a_menor_local = a_menor;
  uint32_t ahora = timer_get_ms();

  periodos = 0;
  a_mayor = 0;
  a_menor = 0;

  restore(mascara);

  /* Calcular el tiempo transcurrido desde la última medición */
  uint32_t ms = ahora - ultima_medicion;
  ultima_medicion = ahora;
  /* Calcular las RPM si se han recibido pulsos y ha pasado tiempo */
  if (periodos_local > 0 && ms > 0) {
    /* Determinar el sentido según los intervalos registrados */
    if (a_mayor_local > a_menor_local) {
      sentido_local = HORARIO;
    } else if (a_menor_local > a_mayor_local) {
      sentido_local = ANTIHORARIO;
    } else {
      sentido_local = PARADO;
    }

    /* Calcular las revoluciones por minuto */
    rpm_local = (uint32_t)periodos_local * (60000 / 4) / ms;
  }

  /* Devolver los resultados mediante los punteros */
  *rpm = rpm_local;
  *sentido = sentido_local;
}
