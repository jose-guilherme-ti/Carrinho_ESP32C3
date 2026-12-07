#include "MPUController.h"
#include "Config.h"

#include <Wire.h>
#include <Preferences.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

static Adafruit_MPU6050 mpu;
static Preferences mpuPrefs;

void MPUController::begin()
{
    disponivel = false;
    correcaoDirecao = 0.0f;
    integral = 0.0f;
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
    mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);

    calibrar();
    printConfig();
}

void MPUController::setPerfilEscala(int escala)
{
    if (escala == 24) {
        escalaAtual   = 24;
        gain          = 70;
        deadzone      = 0.025f;
        maxCorrection = 40.0f;
        returnRate    = 14.0f;
        iGain         = 0.10f;
        iLimit        = 10.0f;
    } else {
        escalaAtual   = 43;
        gain          = 60;
        deadzone      = 0.04f;
        maxCorrection = 35.0f;
        returnRate    = 20.0f;
        iGain         = 0.03f;
        iLimit        = 5.0f;
    }

    integral = 0.0f;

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
    Serial.printf(" PERFIL GYRO ATIVO: 1/%d (DasMikro V5)\n", escalaAtual);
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

    float rate = g.gyro.z - gyroZOffset;
    if (GYRO_INVERT) {
        rate = -rate;
    }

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

    float taxaResposta = (fabsf(target) > fabsf(correcaoDirecao))
                         ? max(returnRate, 25.0f)
                         : returnRate;

    const float alpha = constrain(taxaResposta * dt, 0.0f, 1.0f);
    correcaoDirecao += (target - correcaoDirecao) * alpha;
}

bool MPUController::isAvailable() { return disponivel; }
float MPUController::getSteeringCorrection() { return correcaoDirecao; }
void MPUController::setGain(int g) { gain = constrain(g, 0, 100); }
void MPUController::adjustGain(int delta) { setGain(gain + delta); }
int MPUController::getGain() const { return gain; }
