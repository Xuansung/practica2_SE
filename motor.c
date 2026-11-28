#include <motor.h>

#define CANAL_IZQ    0
#define CANAL_DER    1
#define PWM_PRESCALER 3
#define PWM_PASOS     249
#define PUERTO_OA 'G'
#define PUERTO_OB 'G'
#define PIN_OA  0
#define PIN_OB  1

static uint8_t sentido_actual = PARADO;
static volatile uint32_t t_oa;
static volatile uint32_t t_ob;
static volatile uint8_t b_visto;
static volatile uint8_t periodos;
static volatile uint8_t a_mayor;
static volatile uint8_t a_menor;
static uint32_t ultima_medicion;

void flancob(char puerto, uint8_t pin){ 
  t_ob = timer_get_us();
  b_visto = 1;
}

void flancoa(char puerto, uint8_t pin){
  uint32_t ahora = timer_get_us();
  if (b_visto) {
    uint32_t a = t_ob - t_oa;
    uint32_t b = ahora - t_ob;
    if (a > 0) {
      if (a > b) {
        a_mayor++;
      } else {
        a_menor++;
      }
    }
    periodos++;
  }
  b_visto = 0;
  t_oa = ahora;
}
void motor_init(void) {
  // Configurar la PWM: canales 0 y 1 independientes, alineados a la izquierda
  pwm_set_mode(0, 0);
  pwm_set_alignment(0);
  // Configurar los canales de la PWM a 4 kHz, activo a alta y al 0 %
  pwm_set_clock(CANAL_DER, PWM_PRESCALER, 0, 0);
  pwm_set_clock(CANAL_IZQ, PWM_PRESCALER, 0, 0);
  pwm_set_polarity(CANAL_DER, 1);
  pwm_set_polarity(CANAL_IZQ, 1);
  pwm_set_period_state(CANAL_DER, PWM_PASOS);
  pwm_set_period_state(CANAL_IZQ, PWM_PASOS);
  pwm_chg_duty_percent(CANAL_DER, 0);
  pwm_chg_duty_percent(CANAL_IZQ, 0);
  pwm_enable_chanel(CANAL_DER, 1);
  pwm_enable_chanel(CANAL_IZQ, 1);
  sentido_actual = PARADO;
  // Pines de entrada para OA y OB
  gpio_setDDRPin(PUERTO_OA, PIN_OA, 0);
  gpio_setDDRPIN(PUERTO_OB,PIN_OB, 0);
  // Una interrupcion por flanco en cada uno
  gpio_handler(PUERTO_OA,PIN_OA, flancoa);
  gpio_handler(PUERTO_OB,PIN_OB, flancob);
  ultima_medicion = timer_get_ms();
}

void motor_parar(void){
  pwm_chg_duty_percent(CANAL_DER, 0);
  pwm_chg_duty_percent(CANAL_IZQ, 0);
  sentido_actual = PARADO;
}

void motor_girar(uint8_t sentido, uint8_t velocidad){
  if (velocidad > 100) {
    velocidad = 100;
  }
  if ((sentido != PARADO) && (sentido != sentido_actual)) {
    motor_parar();
    timer_sleep_ms(100);
  }
  if (sentido == HORARIO) {
    pwm_chg_duty_percent(CANAL_IZQ, 0);
    pwm_chg_duty_percent(CANAL_DER, velocidad);
  } else if (sentido == ANTIHORARIO) {
    pwm_chg_duty_percent(CANAL_DER, 0);
    pwm_chg_duty_percent(CANAL_IZQ, velocidad);
  } else {
    motor_parar();
  }
  sentido_actual = sentido;
}

void motor_get_rpm(uint16_t *rpm, uint8_t *sentido){
  uint16_t rpm_local = 0;
  uint8_t sentido_local = PARADO;

  // Copiar y poner a cero sin que entre una interrupción a medias
  unsigned short mascara = lock();
  uint8_t periodos_local = periodos;
  uint8_t a_mayor_local = a_mayor;
  uint8_t a_menor_local = a_menor;
  uint32_T ahora = timer_get_ms();
  periodos = 0;
  a_mayor = 0;
  a_menor = 0;
  restore(mascara);
  uint32_t ms = ahora - ultima_medicion;
  ultima_medicion = ahora;
  if (periodos_local > 0 && ms > 0) {
    if (a_mayor_local > a_menor_local) {
      sentido_local = HORARIO;
    } else if (a_menor_local > a_mayor_local) {
      sentido_local = ANTIHORARIO;
    } else {
      sentido_local = PARADO;
    }
    rpm_local = (uint32_t)periodos_local * (60000 / 4) / ms;
  }
  *rpm = rpm_local;
  *sentido = sentido_local;
}
