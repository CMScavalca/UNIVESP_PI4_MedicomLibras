/*Classe Reader
Implementa as rotinas de camera do ESP32S3-CAM*/

#ifndef READER_H
#define READER_H

#include <Arduino.h>
#include <esp_camera.h>
#include <soc/soc.h>
#include <soc/rtc_cntl_reg.h>
#include <quirc\quirc.h>
#include <Adafruit_NeoPixel.h>

#define CAMERA_MODEL_ESP32S3_EYE

/*Configuração dos pinos da câmera*/
#if defined (CAMERA_MODEL_ESP32S3_EYE)

    #define PWDN_GPIO_NUM -1
    #define RESET_GPIO_NUM -1
    #define XCLK_GPIO_NUM 15
    #define SIOD_GPIO_NUM 4
    #define SIOC_GPIO_NUM 5
    #define Y9_GPIO_NUM 16
    #define Y8_GPIO_NUM 17
    #define Y7_GPIO_NUM 18
    #define Y6_GPIO_NUM 12
    #define Y5_GPIO_NUM 10
    #define Y4_GPIO_NUM 8
    #define Y3_GPIO_NUM 9
    #define Y2_GPIO_NUM 11
    #define VSYNC_GPIO_NUM 6
    #define HREF_GPIO_NUM 7
    #define PCLK_GPIO_NUM 13

#endif

/*Luz de Flash*/
#define FLASH_LIGHT_PIN 48
#define FLASH_PIXELS 1

/*Declaração forward para a função wrapper*/
void readerTaskWrapper(void *pvParameters);

class Reader
{
    public:
        Reader();
        void initQrReader( void );

        friend void readerTaskWrapper(void *pvParameters);
        
        /*Getters*/
        bool newQrCodeAvaliable();
        char * getQrCodePayload();
        int getLastErrorState();

        /*Controle do leitor*/
        void QrCodeSuspend();
        void QrCodeRestart();

    private:
        void dumpData( const struct quirc_data *data );
        void QRCodeReader();
        int decodeAndCheck(camera_fb_t *fb);
        void flashOff();
        void flashOn(uint8_t bright);


        /*Método para validar se o frame é um possível QRCode*/
        bool frameValidation(camera_fb_t *fb);

        /*Métodos para tratar a qualidade da imagem*/
        bool checkLuminosity(camera_fb_t *fb);  //Verifica luminosidade
        bool checkFocus(camera_fb_t *fb);       //Verifica foco

        
        
        struct QRCodeData{
            bool valid;
            int dataType;
            uint8_t payload[1024];
            int payloadLen;
        };

        
        int lastErrorState = 0; //Variável para armazenar o último estado de erro

        bool FLASH_LIGHT = false;
        struct quirc *q = NULL;
        uint8_t *image = NULL;
        camera_fb_t * fb = NULL;
        struct quirc_code code;
        struct quirc_data data;
        quirc_decode_error_t err;
        struct QRCodeData qrCodeData;
        char QRCodeResult[1024]; 




};

#endif //READER_H