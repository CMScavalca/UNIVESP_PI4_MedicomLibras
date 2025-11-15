#ifndef IOT_CONFIGS_H
#define IOT_CONFIGS_H
#include <Arduino.h>
#include <Esp.h>
#include <WiFi.h>
#include <esp_wifi.h>

// MQTT
#define MQTT_SERVER "529c15c3083940a085d0e6e195deb134.s1.eu.hivemq.cloud"
#define MQTT_USERNAME "MedicomL"
#define MQTT_PASSWORD "Ccava1ca"

#define BOARD_LED 2

/*Parâmetros do display*/
#define DISPLAY_WIDTH 128 // Largura do display em pixels
#define DISPLAY_HEIGHT 64 // Altura do display em pixels
#define DISPLAY_ADDRESS 0x3C //Endereço I2C do display
    
    #if 0
    /*Display em I2C*/
        #include <Wire.h>
        #define DisplayI2C
        #define SDA 42
        #define SCL 41
        #define DISPLAY_RESET_PIN -1 //-1 para não uso de pino de reset
    #elif 1
    /*Display em SPI*/
        #include <SPI.h>
        #define DisplaySPI
        #define SPI_CS      40//42
        #define SPI_DC      39//38
        #define SPI_RST     38//40
        #define SPI_MOSI    45//41
        #define SPI_CLK     47//47
        
        
        
    #endif

/*Serial2*/
    #define SERIAL2_RX  41//39
    #define SERIAL2_TX  42//45

/*Formação do hostname - o hostname é composto pela concatenação de "MedicomL" e os últimos 2 octetos do endereço MAC da placa ESP32. */

    // Obtém o endereço MAC da Wi-Fi e gera o HOSTNAME
    static inline const char* get_mqtt_hostname() {
        static char hostname_buffer[32];
        uint8_t mac_addr_wifi[6];
        const char* hostname_base = "MedicomL";
        
        if (esp_wifi_get_mac(WIFI_IF_STA, mac_addr_wifi) == ESP_OK) {
            // A linha abaixo foi corrigida:
            snprintf(hostname_buffer, sizeof(hostname_buffer), "%s%02X%02X", hostname_base, mac_addr_wifi[4], mac_addr_wifi[5]);
        } else {
            snprintf(hostname_buffer, sizeof(hostname_buffer), "%sXXYY", hostname_base);
        }
        return hostname_buffer;
    }

    //Obtém o endereço MAC da placa
    static uint8_t mac_addr_wifi[6];

    #define HOSTNAME get_mqtt_hostname()

#endif // IOT_CONFIGS_H