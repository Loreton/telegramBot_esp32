//
// updated by ...: Loreto Notarantonio
// Date .........: 04-03-2026 10.38.50
//

#ifdef  __ln_MAIN_TEST_MODULE__
const char* mainLogPrefix = "MAIN:";

// #include <ssid_credentials_esp32.h>

#define __I_AM_MAIN_CPP__
#include "lnLogger_Class.h"
#include "lnWiFiManager.h"
#include "lnTimeClock.h"
#include "lnTimeScheduler.h"
#include "lnTelegramSendHTTP.h"

// =============================
// = WIFI and Telegram Credentials
// =============================
#include <orto_esp32_credentials.h>
const char* ssid      = casetta_ssid;
const char* password  = casetta_password;
const char* BOT_TOKEN = lnesp32orto_bot_token;
const char* channel   = lnesp32orto_bot_name;




// ===== Whitelist in Flash =====
const int64_t allowedIDs[] = { nLoreto_ChatID, nLoreto_ChatID };


// Variabili di stato
#define BUTTON_PIN 19
bool    canUseNetwork = false;


// istanze
lnWiFiManagerNB wifiManager;
lnTimeClock     timeClock;
lnTimeScheduler timeSched(&timeClock); // passa la classe
lnTelegramSendHTTP tgHTTP;

// ================  CALLBACKs START ===============================
// #########################################################
// # --- WIFI-CALLBACK
// #########################################################
void onConnectionChanged(bool connected) {
    static uint8_t disconnection_counter=0;
    canUseNetwork = connected;

    if (connected) {
        disconnection_counter=0;
        lnLOG_NOTIFY("%s Rete ripristinata. Avvio servizi...", mainLogPrefix);
    } else {
        disconnection_counter++;
        lnLOG_ERROR("%s Connessione persa. Servizi in pausa. (disconnection_counter: %d)", mainLogPrefix, disconnection_counter);
        lnLOG_WARNING("%s Free heap: %d", mainLogPrefix, ESP.getFreeHeap());
    }
    if (disconnection_counter > 10) {
        lnLOG_WARNING("%s Disconnessioni totali: %d memory: %d", mainLogPrefix, disconnection_counter, ESP.getFreeHeap());
        ESP.restart();
    }
}



// #########################################################
// # --- lnTimeClock-CALLBACK
// #########################################################
bool fOnHour=false;
void onHourCB() {
    lnLOG_INFO("Nuova ora!");
    fOnHour=true;
}

bool fOnMinute=false;
void onMinuteCB() {
    lnLOG_INFO("Nuova minuto!");
    fOnMinute=true;
}
// ================  CALLBACKs END =================================




// #########################################################
// #    WiFi setup
// #########################################################
void testTelegram(bool isNetworkActive) {
    tgHTTP.clearMessage();

    tgHTTP.addTime("<b>Orto_ESP32</b> - ", "\n");
    tgHTTP.addString("PC relay: <b>OFF</b>\n");
    tgHTTP.addString("PC status: <b>OFF</b>\n");
    tgHTTP.addString("PUMP status: <b>OFF</b>\n");
    tgHTTP.addFormattedString("<b>ESP32</b> - %s %d", "ciao", 54);

    if (tgHTTP.sendHTTP(isNetworkActive)) {
        lnLOG_SUCCESS("%s Messaggio inviato con successo!", mainLogPrefix);
    } else {
        lnLOG_ERROR("%s Invio messaggio fallito.", mainLogPrefix);
    }

}


// #########################################################
// #    WiFi setup
// #########################################################
void wifiInit() {
    // - prima dell'init()
    for (int8_t i = 0; i < loretoNetworksCount; i++) {
        wifiManager.addSSID(loretoNetworks[i].ssid, loretoNetworks[i].password);
    }

    wifiManager.setConnectionCallback(onConnectionChanged);
    wifiManager.init(8); // rssiGap di 8dB

    // 2. Lanciamo la prima scansione manuale
    wifiManager.startScan();
}


// #########################################################
// #    WiFi check
// #########################################################
void wifiCheck(bool isNetReady) {
    static int8_t wifiRetryCounter = 0;
    // --- Tentare il rescan dopo un timeout ---
    if (isNetReady) {
        wifiRetryCounter=0;
    }
    else {
        lnLOG_NOTIFY("%s WiFi giù, attendo stabilità prima di scansionare... (wifiRetryCounter: %d)", mainLogPrefix, wifiRetryCounter);
        wifiManager.startScan();
        wifiRetryCounter++;
    }

    if (wifiRetryCounter > 10) {
        lnLOG_WARNING("%s tentativi totali: %d memory: %d", mainLogPrefix, wifiRetryCounter, ESP.getFreeHeap());
        ESP.restart();
    }
}



// #########################################################
// #    S E T U P
// #########################################################
void setup() {
    // setCpuFrequencyMhz(240); // Assicurati che l'ESP32 sia al massimo della potenza
    Serial.begin(115200);
    lnLog.init(128, 25);  // line_buffer_len, filename_buffer_len

    // Configura il PIN di test
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    wifiInit();

    // supponiamo WiFi già gestito altrove
    timeClock.begin();



    timeSched.onHour(onHourCB);
    timeSched.onMinute(onMinuteCB);
    tgHTTP.init(BOT_TOKEN, allowedIDs[0], HTML_PARSE_MODE);
}




//#########################################################
//#    L O O P
//#########################################################
void loop() {
    static uint32_t lastRetryTime = 0;
    static int8_t wifiRetryCounter = 0;

    uint32_t now = millis(); // 'static' non serve qui se lo assegni ogni volta

    now = millis();

    timeSched.update();

    wifiManager.update();
    bool isNetReady = wifiManager.isConnected();

    timeClock.update(isNetReady);
    bool isTimeOK = timeClock.isTimeValid();



    if (fOnMinute) {
        lnLOG_INFO("minuto process started!");
        lnLOG_DEBUG("%s free memory: %d - isNetReady: %d - isTimeValid: %d", mainLogPrefix, ESP.getFreeHeap(), isNetReady, isTimeOK );

        wifiCheck(isNetReady);

        testTelegram(isNetReady);

        fOnMinute=false;
        lnLOG_INFO("minuto process completed!");
    }

    // --- TEST DISCONNESSIONE MANUALE ---
    if (digitalRead(BUTTON_PIN) == LOW && isNetReady) {
        if (wifiManager.isConnected()) {
            wifiManager.disconnect();
            delay(500); // Debounce brutale per il test
        }
    }



}




#endif