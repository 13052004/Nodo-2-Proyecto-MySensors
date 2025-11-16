/**
 * The MySensors Arduino library handles the wireless radio link and protocol
 * between your home built sensors/actuators and HA controller of choice.
 * The sensors forms a self healing radio network with optional repeaters. Each
 * repeater and gateway builds a routing tables in EEPROM which keeps track of the
 * network topology allowing messages to be routed to nodes.
 *
 * Created by Henrik Ekblad <henrik.ekblad@mysensors.org>
 * Copyright (C) 2013-2015 Sensnology AB
 * Full contributor list: https://github.com/mysensors/Arduino/graphs/contributors
 *
 * Documentation: http://www.mysensors.org
 * Support Forum: http://forum.mysensors.org
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 *******************************
 *
 * REVISION HISTORY
 * Version 1.0: Henrik EKblad
 * Version 1.1 - 2016-07-20: Converted to MySensors v2.0 and added various improvements - Torben Woltjen (mozzbozz)
 * 
 * DESCRIPTION
 * This sketch provides an example of how to implement a humidity/temperature
 * sensor using a DHT11/DHT-22.
 *  
 * For more information, please visit:
 * http://www.mysensors.org/build/humidity
 * 
 */


#define MY_DEBUG
#define MY_SIGNING_SOFT
#define MY_SIGNING_REQUEST_SIGNATURES 
#define MY_SOFT_HMAC_KEY 0XE1,0XEC,0X67,0X12,0XC4,0XCD,0XD5,0XA5,0X23,0X35,0XC0, \            
                        0XE8,0X3A,0X28,0XA3,0X58,0XE2,0XBD,0X11,0XCE,0XAD,0XBE,0XA,\
                        0X45,0X30,0X3,0XDE,0XD2,0X72,0X4F,0X20,0XF1


#define MY_RADIO_RF24
#define MY_RF24_CHANNEL 115
#define MY_NODE_ID 135

#define MY_RF24_CE_PIN 9
#define MY_RF24_CS_PIN 10

#include <MySensors.h>
#include <DHT.h>


#define DHT_DATA_PIN 3

#define CHILD_ID_TEMP 0
#define CHILD_ID_HUM 1

#define MIN_V 3000
#define MAX_V 4200

DHT dht(DHT_DATA_PIN, DHT11);

MyMessage msgTemp(CHILD_ID_TEMP, V_TEMP);
MyMessage msgHum(CHILD_ID_HUM, V_HUM);

float tempAnterior=0.0;
float humAnterior=0.0;
int contBateria = 0;

void presentation(){

  sendSketchInfo("Temperatura y Humedad", "1.0");
  
  present(CHILD_ID_TEMP, S_TEMP);
  present(CHILD_ID_HUM, S_HUM);

}
void setup() {
  
  dht.begin();
   msgTemp.set(0);
   msgHum.set(0);

   send(msgTemp);
   send(msgHum);
   int nivelBateria = leePorcentaje();
   sendBatteryLevel(nivelBateria);

   Serial.begin(9600);
}

unsigned long lastSend = 0;
const unsigned long sendInterval = 5000; 

void loop() {
    unsigned long now = millis();

   
    if (now - lastSend >= sendInterval) {
        lastSend = now;

        float temperatura = dht.readTemperature();
        float humedad = dht.readHumidity();

        Serial.print("Lectura del sensor -> Temperatura: ");
        Serial.print(temperatura);
        Serial.print("°C, Humedad: ");
        Serial.print(humedad);
        Serial.println("%");

        if (!isnan(temperatura) && !isnan(humedad)) {
            send(msgTemp.set(temperatura,2));
            send(msgHum.set(humedad,2));
            if (temperatura != tempAnterior) {
                tempAnterior = temperatura;
                send(msgTemp.set(temperatura,2));
            }

            if (humedad != humAnterior) {
                humAnterior = humedad;
                send(msgHum.set(humedad,2));
            }
        }

        contBateria++;
        if(contBateria >= 10) {
            sendBatteryLevel(leePorcentaje());
            contBateria = 0;
        }
    }

    
}


int leePorcentaje() {
  long vcc = readVCC();
  int porcentaje = min(map(vcc, MIN_V, MAX_V, 0, 100), 100);
  return porcentaje;
}

long readVCC() {
  
  ADMUX = _BV(REFS0) | _BV(MUX3) | _BV(MUX2) | _BV(MUX1);
  
  delay(2); 
  ADCSRA |= _BV(ADSC);
  while (bit_is_set(ADCSRA, ADSC)); 

  uint8_t bajo  = ADCL; 
  uint8_t alto = ADCH; 

  long resultado = (alto << 8) | bajo;

  return 1125300L / resultado; 
}
