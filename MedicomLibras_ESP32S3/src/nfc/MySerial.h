#ifndef MY_SERIAL_H
#define MY_SERIAL_H

#include <Arduino.h>
#include <HardwareSerial.h>
#include <PN532_HSU.h>

class MySerial : public PN532_HSU {
public:
    MySerial(HardwareSerial &serial) : PN532_HSU(serial) {
        // O construtor é intencionalmente vazio para evitar a inicialização automática.
    }

    void begin() {
        // Não faz nada. A porta serial será inicializada no setup().
    }
};

#endif