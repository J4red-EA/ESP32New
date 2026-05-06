#include <Wire.h> 
#include <LiquidCrystal_I2C.h>
#include "BluetoothSerial.h"

// Configuración LCD: dirección 0x27, 16 columnas, 2 filas
LiquidCrystal_I2C lcd(0x27, 16, 2); 
BluetoothSerial SerialBT;

// Pines Motores
int IN1 = 26; int IN2 = 27; int IN3 = 14; int IN4 = 12;

// Pin Sensor Herradura (H2010) conectado al pin 18 (columna S)
const int pinSensor = 18; 
volatile long contadorPulsos = 0; 

// Interrupción para contar pulsos sin detener el programa
void IRAM_ATTR contarPulso() {
  contadorPulsos++;
}

void setup() {
  // Configuración de motores
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  
  // Configuración del sensor
  pinMode(pinSensor, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(pinSensor), contarPulso, FALLING);

  // Inicializar LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("SISTEMA ACTIVO");
  
  stopCar();
  SerialBT.begin("ESP32_CAR"); 
}

void loop() {
  // Mostrar únicamente los pulsos en la segunda fila
  lcd.setCursor(0, 1);
  lcd.print("Pulsos: ");
  lcd.print(contadorPulsos);
  lcd.print("       "); // Espacios para borrar dígitos sobrantes al decrecer

  // Control por Bluetooth
  if (SerialBT.available()) {
    char c = SerialBT.read();
    if (c == 'F') forward();
    else if (c == 'B') back();
    else if (c == 'L') left();
    else if (c == 'R') right();
    else if (c == 'S') stopCar();
  }
}

void forward(){
  digitalWrite(IN1,1); digitalWrite(IN2,0);
  digitalWrite(IN3,1); digitalWrite(IN4,0);
}

void back(){
  digitalWrite(IN1,0); digitalWrite(IN2,1);
  digitalWrite(IN3,0); digitalWrite(IN4,1);
}

void left(){
  digitalWrite(IN1,0); digitalWrite(IN2,1);
  digitalWrite(IN3,1); digitalWrite(IN4,0);
}

void right(){
  digitalWrite(IN1,1); digitalWrite(IN2,0);
  digitalWrite(IN3,0); digitalWrite(IN4,1);
}

void stopCar(){
  digitalWrite(IN1,0); digitalWrite(IN2,0);
  digitalWrite(IN3,0); digitalWrite(IN4,0);
}