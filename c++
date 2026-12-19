#include <Arduino.h>
#include <Keypad.h>
#include <MapFloat.h>

const int BUTTON = 2; //Entrada boton en el pin 2
const int ledPin = 3; //LED placa para el Estado Apertura
const int LED = 13; //Control de Acceso Mediante Teclado
const int LED_error = 12; //Error Supervision de UPS
const int LED_riego = 14; //LED Riego
const int LED_ventilador = 16; //LED Ventilador
const int LED_calefactor = 18; //LED Calefacción
String inString = ""; //Variable para almacenar datos de entrada por teclado
const int BATTERY_SENSOR = A0; //Sensor de bateria UPS
const int TEMPERATURE_SENSOR = A1; //Sensor de temperatura
const int HUMIDITY_SENSOR = A2; //Sensor de humedad

//ENCENDIDO DEL SISTEMA

enum STATES {OFF, ON, PRE_ON, PRE_OFF}; //Estados del sistema
STATES systemState = OFF;
STATES botonAsimetrico(bool Estado_boton, const float Ton , const float Toff);
//Inicialización de variable para almacenar
//el estado actual del sistema
unsigned long previousMillis = 0; //Tiempo boton
const float Ton = 2000.0; //Tiempo de encendido
const float Toff = 5000.0; //Tiempo de apagado
int ledState = 0; //Lectura estado boton

//CONTROL DE ACCESO MEDIANTE TECLADO
const byte rows = 4;
const byte col = 4;
byte pinRow[] = {11, 10, 9, 8};
byte pinColumn[] = {7, 6, 5, 4};
char matrix[4][4] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
Keypad teclado = Keypad(makeKeymap(matrix), pinRow, pinColumn, rows, col);
char TECLA;
char CLAVE[7];
char CLAVE_MAESTRA[7] = "784A100";
byte i = 0;

bool lastState = LOW;
bool currentState = LOW;
const float periodo = 500.0; //Periodo led on
int acceso = 0; //Lectura
//SUPERVISION DEL SISTEMA DE ALIMENTACION (UPS)
int UPS = 0;
float voltaje;
extern volatile unsigned long timer0_millis;
unsigned long tiempo_ups = 0;
//SETUP
void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  pinMode(LED, OUTPUT);
  pinMode(LED_error, OUTPUT); //Error Supervision de UPS
  pinMode(LED_riego, OUTPUT); //LED Riego
  pinMode(LED_ventilador, OUTPUT); //LED Ventilador
  pinMode(LED_calefactor, OUTPUT); //LED Calefacción
}

bool Estado_boton(int BUTTON) {
  return digitalRead(BUTTON);
}

void TIME(int BUTTON) {
  if (Estado_boton(BUTTON) == HIGH) {
    previousMillis = millis();
  }
  else if (Estado_boton(BUTTON) == LOW) {
    previousMillis = millis();
  }
}

bool FUNCION_ESTADO(int PIN, int BUTTON) {
  //Encendido del sistema
  //El sistema comenzará a funcionar tras una pulsación del botón
  //de encendido de 2s. Se apagará con una pulsación de 5s.
  unsigned long currentMillis = millis();
  if (PIN == HIGH) {
    if (Estado_boton(BUTTON) == HIGH && (currentMillis - previousMillis > Ton)) {
      //Guardar el último instante de LED encendido
      return HIGH;
      Serial.println("Encendido");
    } else {
      return LOW;
      Serial.println("");
    }
  }
  if (PIN == LOW) {
    if (Estado_boton(BUTTON) == HIGH && (currentMillis - previousMillis >= Toff)) {
      //Guardar el último instante de LED apagado
      return HIGH;
      Serial.println("Apagado");
    } else {
      return LOW;
      Serial.println("");
    }
  }
}

bool CAMBIO(bool ESTADO, int PIN, int BUTTON) {
  if (PIN == HIGH) {
    if (Estado_boton(BUTTON) == LOW && ESTADO == HIGH) {
      return LOW;
    }
  } else if (PIN == LOW) {
    if (Estado_boton(BUTTON) == LOW && ESTADO == HIGH) {
      return HIGH;
    }
  }
}


void loop() {
  // put your main code here, to run repeatedly:

  //Encendido del sistema
  //El sistema comenzará a funcionar tras una pulsación del botón
  //de encendido de 2s. Se apagará con una pulsación de 5s.

  bool Estado_boton = digitalRead(BUTTON);  //Lectura de pulsador
  if (botonAsimetrico(Estado_boton, Ton , Toff) == ON) {
    digitalWrite(ledPin, HIGH);
  } else if (botonAsimetrico(Estado_boton, Ton , Toff) == OFF) {
    digitalWrite(ledPin, LOW);
  }
  Serial.println(systemState);
  //Control de Acceso Mediante Teclado
  TECLA = teclado.getKey();
  if (TECLA) {
    CLAVE[i] = TECLA;
    i++;
    Serial.print(TECLA);
  }
  if (i == 7) {
    if (!strcmp (CLAVE, CLAVE_MAESTRA)) {
      Serial.println("INCORRECTO");
    } else {
      Serial.println("CORRECTO");
      unsigned long currentMillis = millis();
      unsigned long previousMillis = 0.0;
      if ((currentMillis - previousMillis >= 0.0) && (currentMillis - previousMillis < 20000.0)) {
        previousMillis = currentMillis;
        if (LED == LOW) {
          digitalWrite(LED, HIGH);
        }
      } else {
        digitalWrite(LED, LOW);
      }
      //Supervision del sistema de alimentacion
      unsigned long tiempo_trabajo = millis();
      unsigned long preMillis = 0.0;
      float UPS = analogRead(BATTERY_SENSOR);
      float voltage = UPS * 4.5 / 1023;
      float voltage_source = voltage * (12.0 / 4.5);
      Serial.print("Voltaje ");
      Serial.println(voltage_source);
      if (0.0 <= voltage_source < 10.0) {
        if (tiempo_trabajo - preMillis > 500.0) {
          digitalWrite(LED_error, HIGH);
        } else {
          digitalWrite(LED_error, LOW);
        }
      }
      if (10.0 <= voltage_source <= 12.0) {
        digitalWrite(LED_error, LOW);
      }
      float Tamb = analogRead(TEMPERATURE_SENSOR) * 50.0 / 1023 - 10.0;
      Serial.print("Temperatura ");
      Serial.println(Tamb);
      float Humedad = analogRead(HUMIDITY_SENSOR) * 100.0 / 1023;
      Serial.print("Humedad %");
      Serial.println(Humedad);
      if ((Tamb >= -10.0) && (Tamb <= 5.0)) {
        digitalWrite(LED_error, HIGH);
        digitalWrite(LED_riego, LOW);
        digitalWrite(LED_ventilador, LOW);
        digitalWrite(LED_calefactor, HIGH);
      };
      if ((Tamb > 5.0) && (Tamb < 25.0) && (Humedad >= 0.0) && (Humedad < 50.0)) {
        digitalWrite(LED_error, LOW);
        digitalWrite(LED_riego, HIGH);
        digitalWrite(LED_ventilador, LOW);
        digitalWrite(LED_calefactor, HIGH);
      };
      if ((Tamb > 5.0) && (Tamb < 25.0) && (Humedad >= 50.0) && (Humedad <= 100.0)) {
        digitalWrite(LED_error, LOW);
        digitalWrite(LED_riego, LOW);
        digitalWrite(LED_ventilador, LOW);
        digitalWrite(LED_calefactor, HIGH);
      };
      if ((Tamb >= 25.0) && (Tamb < 30.0) && (Humedad >= 0.0) && (Humedad < 50.0)) {
        digitalWrite(LED_error, LOW);
        digitalWrite(LED_riego, HIGH);
        digitalWrite(LED_ventilador, HIGH);
        digitalWrite(LED_calefactor, LOW);
      };
      if ((Tamb >= 25.0) && (Tamb < 30.0) && (Humedad >= 50.0) && (Humedad <= 100.0)) {
        digitalWrite(LED_error, LOW);
        digitalWrite(LED_riego, LOW);
        digitalWrite(LED_ventilador, HIGH);
        digitalWrite(LED_calefactor, LOW);
      };
      if ((Tamb >= 30.0) && (Humedad >= 0.0) && (Humedad < 50.0)) {
        digitalWrite(LED_error, HIGH);
        digitalWrite(LED_riego, HIGH);
        digitalWrite(LED_ventilador, HIGH);
        digitalWrite(LED_calefactor, LOW);
      };
      if ((Tamb >= 30.0) && (Humedad >= 50.0) && (Humedad <= 100.0)) {
        digitalWrite(LED_error, HIGH);
        digitalWrite(LED_riego, LOW);
        digitalWrite(LED_ventilador, HIGH);
        digitalWrite(LED_calefactor, LOW);
      };
    }
  }
}

STATES botonAsimetrico(bool Estado_boton, const float Ton , const float Toff) {
  unsigned long currentMillis = millis();
  switch (systemState) {
    case OFF:
      if (Estado_boton == LOW) {
        if (currentMillis - previousMillis >= Ton) {
          systemState = PRE_ON;
        }
      }
      else if (Estado_boton == HIGH) {
        previousMillis = currentMillis;
      }
      break;

    case ON:
      if (Estado_boton == LOW) {
        if (currentMillis - previousMillis >= Ton) {
          systemState = PRE_OFF;
        }
      } else if (Estado_boton == HIGH) {
        previousMillis = currentMillis;
      }
      break;

    case PRE_OFF:
      if (Estado_boton == HIGH) {
        systemState = OFF;
      }
      break;

    case PRE_ON:
      if (Estado_boton == HIGH) {
        systemState = ON;
      }
      break;
  }
  return systemState;
}
void dataInput(float *param1, float *param2) { // Solo se encarga de recoger los valores ingresados por teclado
  String auxStr;
  inString = Serial.readString();
  Serial.println(inString);
  auxStr = inString.substring(0, inString.indexOf(","));
  *param1 = auxStr.toFloat();   //Guarda el valor en la direccion de memoria donde apunta el puntero param1
  auxStr = inString.substring(inString.indexOf(",") + 1); //Este mas uno es porque cogemos desde el valor de la coma, un numero adelante ya que sino cogeriamos la coma
  auxStr = auxStr.substring(0, auxStr.indexOf(","));
  *param2 = auxStr.toFloat();
  auxStr = inString.substring(inString.indexOf(",") + 1);
}
