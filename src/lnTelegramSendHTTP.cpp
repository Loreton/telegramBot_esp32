//
// updated by ...: Loreto Notarantonio
// Date .........: 04-03-2026 10.38.50
//

#include <HTTPClient.h>
#include "lnTelegramSendHTTP.h"
#include <lnLogger_Class.h>


const char* tghLogPrefix = "HTTP:";

HTTPClient http;
telegramBuffers_t tgMessage; // crea un'instanza di struct ed un pointer
telegramBuffers_t *tg = &tgMessage; // crea un'instanza di struct ed un pointer



lnTelegramSendHTTP::lnTelegramSendHTTP() {}
const char*  parserMode[] PROGMEM = {"", "HTML", "MARKDOWN"};

char tempBuffer[MAX_TELEGRAM_MESSAGE_SIZE];

// #######################################################################
// # init
// #######################################################################
void lnTelegramSendHTTP::init(const char* token, int64_t chatId, ParserMode parseMode) {
    m_token = token;
    m_chatId = chatId;
    clearMessage();
    m_parseMode = parserMode[parseMode];

}



// #######################################################################
// # clear inpu message buffer
// #######################################################################
void lnTelegramSendHTTP::clearMessage(void) {
    tg->msg[0] = '\0';
    tg->pos = 0;
}


// #######################################################################
// # add "HH:MM:SS"
// #######################################################################
void lnTelegramSendHTTP::addTime(const char *prefix, const char *suffix) {
    struct tm timeinfo;
    if(!getLocalTime(&timeinfo)){
      addString("TIME_ERROR"); // Fallback in caso di errore
      return;
    }

    // prendiamo il tempo;
    snprintf(m_timeStamp, sizeof(m_timeStamp), "%02d:%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    addFormattedString("%s%s%s", prefix, m_timeStamp, suffix);
}



// #######################################################################
// # stringa in formato printf()
// #######################################################################
void lnTelegramSendHTTP::addFormattedString(const char* format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(tempBuffer, sizeof(tempBuffer), format, args); // snprintf() scrive al massimo n-1 caratteri più il terminatore nul (\0) in dest.
    va_end(args);

    // strcat(tg->msg, tempBuffer);
    uint16_t max_size = MAX_TELEGRAM_MESSAGE_SIZE - tg->pos;
    tg->pos += snprintf(tg->msg + tg->pos, max_size, "%s", tempBuffer);
    lnLOG_DEBUG("pos: %d msg: %s", tg->pos, tg->msg);
}

// #######################################################################
// # aggiunge una linea in formato HTML quindi aggiunge uno %0a finale
// # forse posso eliminarla mettendo lo '\n' nella addString()
// #######################################################################
void lnTelegramSendHTTP::startNewMessage(const char* format, ...) {
    clearMessage();
    va_list args;
    va_start(args, format);
    vsnprintf(tempBuffer, sizeof(tempBuffer), format, args); // snprintf() scrive al massimo n-1 caratteri più il terminatore nul (\0) in dest.
    va_end(args);

    uint16_t max_size = MAX_TELEGRAM_MESSAGE_SIZE - tg->pos;
    tg->pos += snprintf(tg->msg + tg->pos, max_size, "%s", tempBuffer);
    lnLOG_DEBUG("pos: %d msg: %s", tg->pos, tg->msg);
}




// #######################################################################
// # stringa
// #######################################################################
void lnTelegramSendHTTP::addString(const char* text) {
    uint16_t max_size = MAX_TELEGRAM_MESSAGE_SIZE - tg->pos;
    tg->pos += snprintf(tg->msg + tg->pos, max_size, "%s", text);
    lnLOG_DEBUG("pos: %d msg: %s", tg->pos, tg->msg);
}








// #######################################################################
// # prima dell'invio passa il messaggio alla urlencode per convertice caratteri speciali
// # comunque ripulisce il messaggio     tg->msg[0] = '\0';
// #######################################################################
bool lnTelegramSendHTTP::sendHTTP(bool isNetworkActive, int64_t chat_id, const char* msg) {
    if (!isNetworkActive) {
        lnLOG_WARNING("%snetwork not available, msg not sent");
        return false;
    }

    if (chat_id == 0) chat_id = m_chatId;
    if (!msg) msg = tgMessage.msg;

    bool fStatus=false;

    // --- HTTPClient http;
    const char* parseMode="HTML";

    // --- encode message
    urlEncode(msg, tg->encoded);

    // --- Costruisce l'URL completo con tutti i parametri
    const char *urlFormat = "https://api.telegram.org/bot%s/sendMessage?chat_id=%lld&parse_mode=%s&text=%s";

    // --- snprintf() scrive al massimo n-1 caratteri più il terminatore nul (\0) in dest.
    snprintf(tg->fullMsg, sizeof(tg->fullMsg), urlFormat, m_token, chat_id, parseMode, tg->encoded);

    lnLOG_DEBUG("%sSending msg: [%ld]: %s", tghLogPrefix, strlen(tg->fullMsg), tg->fullMsg);

    http.begin(tg->fullMsg);
    int httpResponseCode = http.GET();
    const char* statusMsg;
    http.end();
    tg->msg[0] = '\0'; // clear message

    // lnLOG_INFO("%s [http code: %d]", tghLogPrefix, httpResponseCode);

    switch (httpResponseCode) {
        // Informational responses (100 – 199)
        // Successful responses (200 – 299)
        // Redirection messages (300 – 399)
        // Client error responses (400 – 499)
        // Server error responses (500 – 599)

        case 200 ...299:
            lnLOG_SUCCESS("%s [%d] - Send OK", tghLogPrefix, httpResponseCode);
            fStatus=true;
            statusMsg = nullptr;
            break;

        case 300 ...399:
            // lnLOG_INFO("[%d] - Redirect....????", httpResponseCode);
            statusMsg = "Redirect....????";
            fStatus=true;
            break;

        case 400 ...499:
            // lnLOG_ERROR("[%d] - Bad Request! Client Error URL: %s (size: %ld)", httpResponseCode, tg->fullMsg, strlen(tg->fullMsg));
            statusMsg = "Bad Request! Client Error";
            break;

        case 500 ...599:
            // lnLOG_ERROR("[%d] - Bad Request! Server Error URL: %s (size: %ld)", httpResponseCode, tg->fullMsg, strlen(tg->fullMsg));
            statusMsg = "Bad Request! Server Error";
            break;

        default:
            // lnLOG_ERROR("[%d] - Send ERROR! URL: %s (size: %ld)", httpResponseCode, tg->fullMsg, strlen(tg->fullMsg));
            statusMsg = "Send ERROR!";
            break;
    }

    if (statusMsg) {
        lnLOG_ERROR("%s sendHTTP: rcode: %d - msg: %s URL: %s (size: %ld)", tghLogPrefix, httpResponseCode, statusMsg, tg->fullMsg, strlen(tg->fullMsg));
    }



    return fStatus;
}




// ##########################################################################################################################################
// | Carattere                   | Escape C/C++ | Decimale | Esadecimale | URL encoding                                                     |
// | --------------------------- | ------------ | -------- | ----------- | ---------------------------------------------------------------- |
// | **NUL**                     | `\0`         | 0        | 00          | `%00`                                                            |
// | **TAB**                     | `\t`         | 9        | 09          | `%09`                                                            |
// | **LF** (line feed, newline) | `\n`         | 10       | 0A          | `%0A`                                                            |
// | **CR** (carriage return)    | `\r`         | 13       | 0D          | `%0D`                                                            |
// | **SPACE**                   | `' '`        | 32       | 20          | `%20` *(oppure `+` solo in `application/x-www-form-urlencoded`)* |
// | **"** (doppio apice)        | `\"`         | 34       | 22          | `%22`                                                            |
// | **'** (apice singolo)       | `'`          | 39       | 27          | `%27`                                                            |
// | **/** (slash)               | `/`          | 47       | 2F          | `%2F`                                                            |
// | **\\** (backslash)          | `\\`         | 92       | 5C          | `%5C`                                                            |
// ##########################################################################################################################################
uint16_t lnTelegramSendHTTP::urlEncode(const char* src, char* dest) {
    uint16_t urlEncode_len;
    const char *p = src;
    char *q = dest;
    while (*p) {
        if (isalnum((unsigned char)*p) || *p == '-' || *p == '_' || *p == '.' || *p == '~') {
            *q++ = *p;
        } else if (*p == ' ') {
            *q++ = '+';
        } else if (*p == '\n') { // <--- Aggiungi questa condizione
            *q++ = '%';
            *q++ = '0';
            *q++ = 'A';
        } else if (*p == '\t') { // <--- Aggiungi questa condizione
            *q++ = '%';
            *q++ = '0';
            *q++ = '9';
        } else {
            // Codifica i caratteri speciali in formato esadecimale %XX
            sprintf(q, "%%%02X", (unsigned char)*p);
            q += 3;
        }
        p++;
        urlEncode_len = q-dest;
        if (urlEncode_len >= MAX_TELEGRAM_ENCODED_SIZE) {
            lnLOG_ERROR("%s urlEncode [len: %ld] is greather than MAX_TELEGRAM_ENCODED_SIZE (%ld)", tghLogPrefix, urlEncode_len, MAX_TELEGRAM_ENCODED_SIZE);
            break;
        }
    }
    *q = '\0';
    lnLOG_DEBUG("%s urlEncode [len: %ld] - %s", tghLogPrefix, urlEncode_len, dest);
    return urlEncode_len;
}

