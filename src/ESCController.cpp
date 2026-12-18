#include "ESCController.h"
#include "Config.h"

#define MAX_DUTY ((1 << ESC_RESOLUTION) - 1)

void ESCController::begin()
{
    Serial.println("[MOSFET] Inicializando driver SI2300...");

    bool ok = ledcAttach(
        ESC_PIN,
        ESC_FREQ,
        ESC_RESOLUTION
    );

    if (!ok) {
        Serial.println("[MOSFET] ERRO: ledcAttach falhou!");
        return;
    }

    velocidadeAtual = 0.0f;
    velocidadeAlvo = 0.0f;
    estado = NEUTRO;

    ledcWrite(ESC_PIN, 0);
    Serial.println("[MOSFET] Pronto (PWM 20kHz)");
}

void ESCController::setTarget(float velocidade)
{
    velocidadeAlvo = constrain(velocidade, -100.0f, 100.0f);
}

void ESCController::stop()
{
    velocidadeAlvo = 0.0f;
    velocidadeAtual = 0.0f;
    ledcWrite(ESC_PIN, 0);
}

void ESCController::update()
{
    // Como é somente para frente, ignora valores negativos ou dentro da zona morta
    if (velocidadeAlvo <= ESC_DEADZONE) {
        velocidadeAtual = 0.0f;
        ledcWrite(ESC_PIN, 0);
        return;
    }

    velocidadeAtual = velocidadeAlvo;

    // Converte 0-100% diretamente para o duty cycle do MOSFET (0 a 1023)
    uint32_t duty = map((int)velocidadeAtual, 0, 100, 0, MAX_DUTY);
    ledcWrite(ESC_PIN, duty);
}

float ESCController::getSpeed()
{
    return velocidadeAtual;
}
