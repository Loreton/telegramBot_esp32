#pragma once
#include <Arduino.h>
// #include <AsyncTelegram2.h>


// #define MAX_MESSAGE_SIZE 512
#define MAX_TELEGRAM_MESSAGE_SIZE   300
#define MAX_TELEGRAM_ENCODED_SIZE   500
#define MAX_TELEGRAM_FULL_MSG_SIZE  600

typedef struct {
    uint16_t pos = 0; // posizione da scrivere nel msg[]
    char msg[MAX_TELEGRAM_MESSAGE_SIZE + 1];
    char encoded[MAX_TELEGRAM_ENCODED_SIZE + 1];
    char fullMsg[MAX_TELEGRAM_FULL_MSG_SIZE + 1];
} telegramBuffers_t;

enum ParserMode {
    AUTO_PARSE_MODE,
    HTML_PARSE_MODE,
    MARKDOWN_PARSE_MODE,
};

class lnTelegramSendHTTP {
    public:
        lnTelegramSendHTTP();

        // Inizializzazione
        void init(const char* token, int64_t chatId, ParserMode parseMode);



        // Metodi per la preparazione del messaggio
        void clearMessage();
        void addTime(const char *prefix=nullptr, const char *suffix=nullptr); // nel centro mettiamo TIME
        void addFormattedString(const char* format, ...);
        void startNewMessage(const char* format, ...);
        void addString(const char* text);
        bool sendHTTP(bool isNetworkActive, int64_t chat_id=0, const char* msg=nullptr);

    private:
        int64_t        m_chatId = 0;
        const char*    m_token = nullptr;
        const char*    m_parseMode = nullptr;
        char m_timeStamp[16];

        uint16_t urlEncode(const char* src, char* dest);

};