#ifndef G29_NETWORK_MANAGER_H
#define G29_NETWORK_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include "Config.h"

// =====================================================
// G29NetworkManager
// =====================================================
//
// Conecta o ESP32-C3 ao roteador Wi-Fi e recebe pacotes
// UDP enviados pelo programa Python.
//
// Formato esperado:
//
// S:90,A:50,F:0,R:1,G:65
//
// S = direção (0 a 180)
// A = acelerador (0 a 100)
// F = freio (0 a 100)
// R = modo ré (0 ou 1)
// G = ganho do gyro (0 a 100), opcional
// =====================================================

class G29NetworkManager
{
private:


WiFiUDP udp;

char packetBuffer[128];

// Últimos comandos válidos recebidos.
int direcao = 90;
int acelerador = 0;
int freio = 0;
int re = 0;

int gyroGain = 65;

// Momento do último pacote válido.
unsigned long ultimoPacote = 0;

// Controle da tentativa de reconexão Wi-Fi.
unsigned long ultimaTentativaWiFi = 0;

static constexpr unsigned long
    INTERVALO_RECONEXAO = 5000;

bool udpIniciado = false;

void connectWiFi();
void reconnectWiFi();
bool configureStaticIP();


public:


void begin();
void update();

bool isConnected();

int getDirecao();
int getAcelerador();
int getFreio();

// Retorna true quando o botão de ré está ativo.
bool getRe();

    // Ganho do gyro 0–100 (campo G do pacote UDP).
    int getGyroGain();

bool isWiFiConnected();


};

#endif
