#include "NfcComm.h"


#include <PN532_HSU.cpp>


TaskHandle_t nfcComm_Task;

NFCComm::NFCComm(HardwareSerial *serial, int rxPin, int txPin) {
    _pn532hsu = new PN532_HSU(*serial, rxPin, txPin);
    _nfc = new PN532(*_pn532hsu);
}


void nfcTaskWrapper(void *pvParameters) {
    NFCComm *p_instance = reinterpret_cast<NFCComm *>(pvParameters);
    if (p_instance) {
        p_instance->nfcComm();
    }
    vTaskDelete(NULL);
}

void NFCComm::begin()
{
    
    _nfc->begin();
    uint32_t versiondata = _nfc->getFirmwareVersion();
    if (!versiondata){
        Serial.println("Didn't find PN53x board");
        // while (1)
        // ; // halt
    }
    else{
        // Got ok data, print it out!
        Serial.print("Found chip PN5");
        Serial.println((versiondata >> 24) & 0xFF, HEX);
        Serial.print("Firmware ver. ");
        Serial.print((versiondata >> 16) & 0xFF, DEC);
        Serial.print('.');
        Serial.println((versiondata >> 8) & 0xFF, DEC);

        // Set the max number of retry attempts to read from a card
        // This prevents us from waiting forever for a card, which is
        // the default behaviour of the PN532.
        //_nfc->setPassiveActivationRetries(0xFF);
        _nfc->setPassiveActivationRetries(10); 
        // configure board to read RFID tags
        _nfc->SAMConfig();

        //Criação da task do leitor
        xTaskCreatePinnedToCore(
                nfcTaskWrapper,       /* Função task. */
                "nfcComm_Task",    /* Nome. */
                10000,            /* Tamanho de pilha */
                this,             /* Parâmetro de entrada */
                1,                /* Prioridade da task */
                &nfcComm_Task,   /* Handle da task para monitoramento */
                0);               /* A task irá rodar no core 0 */
        }
}

void NFCComm::nfcComm(){
    vTaskDelay(pdMS_TO_TICKS(1000));
    Serial.println("NFC pronto.");
    Serial.print("NFC em execução no core ");
    Serial.println(xPortGetCoreID());
    Serial.println();

    int retry_count = 0;
    const int max_retries = 3;

    while (1)
    {
        bool success;

        uint8_t responseLength = 32;

        Serial.println("Waiting for an ISO14443A card");

        // set shield to inListPassiveTarget
        success = _nfc->inListPassiveTarget();

        if (success){
            Serial.println("Found something!");

            uint8_t selectApdu[] = {0x00,                                     /* CLA */
                                    0xA4,                                     /* INS */
                                    0x04,                                     /* P1  */
                                    0x00,                                     /* P2  */
                                    0x07,                                     /* Length of AID  */
                                    0xF0, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, /* AID defined on Android App */
                                    0x00 /* Le  */};

            uint8_t response[32];

            success = _nfc->inDataExchange(selectApdu, sizeof(selectApdu), response, &responseLength);

            if (success){
                Serial.print("responseLength: ");
                Serial.println(responseLength);

                _nfc->PrintHexChar(response, responseLength);

                do{
                    uint8_t apdu[] = "Hello from Arduino";
                    uint8_t back[32];
                    uint8_t length = 32;

                    success = _nfc->inDataExchange(apdu, sizeof(apdu), back, &length);

                    if (success) {
                        Serial.print("responseLength: ");
                        Serial.println(length);

                        _nfc->PrintHexChar(back, length);
                    }
                    else {
                        Serial.println("Broken connection?");
                    }
                } while (success);
            }
            else {
                Serial.println("Failed sending SELECT AID");
            }
            retry_count=0;
        }
        else{
            Serial.println("Didn't find anything!");
            retry_count++;
                        if (retry_count >= max_retries) {
                Serial.println("NFC communication failing, suspending task...");
                vTaskSuspend(NULL); // Suspende a tarefa
                // ou você pode tentar reiniciar o PN532 aqui, se necessário
            }
        }
    }
    vTaskDelay(pdMS_TO_TICKS(100));
}

/*Controle do leitor*/
void NFCComm::nfcSuspend(){
    vTaskSuspend(nfcComm_Task);
}

void NFCComm::nfcRestart(){
    _nfcAvailable = false;
    vTaskResume(nfcComm_Task);
}

/*Getters*/
bool NFCComm::nfcAvailable(){
    return _nfcAvailable;
}

char * NFCComm::getNfcPayload(){
    return _nfcPayload;
}

int NFCComm::getLastErrorState(){
    return _lastErrorState;
}
