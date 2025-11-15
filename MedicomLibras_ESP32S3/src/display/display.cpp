#include <Arduino.h>

/* Bibliotecas C99 */
#include <cstdlib>
#include <stdio.h>
#include <stdbool.h>
#include "display.h"

//Construtores
#ifdef DisplayI2C
    Adafruit_SSD1306 display(DISPLAY_WIDTH, DISPLAY_HEIGHT, &Wire, DISPLAY_RESET_PIN);
#else
    Adafruit_SSD1306 display(DISPLAY_WIDTH, DISPLAY_HEIGHT, SPI_MOSI, SPI_CLK, SPI_DC, SPI_RST, SPI_CS);
#endif
U8G2_FOR_ADAFRUIT_GFX u8g2;

//Fontes Medicom
extern const uint8_t MedicomLibrasIcon[]; //Logo MedicomLibras
extern const uint8_t MedicomL_Icons[];

const int statusBarHeight = 9;
int yInit = statusBarHeight + 1;
int yEnd = DISPLAY_HEIGHT - yInit + 1;



//Construtor da classe
Display::Display(void){}

int displayFontH = 1;
int displayLines[]{26, 41, 56, 71};

void Display::displayInit(void){
    if(!display.begin(SSD1306_SWITCHCAPVCC, DISPLAY_ADDRESS)) {
        Serial.println(F("Falha na alocação do display"));
    }
    u8g2.begin(display);
    display.clearDisplay();
    displayLogo();
    delay(5000);
}

void Display::statusBar(int wifiConn, bool qrCodeRead, char* dia, char* hora){
    display.fillRect(0, 0, DISPLAY_WIDTH, statusBarHeight, SSD1306_BLACK);//apaga a área da barra de status
    display.setTextColor(SSD1306_BLACK);
    //exibe intensidade do sinal wifi
    u8g2.setFont(MedicomL_Icons);
    int y = 0; 
    //intensidade do sinal wifi
    if (wifiConn > 66) {       
        u8g2.drawGlyph(0, y, WiFiLvl3);
    }
    else if (wifiConn > 33 && wifiConn <= 66) {
        u8g2.drawGlyph(0, y, WiFiLvl2);
    }
    else {
        u8g2.drawGlyph(0, y, WiFiLvl1);
    }
    if (qrCodeRead){
        u8g2.drawGlyph(12, y, QRCodeOk);
    }
    else{u8g2.drawGlyph(12, y, QRCodeError);}
    //relógio
    std::string relogioStr = std::string(dia) + "-" + std::string(hora);
    const char* relogio = relogioStr.c_str();
    u8g2.setFont(u8g2_font_finderskeepers_tn);
    y = u8g2.getFontAscent() - u8g2.getFontDescent(); 
    u8g2.setCursor( 127 - u8g2.getUTF8Width(relogio), y );//posicionando o relógio à direita do display
    u8g2.println(relogio);
    display.display();
}

void Display::displayPrint(char* text, int line) {
    u8g2.setFont(u8g2_font_helvR08_te);
    int lineHeight = u8g2.getFontAscent() - u8g2.getFontDescent() + 1;
    int baseLineY = u8g2.getFontAscent() + yInit;
    int lineY = baseLineY + line * lineHeight;
    int current_x = 0;
    int maxLines = (yEnd - yInit) / lineHeight;
    display.fillRect(0, yInit + lineHeight * line - 1, DISPLAY_WIDTH, yEnd, SSD1306_BLACK); // Apaga a área de escrita
    
    char *word;
    char temp_text[1024];
    strncpy(temp_text, text, sizeof(temp_text) - 1);
    temp_text[sizeof(temp_text) - 1] = '\0';

    word = strtok(temp_text, " ");

    while (word != NULL) {
        int word_width = u8g2.getUTF8Width(word);
        int space_width = u8g2.getUTF8Width(" ");

        if (current_x + word_width > 128) {
            line++;
            if (line >= maxLines) {
                break;
            }
            lineY = baseLineY + line * lineHeight;
            current_x = 0;
        }

        u8g2.setCursor(current_x, lineY);
        u8g2.print(word);
        current_x += word_width + space_width;

        word = strtok(NULL, " ");
    }
    display.display();
}

void Display::displayLogo(void){
    u8g2.setFont(MedicomLibrasIcon);
    display.fillRect(0, yInit - 1, 128, yEnd, SSD1306_BLACK);
    int xPosition = (128 - 54) / 2;
    u8g2.drawGlyph(xPosition, yInit+1, MedicomLogo);
    display.display();
}

void Display::displayProgressBar(unsigned int progress){
    float progresspc = (float)(progress) / 100;
    int barra = (127) * progresspc;
    display.drawRect(0, 50, 128, 14, SSD1306_WHITE);
    display.fillRect(0, 50, barra, 14, SSD1306_WHITE);
    display.display();
}



