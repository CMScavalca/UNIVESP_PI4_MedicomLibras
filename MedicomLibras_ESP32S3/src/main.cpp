/*Bibliotecas Arduino/ESP*/
#include <Arduino.h>
#include <AsyncDelay.h>

/* Bibliotecas C99 */
#include <cstdlib>
#include <stdio.h>
#include <stdbool.h>
#include <float.h>
#include <atomic>
#include <time.h>

/*Bibliotecas proprietárias*/
#include "display/display.h"
#include "reader/reader.h"
#include "iot_configs.h"
#include "wifiManagement/wifiManagement.h"
#include "Time/hora.h"
#include "MQTT/mqttSys.h"
#include "OTA/ota.h"
#include "nfc/NfcComm.h"

/*Construtores das classes*/
wifiManager wM;
mqtt Mqtt;
otaHandle OTA_handle;
Hora hora;
Display meuDisplay;
Reader reader;
NFCComm nfcComm(&Serial2, SERIAL2_RX, SERIAL2_TX);

/*Declarações de temporizadores*/
AsyncDelay relogioDelay;        //intervalo de refresh do relogio
AsyncDelay displayLogoInterval; //intervalo para exibição do logo
//Remover
AsyncDelay qrCodeTreatment;     //tratamento de qrcode (só para testes antes de MQTT)
//Remover
AsyncDelay errorMessageDelay;   //intervalo de exibição de mensagem de erro
AsyncDelay nfcLoopTime;         //intervalo de reinício de NFC

bool boardLed = false;

/*Flags de controle*/
bool displayLogoFlag = false;
bool qrCodePresent = false;
int lastDisplayedError = 0;     //Armazena o último erro exibido

void setup(){
    Serial.begin(115200);
    Serial.setDebugOutput(true);
    Serial.println();
    int progress=0;
    /*Inicialização comunicação I2C - Interface 1 (Display)*/
    Wire.begin(SDA, SCL);

    /*Inicialização de GPIOs*/
    pinMode(BOARD_LED, OUTPUT);
    boardLed=false;
    digitalWrite(BOARD_LED, boardLed);

    /*Inicialização de display*/
    meuDisplay.displayInit();
    meuDisplay.displayPrint((char *)"Display iniciado com sucesso! Iniciando WiFi",0);
    progress = 10;
    meuDisplay.displayProgressBar(progress);
    delay(5000); 

    /*Inicialização de WiFi*/   
    WiFi.begin();
    wM.setHostname(get_mqtt_hostname());
    Serial.print("Hostname: ");
    Serial.println(HOSTNAME);
    wM.wifiInit();
    if(WiFi.isConnected()){
        meuDisplay.displayPrint((char *)"WiFi iniciado com sucesso!",0);}
    meuDisplay.displayPrint((char *)(HOSTNAME),1);
    progress = 20;
    meuDisplay.displayProgressBar(progress);
    delay(5000);
    
    /*Inicialização de relógio*/
    hora.initTimes();
    meuDisplay.displayPrint((char *)"Relógio iniciado",0);
    meuDisplay.statusBar(wM.getWifiSignal(), true, hora.getDate(), hora.getHour());
    Serial.println("Barra de status");
    progress = 30;
    meuDisplay.displayProgressBar(progress);
    delay(5000);

    /*Inicialização de MQTT*/
    meuDisplay.displayPrint((char *)"Iniciando comunicação MQTT",0);
    meuDisplay.displayProgressBar(35);
    Mqtt.mqttInit();
    meuDisplay.displayPrint((char *)"Conexão MQTT concluída",0);
    progress = 40;
    meuDisplay.displayProgressBar(progress);
    delay(3000);

    /*Inicialização OTA*/
    meuDisplay.displayPrint((char *)"Inicialização de firwmare update",0);
    progress = 55;
    meuDisplay.displayProgressBar(progress);
    delay(2000);
    otaHandle::otaInit(meuDisplay);
    meuDisplay.displayPrint((char *)"Firmware Update iniciado",0);
    progress = 60;
    meuDisplay.displayProgressBar(progress);
    delay(3000);

    /*Inicialização leitor QRCode*/
    meuDisplay.displayPrint((char *)"Iniciando Leitor QRCode",0);
    progress = 65;
    meuDisplay.displayProgressBar(progress);
    /*Inicialização da câmera*/
    reader.initQrReader();
    meuDisplay.displayPrint((char *)"Leitor QRCode iniciado com sucesso!",0);
    progress = 70;
    meuDisplay.displayProgressBar(progress);
    delay(2000);
    /*Inicialização NFC*/
    meuDisplay.displayPrint((char *)"Iniciando NFC",0);
    progress = 75;
    meuDisplay.displayProgressBar(progress);
    nfcComm.begin();
    meuDisplay.displayPrint((char *)"NFC Iniciado com sucesso!",0);
    progress = 80;
    meuDisplay.displayProgressBar(progress);
    delay(1000);
    nfcComm.nfcSuspend();
    for(progress; progress<=100; progress += 2){
        meuDisplay.displayProgressBar(progress);
        delay(250);
    }
    meuDisplay.displayPrint((char *)"Inicialização completa!",0);
    meuDisplay.displayProgressBar(progress);
    Serial.println("setup terminado");
    delay(5000);
 
    /*Temporizadores*/
    relogioDelay.start(1000, AsyncDelay::MILLIS);
    displayLogoInterval.start(3000, AsyncDelay::MILLIS);
    qrCodeTreatment.start(10000, AsyncDelay::MILLIS);
    qrCodeTreatment.expire();
    errorMessageDelay.expire();
    nfcLoopTime.start(1500, AsyncDelay::MILLIS);
}

void loop(){
    ArduinoOTA.handle();
    meuDisplay.statusBar(wM.getWifiSignal(), true, hora.getDate(), hora.getHour());

    if (displayLogoInterval.isExpired()){
        displayLogoFlag = !displayLogoFlag;
        displayLogoInterval.repeat();
    }

    // Se um erro está sendo exibido, não faça nada até o temporizador expirar
    if (!errorMessageDelay.isExpired()) {
        if (relogioDelay.isExpired()){
            // if (nfcLoopTime.isExpired()){nfcComm.nfcRestart();}
            meuDisplay.statusBar(wM.getWifiSignal(), false, hora.getDate(), hora.getHour());
            relogioDelay.repeat();
        }
        return; 
    }

    // Se a mensagem de erro expirou, reinicia o estado
    if (lastDisplayedError != 0) {
        lastDisplayedError = 0;
    }

    if(reader.newQrCodeAvaliable()){
        meuDisplay.displayPrint(reader.getQrCodePayload(),0);
        if(!qrCodePresent){
            qrCodeTreatment.restart();
            qrCodePresent = true;
        }
        if(qrCodePresent && qrCodeTreatment.isExpired()){
            qrCodePresent = false;
            qrCodeTreatment.expire();
            reader.QrCodeRestart();
        }
    } else {
        int errorState = reader.getLastErrorState();
        // Se um novo erro foi detectado, inicie o temporizador
        if (errorState != 0) {
            errorMessageDelay.start(3000, AsyncDelay::MILLIS); // Exibe o erro por 3 segundos
            lastDisplayedError = errorState;

            switch (errorState) {
                case 3:
                    meuDisplay.displayPrint((char *)"Ajustando iluminação", 0);
                    break;
                case 4:
                    meuDisplay.displayPrint((char *)"Tente afastar ou aproxime o QR Code.", 0);
                    break;
                case 5:
                    meuDisplay.displayPrint((char *)"QR Code danificado ou ilegivel.", 0);
                    break;
                default:
                    break;
            }
        }
        
        // Se não houver erros para exibir, volte para a tela inicial
        if (errorState == 0 || errorState == 1 || errorState == 2) {
            if (displayLogoFlag) {
                char mensagem[60];
                strcpy(mensagem, hora.getSaldacao());
                strcat(mensagem, ", por favor apresente seu QRCode para leitura");
                meuDisplay.displayPrint(mensagem, 0);
            } else {
                meuDisplay.displayLogo();
            }
        }
    }
}

