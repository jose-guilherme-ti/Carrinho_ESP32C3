#include "MPUController.h"
#include "Config.h"

#include <Wire.h>
#include <Preferences.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

static Adafruit_MPU6050 mpu;
static Preferences mpuPrefs;
static float rateFiltrado = 0.0f; // Filtro anti-vibração da fita dupla-face

void MPUController::begin()
{
    disponivel = false;
    correcaoDirecao = 0.0f;
    integral = 0.0f;
    rateFiltrado = 0.0f;
    lastUpdateMs = millis();

    // Carrega o último perfil salvo na NVS (padrão: 1/43)
    mpuPrefs.begin("mpucfg", true);
    int salvo = mpuPrefs.getInt("escala", 43);
    mpuPrefs.end();
    setPerfilEscala(salvo);

    if (!MPU_ATIVADO) {
        Serial.println("MPU6050 desativado");
        return;
    }

    Wire.begin(MPU_SDA_PIN, MPU_SCL_PIN);

    if (!mpu.begin()) {
        Serial.println("ERRO: MPU6050 nao encontrado");
        return;
    }

    disponivel = true;

    mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
    mpu.setGyroRange(MPU6050_RANGE_1000_DEG);
    // Filtro de hardware de 10Hz: bloqueia vibração mecânica das engrenagens e da fita dupla-face
    mpu.setFilterBandwidth(MPU6050_BAND_10_HZ);

    calibrar();
    printConfig();
}

void MPUController::setPerfilEscala(int escala)
{
    if (escala == 24) {
        escalaAtual   = 24;
        gain          = 65;
        deadzone      = 0.04f;
        maxCorrection = 38.0f;
        returnRate    = 10.0f;
        iGain         = 0.05f;
        iLimit        = 8.0f;
    } else {
        // Perfil 1/43 calibrado para fita dupla-face + servo 4.3g (sem wobble)
        escalaAtual   = 43;
        gain          = 45;
        deadzone      = 0.14f;  // Ignora balanço da fita em linha reta
        maxCorrection = 30.0f;  // Mantém ângulo completo para segurar o drift
        returnRate    = 6.5f;   // Suaviza o movimento para evitar oscilação esquerda-direita
        iGain         = 0.0f;   // Desligado para não "caçar" o centro na reta
        iLimit        = 0.0f;
    }

    integral = 0.0f;
    rateFiltrado = 0.0f;

    mpuPrefs.begin("mpucfg", false);
    mpuPrefs.putInt("escala", escalaAtual);
    mpuPrefs.end();

    printConfig();
}

void MPUController::setCustomParams(int g, float retRate, float ig, float epa)
{
    gain          = constrain(g, 0, 100);
    returnRate    = constrain(retRate, 1.0f, 35.0f);
    iGain         = constrain(ig, 0.0f, 0.50f);
    maxCorrection = constrain(epa, 5.0f, 60.0f);
    integral      = 0.0f;
    printConfig();
}

void MPUController::printConfig()
{
    Serial.println();
    Serial.println("========================================");
    Serial.printf(" PERFIL GYRO ATIVO: 1/%d (Suavizado)\n", escalaAtual);
    Serial.printf(" Gain: %d | ReturnRate: %.1f | EPA: +-%.0f\n",
                  gain, returnRate, maxCorrection);
    Serial.printf(" Deadzone: %.3f | I_Gain: %.2f | I_Limit: %.1f\n",
                  deadzone, iGain, iLimit);
    Serial.println(" Comandos Serial: [1]=1/43  [2]=1/24  [c]=calibrar  [g]=status  [d]=log");
    Serial.println("========================================");
}

void MPUController::calibrar()
{
    const int amostras = 300;
    float soma = 0.0f;

    Serial.println("Calibrando MPU6050 - mantenha parado");
    delay(800);

    for (int i = 0; i < amostras; i++) {
        sensors_event_t a, g, temp;
        mpu.getEvent(&a, &g, &temp);
        soma += g.gyro.z;
        delay(3);
    }

    gyroZOffset = soma / amostras;
    integral = 0.0f;
    correcaoDirecao = 0.0f;
    rateFiltrado = 0.0f;
}

void MPUController::update()
{
    if (!MPU_ATIVADO || !disponivel) {
        correcaoDirecao = 0.0f;
        return;
    }

    const unsigned long now = millis();
    float dt = (now - lastUpdateMs) / 1000.0f;
    lastUpdateMs = now;
    if (dt <= 0.0f || dt > 0.1f) {
        dt = 0.02f;
    }

    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    float rateBruto = g.gyro.z - gyroZOffset;
    if (GYRO_INVERT) {
        rateBruto = -rateBruto;
    }

    // Filtro passa-baixa (EMA): elimina o tremor da fita dupla-face
    rateFiltrado += (rateBruto - rateFiltrado) * 0.25f;

    float rate = rateFiltrado;
    if (fabsf(rate) < deadzone) {
        rate = 0.0f;
    }

    const float gScale = constrain(gain, 0, 100) / 100.0f;
    float target = rate * (180.0f / PI) * gScale * 0.35f;

    if (iGain > 0.0f) {
        integral += rate * dt * iGain * gScale * 10.0f;
        integral = constrain(integral, -iLimit, iLimit);
        if (rate == 0.0f) {
            integral *= 0.80f;
            if (fabsf(integral) < 0.2f) integral = 0.0f;
        }
        target += integral;
    }

    target = constrain(target, -maxCorrection, maxCorrection);

    // Resposta progressiva (sem o tranco forçado de 25.0f na entrada)
    float taxaResposta = (fabsf(target) > fabsf(correcaoDirecao))
                         ? (returnRate * 1.6f)
                         : returnRate;

    const float alpha = constrain(taxaResposta * dt, 0.0f, 1.0f);
    correcaoDirecao += (target - correcaoDirecao) * alpha;
}

bool MPUController::isAvailable() { return disponivel; }
float MPUController::getSteeringCorrection() { return correcaoDirecao; }
void MPUController::setGain(int g) { gain = constrain(g, 0, 100); }
void MPUController::adjustGain(int delta) { setGain(gain + delta); }
int MPUController::getGain() const { return gain; }
