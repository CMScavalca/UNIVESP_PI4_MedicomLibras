#ifndef NFC_COMM_H
#define NFC_COMM_H

#include <Arduino.h>
#include <Wire.h>

#define NFC_INTERFACE_HSU
#include <PN532_HSU.h>

#include <PN532.h>

void nfcTaskWrapper(void *pvParameters);

class NFCComm {
public:
    // Novo construtor com os pinos RX e TX
    NFCComm(HardwareSerial *serial, int rxPin, int txPin);
    
    void begin();

    friend void nfcTaskWrapper(void *pvParameters);

    /*Getters*/
    bool nfcAvailable();
    char * getNfcPayload();
    int getLastErrorState();

    /*Controle da máquina*/
    void nfcSuspend();
    void nfcRestart();
    
private:
    void nfcComm();
    
    PN532_HSU *_pn532hsu;
    PN532 *_nfc;
    
    bool _nfcAvailable = false;
    char _nfcPayload[1024];
    int _lastErrorState = 0;
};

#endif