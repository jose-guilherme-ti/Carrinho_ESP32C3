#include "VehicleController.h"
#include "Config.h"

// =====================================================
// Inicialização geral do veículo.
// =====================================================
void VehicleController::begin()
{
    servo.begin();
    esc.begin();
    mpu.begin();
    network.begin();
    mobile.begin(&mpu, &debugAtivo); // <-- Altere de mobile.begin() para esta linha

    Serial.println("Sistema pronto");
    Serial.println("Comandos Serial: [1]=1/43  [2]=1/24  [c]=calibrar gyro  [g]=ver config  [d]=pausar log");
}

// =====================================================
// Leitura de comandos pelo console Serial.
// =====================================================
void VehicleController::handleSerial()
{
    if (!Serial.available()) return;

    char cmd = (char)Serial.read();
    while (Serial.available()) Serial.read(); // limpa o buffer

    switch (cmd) {
        case '1':
            mpu.setPerfilEscala(43);
            break;
        case '2':
            mpu.setPerfilEscala(24);
            break;
        case 'c':
        case 'C':
            esc.stop();
            servo.setTarget(90.0f);
            servo.update();
            esc.update();
            mpu.calibrar();
            Serial.println("Gyro recalibrado!");
            break;
        case 'g':
        case 'G':
            mpu.printConfig();
            break;
        case 'd':
        case 'D':
            debugAtivo = !debugAtivo;
            Serial.printf("Log continuo: %s\n", debugAtivo ? "ATIVADO" : "PAUSADO");
            break;
        default:
            break;
    }
}

void VehicleController::update()
{
    // ==============================================
    // VERIFICA COMANDOS NO SERIAL
    // ==============================================
    handleSerial();

    // ==============================================
    // ATUALIZA FONTES DE COMANDO E SENSOR
    // ==============================================
    network.update();
    mobile.update();
    mpu.update();

    bool usandoMobile = mobile.isActive();
    bool usandoG29 = !usandoMobile && network.isConnected();

    // ==============================================
    // FAILSAFE
    // ==============================================
    if (!usandoMobile && !usandoG29)
    {
        esc.stop();
        servo.setTarget(90.0f);
    }
    else
    {
        int direcao;
        int acelerador;
        int freio;
        bool modoRe;

        if (usandoMobile)
        {
            direcao = mobile.getDirecao();
            acelerador = mobile.getAcelerador();
            freio = mobile.getFreio();
            modoRe = mobile.getRe();
        }
        else
        {
            direcao = network.getDirecao();
            acelerador = network.getAcelerador();
            freio = network.getFreio();
            modoRe = network.getRe();
            mpu.setGain(network.getGyroGain());
        }

        // ==========================================
        // DIREÇÃO + GYRO (counter-steer)
        // ==========================================
        float direcaoCorrigida = direcao;
        direcaoCorrigida -= mpu.getSteeringCorrection();
        servo.setTarget(direcaoCorrigida);

        // ==========================================
        // COMANDO DO ESC
        // ==========================================
        if (freio > 10)
        {
            esc.stop();
        }
        else if (modoRe)
        {
            esc.setTarget(-acelerador);
        }
        else
        {
            esc.setTarget(acelerador);
        }
    }

    // ==============================================
    // ATUALIZA OS ATUADORES
    // ==============================================
    servo.update();
    esc.update();
}

void VehicleController::debug()
{
    if (!debugAtivo) return;

    static unsigned long ultimoDebug = 0;

    if (millis() - ultimoDebug < INTERVALO_DEBUG) return;
    ultimoDebug = millis();

    Serial.print("Direcao: ");
    Serial.print(servo.getAngle(), 1);
    Serial.print(" | ESC: ");
    Serial.print(esc.getSpeed(), 1);
    Serial.print("% | Fonte: ");
    Serial.print(mobile.isActive() ? "CELULAR" :
                 (network.isConnected() ? "UDP(G29/PAD)" : "FAILSAFE"));
    Serial.print(" | Gain: ");
    Serial.print(mpu.getGain());
    Serial.print(" | Re: ");
    Serial.println(mobile.isActive() ?
        (mobile.getRe() ? "SIM" : "NAO") :
        (network.getRe() ? "SIM" : "NAO"));
}
