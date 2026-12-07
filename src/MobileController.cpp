#include "MobileController.h"
#include "MobileWebUI.h" // <-- Importa o HTML separado!
#include <WiFi.h>

// =====================================================
// PÁGINA WEB DO CONTROLE MOBILE + CONFIGURAÇÕES GYRO V5
// =====================================================


MobileController::MobileController() : server(MOBILE_HTTP_PORT) {}

void MobileController::begin(MPUController* mpu, bool* debugFlag)
{
    mpuRef = mpu;
    debugRef = debugFlag;

    server.on("/", HTTP_GET, [this]() { handleRoot(); });
    server.on("/command", HTTP_GET, [this]() { handleCommand(); });
    server.on("/stop", HTTP_POST, [this]() { handleStop(); });
    server.on("/status", HTTP_GET, [this]() { handleStatus(); });
    server.on("/config", HTTP_GET, [this]() { handleConfigGet(); });
    server.on("/set_config", HTTP_GET, [this]() { handleConfigSet(); });

    server.begin();

    Serial.print("[MOBILE] Controle web iniciado na porta ");
    Serial.println(MOBILE_HTTP_PORT);
    Serial.println("[MOBILE] Acesse http://192.168.0.115 ou http://192.168.4.1");
}

void MobileController::update()
{
    server.handleClient();
}

bool MobileController::isActive()
{
    if (!paginaAberta) return false;
    return (millis() - ultimoComando) < TEMPO_MOBILE_FAILSAFE;
}

int MobileController::getDirecao() { return direcao; }
int MobileController::getAcelerador() { return acelerador; }
int MobileController::getFreio() { return freio; }
bool MobileController::getRe() { return re; }

void MobileController::handleRoot()
{
    acelerador = 0;
    freio = 0;
    re = false;
    server.send_P(200, "text/html; charset=utf-8", MOBILE_PAGE);
}

void MobileController::handleCommand()
{
    if (!server.hasArg("s") || !server.hasArg("a") ||
        !server.hasArg("f") || !server.hasArg("r")) {
        server.send(400, "text/plain", "Comando invalido");
        return;
    }

    direcao = constrain(server.arg("s").toInt(), 0, 180);
    acelerador = constrain(server.arg("a").toInt(), 0, 100);
    freio = constrain(server.arg("f").toInt(), 0, 100);
    re = server.arg("r").toInt() != 0;

    if (freio > 0) acelerador = 0;

    paginaAberta = true;
    ultimoComando = millis();

    server.send(200, "text/plain", "OK");
}

void MobileController::handleStop()
{
    direcao = 90;
    acelerador = 0;
    freio = 0;
    re = false;
    paginaAberta = false;
    server.send(200, "text/plain", "STOP");
}

void MobileController::handleStatus()
{
    String resposta = isActive() ? "MOBILE" : "INACTIVE";
    server.send(200, "text/plain", resposta);
}

void MobileController::handleConfigGet()
{
    if (!mpuRef) {
        server.send(500, "application/json", "{}");
        return;
    }

    char json[160];
    snprintf(json, sizeof(json),
             "{\"scale\":%d,\"gain\":%d,\"ret\":%.1f,\"ig\":%.2f,\"epa\":%.0f,\"log\":%s}",
             mpuRef->getEscala(),
             mpuRef->getGain(),
             mpuRef->getReturnRate(),
             mpuRef->getIGain(),
             mpuRef->getMaxCorrection(),
             (debugRef && *debugRef) ? "true" : "false");

    server.send(200, "application/json", json);
}

void MobileController::handleConfigSet()
{
    if (mpuRef) {
        if (server.hasArg("scale")) {
            mpuRef->setPerfilEscala(server.arg("scale").toInt());
        }
        else if (server.hasArg("gain") && server.hasArg("ret") &&
                 server.hasArg("ig") && server.hasArg("epa")) {
            mpuRef->setCustomParams(
                server.arg("gain").toInt(),
                server.arg("ret").toFloat(),
                server.arg("ig").toFloat(),
                server.arg("epa").toFloat()
            );
        }
        else if (server.hasArg("cal")) {
            mpuRef->calibrar();
        }
    }

    if (debugRef && server.hasArg("toggle_log")) {
        *debugRef = !(*debugRef);
        Serial.printf("Log continuo: %s\n", *debugRef ? "ATIVADO" : "PAUSADO");
    }

    server.send(200, "text/plain", "OK");
}
