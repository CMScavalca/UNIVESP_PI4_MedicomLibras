#include <Arduino.h>
#include "reader.h"

Reader::Reader(){}

TaskHandle_t QRCodeReader_Task;

/*Declaração do flash*/
Adafruit_NeoPixel flashLight(FLASH_PIXELS, FLASH_LIGHT_PIN, NEO_RBG + NEO_KHZ800);

bool qrCodeIdentified = false;

/*Inicialização de câmera e flash*/
void Reader::initQrReader(void){
    WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
    Serial.begin(115200);
    Serial.setDebugOutput(true);
    Serial.println();
    qrCodeIdentified=false;

    // 1. Inicialização da câmera
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;
    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;
    config.pin_sscb_sda = SIOD_GPIO_NUM;
    config.pin_sscb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;
    config.xclk_freq_hz = 16000000;
    config.pixel_format = PIXFORMAT_GRAYSCALE;
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 15;
    config.fb_count = 1;

    flashLight.begin();
    flashLight.clear();
    
    for (int bright = 0; bright <= 255; bright++){
        flashOn(bright);
        delay(50);
    }
    delay(1000);
    flashOff();


    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("Camera não iniciada, erro: 0x%x", err);
        ESP.restart();
    }
    sensor_t * s = esp_camera_sensor_get();
    s->set_framesize(s, FRAMESIZE_QVGA);
    
    Serial.println("Câmera iniciada com sucesso.");
    Serial.println("Criando task para leitura de QRCode");
    xTaskCreatePinnedToCore(
            readerTaskWrapper,       /* Função task. */
            "QRCodeReader_Task",    /* Nome. */
            20000,            /* Tamanho de pilha */
            this,             /* Parâmetro de entrada */
            1,                /* Prioridade da task */
            &QRCodeReader_Task,   /* Handle da task para monitoramento */
            1);               /* A task irá rodar no core 1 */
    /* ---------------------------------------- */
}

/*Controle do leitor*/
void Reader::QrCodeSuspend(){
    vTaskSuspend(QRCodeReader_Task);
}

void Reader::QrCodeRestart(){
    qrCodeIdentified = false;
    vTaskResume(QRCodeReader_Task);
}

/*-----------------------------------------
**Métodos de leitura e tratamento de QRCode
-----------------------------------------*/

/*Wrapper da task de leitura de QRCode para passagem como estática*/
void readerTaskWrapper(void *pvParameters) {
    Reader *p_instance = reinterpret_cast<Reader *>(pvParameters);
    if (p_instance) {
        p_instance->QRCodeReader();
    }
    vTaskDelete(NULL);
}

/*Despejo dos dados de QRCode*/
void Reader::dumpData( const struct quirc_data *data ){
    Serial.printf("Versão: %d\n", data->version);
    Serial.printf("Nível ECC : %c\n", "MLHQ"[data->ecc_level]);
    Serial.printf("Máscara: %d\n", data->mask);
    Serial.printf("Tamanho: %d\n", data->payload_len);
    Serial.printf("Payload: %s\n", data->payload);
    strncpy(QRCodeResult, (const char *)data->payload, sizeof(QRCodeResult) - 1);
    QRCodeResult[sizeof(QRCodeResult) - 1] = '\0';
}

/*Método Principal: Rotina de leitura do QR Code*/
void Reader::QRCodeReader() {
    vTaskDelay(pdMS_TO_TICKS(1000));
    Serial.println("QRCodeReader pronto.");
    Serial.print("QRCodeReader em execução no core ");
    Serial.println(xPortGetCoreID());
    Serial.println();
    
    int flash_attempts[] = {10, 50, 150, 255}; // Níveis de brilho do flash

    while (1) {
        flashOff(); // Garante que o flash esteja desligado
        camera_fb_t *fb = esp_camera_fb_get();
        if (!fb) {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }

        int currentErrorState = 0;
        bool decoding_success = false;

        if (!frameValidation(fb)) {
            currentErrorState = 1; // Imagem muito escura ou clara (sem objeto)
        } else {
            // Tenta a decodificação sem flash
            currentErrorState = decodeAndCheck(fb);
            if (currentErrorState == 0) {
                decoding_success = true;
            }
        }
        esp_camera_fb_return(fb);

        // Se a leitura inicial falhou por falta de luz, tenta com flash
        if (currentErrorState == 3) {
            // Exibe a mensagem de erro uma única vez
            if (lastErrorState != 3) {
                Serial.println("Luminosidade insuficiente. Tentando com flash...");
                lastErrorState = 3;
            }
            
            for (int bright : flash_attempts) {
                flashOn(bright);
                vTaskDelay(pdMS_TO_TICKS(500));
                
                camera_fb_t *fb_flash = esp_camera_fb_get();
                if (!fb_flash) continue;

                currentErrorState = decodeAndCheck(fb_flash);
                
                if (currentErrorState == 0) {
                    decoding_success = true;
                    esp_camera_fb_return(fb_flash);
                    break; // Sucesso, sai do loop do flash
                } else if (currentErrorState == 4) {
                    // O flash não resolveu e o problema é outro (foco, etc.)
                    decoding_success = false;
                    esp_camera_fb_return(fb_flash);
                    break; // Sai do loop do flash
                }
                esp_camera_fb_return(fb_flash);
            }
        }
        
        flashOff(); // Garante que o flash esteja desligado

        // Exibe a mensagem de erro apenas se o estado mudou
        if (currentErrorState != lastErrorState) {
            lastErrorState = currentErrorState;
            switch (currentErrorState) {
                case 1:
                    Serial.println("Aguardando um objeto. Posicione o QR Code na frente da câmera.");
                    break;
                case 2:
                    Serial.println("QR Code não encontrado. Verifique a distância e o enquadramento.");
                    break;
                case 3:
                    // Mensagem já exibida antes do loop do flash.
                    break;
                case 4:
                    Serial.println("Falha na decodificação. Verifique o foco ou se o QR Code está danificado.");
                    break;
                case 5:
                    Serial.println("O QR Code está danificado ou ilegível.");
                    break;
            }
        }

        if (decoding_success) {
            vTaskSuspend(QRCodeReader_Task);
        } else {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}

/*-------------------------------
*Getters
--------------------------------*/
bool Reader::newQrCodeAvaliable(){
    return qrCodeIdentified;
}

char * Reader::getQrCodePayload(){
    return QRCodeResult;
}

int Reader::getLastErrorState(){
    return lastErrorState;
}

/*--------------------------------
*Controle de flash
--------------------------------*/
void Reader::flashOn(uint8_t bright){
    flashLight.setPixelColor(0, flashLight.Color(127,127,127));
    flashLight.setBrightness(bright);
    flashLight.show();
}

void Reader::flashOff(){
    flashLight.setBrightness(0);
    flashLight.show();
    flashLight.clear();
}

/*--------------------------------
*Validação e melhoria do frame
---------------------------------*/
/*Valida se o frame é um possível QRCode*/
bool Reader::frameValidation(camera_fb_t *fb) {
    if (!fb) {
        return false;
    }

    unsigned long totalLuminosidade = 0;
    for (int i = 0; i < fb->len; i++) {
        totalLuminosidade += fb->buf[i];
    }

    float mediaLuminosidade = (float)totalLuminosidade / fb->len;

    // Limites para o brilho (ajuste esses valores conforme a sua necessidade)
    // Limites mais amplos para permitir que o QR code seja encontrado
    const float MIN_LUMINOSIDADE_FRAME = 20.0;
    const float MAX_LUMINOSIDADE_FRAME = 230.0;
    
    if (mediaLuminosidade < MIN_LUMINOSIDADE_FRAME || mediaLuminosidade > MAX_LUMINOSIDADE_FRAME) {
        return false;
    }

    return true;
}

/*Verifica a luminosidade do frame*/
bool Reader::checkLuminosity(camera_fb_t *fb) {
    if (!fb) {
        return false;
    }

    // Calcula a soma total dos valores de todos os pixels
    unsigned long totalLuminosidade = 0;
    for (int i = 0; i < fb->len; i++) {
        totalLuminosidade += fb->buf[i];
    }

    // Calcula a luminosidade média
    float mediaLuminosidade = (float)totalLuminosidade / fb->len;

    // Limites para a luminosidade
    const float MIN_LUMINOSIDADE_IDEAL = 50.0;
    const float MAX_LUMINOSIDADE_IDEAL = 150.0;
    
    if (mediaLuminosidade < MIN_LUMINOSIDADE_IDEAL) {
        Serial.println("ERRO: Pouca luz. Aproxime a lanterna do QR Code.");
        return false;
    }

    if (mediaLuminosidade > MAX_LUMINOSIDADE_IDEAL) {
        Serial.println("ERRO: Excesso de luz. Afaste a lanterna do QR Code.");
        return false;
    }

    // Se a luminosidade estiver dentro da faixa ideal
    return true;
}

/*Verifica o foco do frame*/
bool Reader::checkFocus(camera_fb_t *fb) {
    if (!fb || fb->format != PIXFORMAT_GRAYSCALE) {
        return false;
    }

    long int totalVariation = 0;
    int pixel_diff = 0;

    // Apenas analisa uma porção central do frame para otimizar
    const int start_x = fb->width / 4;
    const int end_x = (fb->width * 3) / 4;
    const int start_y = fb->height / 4;
    const int end_y = (fb->height * 3) / 4;

    for (int y = start_y; y < end_y; y++) {
        for (int x = start_x; x < end_x; x++) {
            // Calcula a diferença com o pixel adjacente na horizontal
            pixel_diff = abs(fb->buf[(y * fb->width) + x] - fb->buf[(y * fb->width) + x + 1]);
            totalVariation += pixel_diff;

            // Calcula a diferença com o pixel adjacente na vertical
            pixel_diff = abs(fb->buf[(y * fb->width) + x] - fb->buf[((y + 1) * fb->width) + x]);
            totalVariation += pixel_diff;
        }
    }

    // Você precisará calibrar este valor para o seu ambiente
    const long int FOCAL_THRESHOLD = 20000; 

    if (totalVariation > FOCAL_THRESHOLD) {
        return true; // Imagem em foco
    } else {
        Serial.println("ERRO: Imagem fora de foco. Ajuste a distância do QR Code.");
        return false; // Imagem borrada
    }
}

/*Verifica qualidade do frame e, se possível, decodifica o QRCode*/
int Reader::decodeAndCheck(camera_fb_t *fb) {
    int resultState = 0;
    struct quirc *q = quirc_new();
    
    if (q == NULL) {
        Serial.println("Erro fatal: não foi possível criar objeto quirc.");
        return -1; // Sinaliza um erro grave
    }
    
    quirc_resize(q, fb->width, fb->height);
    uint8_t *image = quirc_begin(q, NULL, NULL);
    memcpy(image, fb->buf, fb->len);
    quirc_end(q);

    int count = quirc_count(q);

    if (count > 0) {
        quirc_extract(q, 0, &code);
        quirc_decode_error_t err = quirc_decode(&code, &data);

        if (err) {
            // QR Code detectado, mas falhou a decodificação.
            if (!checkLuminosity(fb)) {
                resultState = 3; // Falha por pouca/excesso de luz
            } else if (!checkFocus(fb)) {
                // Se a luminosidade está ok, mas falhou, verifica o foco
                resultState = 4; // Falha por foco
            } else {
                resultState = 5; // Falha por QR Code danificado/ilegível
            }
        } else {
            // Sucesso na decodificação.
            Serial.printf("Decodificação com sucesso:\n");
            dumpData(&data);
            qrCodeIdentified = true;
            resultState = 0;
        }
    } else {
        // Nenhum QR Code encontrado.
        resultState = 2;
    }
    
    quirc_destroy(q);
    return resultState;
}