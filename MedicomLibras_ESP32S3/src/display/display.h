/*Classe Display
Implementa rotinas para display 0,96", 128*64 px, I2C*/

#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <time.h>

#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>
#include <U8g2_for_Adafruit_GFX.h>

#include "iot_configs.h"

/*Fontes*/
#include <Fonts/FreeSans9pt7b.h>



class Display
{   
    public:
        Display(void); //Construtor da classe
        //Funções públicas
        void displayInit(void);
        void statusBar(int wifiConn, bool qrCodeRead, char* dia, char* hora);
        void displayPrint(char* text, int line);
        void displayLogo(void);
        void displayProgressBar(unsigned int progress);
    private:        
        /*Ícones*/
        const uint16_t WiFiLvl1         = 0x0001;
        const uint16_t WiFiLvl2         = 0x0002;
        const uint16_t WiFiLvl3         = 0x0003;
        const uint16_t WiFiError        = 0x0004;
        const uint16_t MQTTConn         = 0x0005;
        const uint16_t QRCodeOk         = 0x0007;
        const uint16_t QRCodeError      = 0x0006;
        const uint16_t NFCok            = 0x0008;
        const uint16_t NFCerror         = 0x0009;
        const uint16_t MedicomLogo      = 0x0000;


};

#endif //DISPLAY_H