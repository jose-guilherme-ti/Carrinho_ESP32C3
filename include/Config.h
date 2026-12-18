#ifndef CONFIG_H
#define CONFIG_H

#include "secrets.h"


// ---------- Wi-Fi / UDP ----------
#define UDP_PORT      4210

// ---------- Controle pelo celular ----------
#define MOBILE_HTTP_PORT      80
#define TEMPO_MOBILE_FAILSAFE 500

// ========================================
// PINOS
// ========================================
#define SERVO_PIN     5
#define ESC_PIN       6
#define MPU_SDA_PIN   8
#define MPU_SCL_PIN   9

// ========================================
// MPU6050 / GYRO estilo DasMikro V5
// ========================================
// true = usa o MPU6050 para counter-steer (drift)
#define MPU_ATIVADO   true

// Ganho padrão 0–100 (V5 costuma andar ~60–70 em micro)
#define GYRO_GAIN_DEFAULT     80

// Inverte o sentido do counter-steer se estiver errado
#define GYRO_INVERT           false

// Zona morta no gyro.z (rad/s) — reduz jitter parado
#define GYRO_DEADZONE         0.03f

// EPA: correção máxima aplicada na direção (graus)
#define GYRO_MAX_CORRECTION   30.0f

// Retorno da correção: maior = volta mais rápido ao zero
// V5 tem lado "fast return" e "slow return" no dial
#define GYRO_RETURN_RATE      8.0f

// Termo integral leve (anti-spin sustentado); 0 = desliga
#define GYRO_I_GAIN           0.15f
#define GYRO_I_LIMIT          10.0f

// ========================================
// SERVO
// ========================================
#define SERVO_FREQ        50
#define SERVO_RESOLUTION  14
#define SERVO_MIN_US      500
#define SERVO_MAX_US      2400
#define SERVO_CENTER_OFFSET -13
#define SERVO_INVERTIDO     true

// ========================================
// ESC
// ========================================
// ========================================
// DRIVER MOSFET (SI2300 - SOMENTE FRENTE)
// ========================================
#define ESC_FREQ          20000  // 20 kHz (silencioso e ideal para MOSFET)
#define ESC_RESOLUTION    10     // 10 bits (0 a 1023)
#define ESC_REVERSE_US      1000
#define ESC_NEUTRAL_US      1500
#define ESC_FORWARD_US      2000
#define ESC_DEADZONE        3

// ========================================
// SEGURANÇA / DEBUG
// ========================================
#define TEMPO_FAILSAFE    500
#define INTERVALO_DEBUG   200

#endif
