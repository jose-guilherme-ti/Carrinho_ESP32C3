#ifndef MPU_CONTROLLER_H
#define MPU_CONTROLLER_H

#include <Arduino.h>

// =====================================================
// MPUController — counter-steer estilo DasMikro V5
// =====================================================
// - Ganho 0–100 (botões do TX / pacote G: / setGain)
// - EPA (GYRO_MAX_CORRECTION)
// - Invert (GYRO_INVERT)
// - Retorno amortecido (GYRO_RETURN_RATE)
// - Integral leve opcional
// =====================================================
class MPUController {
private:
    bool disponivel = false;
    float gyroZOffset = 0.0f;
    float correcaoDirecao = 0.0f;
    float integral = 0.0f;
    int gain = 60;  // Ganho 0–100 (V5 costuma andar ~60–70 em micro) 
    unsigned long lastUpdateMs = 0;

    int escalaAtual = 43;
    float deadzone = 0.04f;
    float maxCorrection = 35.0f;
    float returnRate = 20.0f;
    float iGain = 0.03f;
    float iLimit = 5.0f;

public:
    void begin();
    void update();
    void calibrar();
    void setPerfilEscala(int escala); // 43 ou 24
    void setCustomParams(int g, float retRate, float ig, float epa);
    void printConfig();

    bool isAvailable();
    float getSteeringCorrection();
    void setGain(int g);
    void adjustGain(int delta);
    int getGain() const;

    int getEscala() const { return escalaAtual; }
    float getReturnRate() const { return returnRate; }
    float getIGain() const { return iGain; }
    float getMaxCorrection() const { return maxCorrection; }
};

#endif
