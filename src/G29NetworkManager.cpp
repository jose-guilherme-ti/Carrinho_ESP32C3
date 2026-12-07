#include "G29NetworkManager.h"

// =====================================================
// Conecta o ESP32-C3 ao roteador Wi-Fi (STA) e cria
// a rede direta para o controle físico (AP).
// =====================================================
void G29NetworkManager::connectWiFi()
{
    Serial.println();
    Serial.println("================================");
    Serial.println("Configurando rede (AP + STA)...");

    // Modo híbrido: cria rede própria E conecta no roteador
    WiFi.mode(WIFI_AP_STA);
    WiFi.setSleep(false);
    WiFi.setTxPower(WIFI_POWER_15dBm);

    // Cria a rede direta do carrinho (IP padrão: 192.168.4.1)
    WiFi.softAP("CarrinhoRC_AP", "12345678");
    Serial.print("AP Direto ativo: CarrinhoRC_AP | IP: ");
    Serial.println(WiFi.softAPIP());

    WiFi.disconnect();
    delay(100);

    if (!configureStaticIP())
    {
        Serial.println("ERRO: Falha ao configurar IP estatico!");
    }

    Serial.println("Conectando ao Wi-Fi do roteador...");
    Serial.print("SSID: ");
    Serial.println(WIFI_SSID);
    Serial.print("IP fixo STA configurado: ");
    Serial.println(WIFI_STATIC_IP);

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

// =====================================================
// Inicializa Wi-Fi e servidor UDP.
// =====================================================
void G29NetworkManager::begin()
{
    connectWiFi();

    // Inicia o UDP imediatamente (escuta tanto no AP 192.168.4.1 quanto no STA 192.168.0.115)
    if (udp.begin(UDP_PORT))
    {
        udpIniciado = true;
        Serial.print("UDP iniciado na porta: ");
        Serial.println(UDP_PORT);
    }
    else
    {
        Serial.println("ERRO: nao foi possivel iniciar UDP");
    }

    // Aguarda inicialmente alguns segundos pela conexão com o roteador (G29/Celular).
    unsigned long inicio = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - inicio < 8000)
    {
        delay(500);
        Serial.print(".");
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("Wi-Fi roteador conectado!");
        Serial.print("IP STA do ESP32-C3: ");
        Serial.println(WiFi.localIP());

        // Anuncia o IP estático na rede do roteador para atualizar a tabela ARP
        if (udpIniciado)
        {
            IPAddress broadcastIP = WiFi.localIP();
            broadcastIP[3] = 255;
            for (int i = 0; i < 3; i++) {
                udp.beginPacket(broadcastIP, UDP_PORT);
                udp.write((const uint8_t*)"PING", 4);
                udp.endPacket();
                delay(20);
            }
        }
    }
    else
    {
        Serial.println("Roteador offline - operando via AP direto (192.168.4.1).");
        Serial.println("O sistema continuara tentando conectar ao roteador em segundo plano.");
    }
}

// =====================================================
// Tenta reconectar caso o ESP32 perca a conexão STA.
// =====================================================
void G29NetworkManager::reconnectWiFi()
{
    if (WiFi.status() == WL_CONNECTED)
    {
        return;
    }

    if (millis() - ultimaTentativaWiFi < INTERVALO_RECONEXAO)
    {
        return;
    }

    ultimaTentativaWiFi = millis();

    Serial.println("Tentando reconectar ao roteador (STA)...");

    WiFi.disconnect();
    delay(100);

    if (!configureStaticIP())
    {
        Serial.println("ERRO: Falha ao configurar IP estatico!");
    }

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

// =====================================================
// Configura os parâmetros de IP estático (STA).
// =====================================================
bool G29NetworkManager::configureStaticIP()
{
    return WiFi.config(
        WIFI_STATIC_IP,
        WIFI_GATEWAY,
        WIFI_SUBNET,
        WIFI_DNS1,
        WIFI_DNS2);
}

// =====================================================
// Processa Wi-Fi e novos pacotes UDP.
// =====================================================
void G29NetworkManager::update()
{
    // Tenta reconectar ao roteador em segundo plano, SEM travar o AP direto!
    if (WiFi.status() != WL_CONNECTED)
    {
        reconnectWiFi();
    }

    // Garante que o socket UDP esteja ativo
    if (!udpIniciado)
    {
        if (udp.begin(UDP_PORT))
        {
            udpIniciado = true;
            Serial.print("UDP iniciado na porta: ");
            Serial.println(UDP_PORT);
        }
        else
        {
            return;
        }
    }

    // =================================================
    // PROCURA NOVOS PACOTES UDP (AP e STA)
    // =================================================
    int packetSize = udp.parsePacket();

    if (packetSize > 0)
    {
        int len = udp.read(packetBuffer, sizeof(packetBuffer) - 1);

        if (len <= 0)
        {
            return;
        }

        packetBuffer[len] = '\0';

        int s = 90;
        int a = 0;
        int f = 0;
        int r = 0;
        int g = gyroGain;

        int resultado = sscanf(
            packetBuffer,
            "S:%d,A:%d,F:%d,R:%d,G:%d",
            &s, &a, &f, &r, &g);

        if (resultado < 4) {
            resultado = sscanf(
                packetBuffer,
                "S:%d,A:%d,F:%d,R:%d",
                &s, &a, &f, &r);
        }

        if (resultado < 4) {
            Serial.print("Pacote invalido: ");
            Serial.println(packetBuffer);
            return;
        }

        direcao = constrain(s, 0, 180);
        acelerador = constrain(a, 0, 100);
        freio = constrain(f, 0, 100);
        re = constrain(r, 0, 1);
        if (resultado >= 5) {
            gyroGain = constrain(g, 0, 100);
        }

        ultimoPacote = millis();
        static unsigned long lastRxLog = 0;
        if (millis() - lastRxLog > 500) {
            lastRxLog = millis();
            Serial.printf("UDP RX: %s  (de %s)\n", packetBuffer, udp.remoteIP().toString().c_str());
        }
    }
}

// =====================================================
// Verifica se a comunicação UDP (G29 ou Controle) está ativa.
// =====================================================
bool G29NetworkManager::isConnected()
{
    if (!udpIniciado)
    {
        return false;
    }

    return (millis() - ultimoPacote) < TEMPO_FAILSAFE;
}

int G29NetworkManager::getDirecao()
{
    return direcao;
}

int G29NetworkManager::getAcelerador()
{
    return acelerador;
}

int G29NetworkManager::getFreio()
{
    return freio;
}

bool G29NetworkManager::isWiFiConnected()
{
    return WiFi.status() == WL_CONNECTED;
}

bool G29NetworkManager::getRe()
{
    return re == 1;
}

int G29NetworkManager::getGyroGain()
{
    return gyroGain;
}
