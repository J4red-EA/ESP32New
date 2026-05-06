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

// --- Variables para MODO AUTO y Odometría ---
bool enModoAuto = false;
const float CM_POR_PULSO = 1.02; // Ajusta esto según el tamaño de tu rueda
String tramaRecibida = "";

struct Segmento {
  int distancia;
  int angulo;
};
Segmento ruta[50]; 
int totalSegmentos = 0;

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
  mostrarModoManual(); // Mostrar MODO MANUAL desde el inicio
  
  stopCar();
  SerialBT.begin("ESP32_CAR"); 
}

void loop() {
  // Si estamos en MODO MANUAL, actualizamos los pulsos en la fila 2
  if (!enModoAuto) {
    lcd.setCursor(0, 1);
    lcd.print("Pulsos: ");
    lcd.print(contadorPulsos);
    lcd.print("       "); 
  }

  // Control por Bluetooth
  if (SerialBT.available()) {
    char c = SerialBT.read();

    // 1. EVALUAR COMANDOS MANUALES (Respuesta sin demora)
    if (c == 'F' || c == 'B' || c == 'L' || c == 'R' || c == 'S') {
      enModoAuto = false;
      tramaRecibida = ""; // Limpiar buffer de ruta
      mostrarModoManual(); // Asegurar que diga MODO MANUAL

      if (c == 'F') forward();
      else if (c == 'B') back();
      else if (c == 'L') left();
      else if (c == 'R') right();
      else if (c == 'S') stopCar();
    }
    // 2. EVALUAR RECEPCIÓN DE RUTA AUTÓNOMA
    else {
      tramaRecibida += c;
      
      // Si llega el comando END de C#, iniciamos el MODO AUTO
      if (tramaRecibida.endsWith("END")) {
        decodificarRuta(tramaRecibida);
        tramaRecibida = ""; 
        ejecutarRutaAutonoma();
      }
    }
  }
}

// --- FUNCIONES DE TRAYECTORIA Y PANTALLA ---

void mostrarModoManual() {
  lcd.setCursor(0, 0);
  lcd.print("MODO MANUAL     "); // Espacios para limpiar textos largos
}

void decodificarRuta(String trama) {
  totalSegmentos = 0;
  int inicioPunto = trama.indexOf(';');
  
  while (inicioPunto != -1) {
    int finPunto = trama.indexOf(';', inicioPunto + 1);
    if (finPunto == -1) break;
    
    String fragmento = trama.substring(inicioPunto + 1, finPunto);
    if (fragmento.startsWith("D:")) {
      int comaIndex = fragmento.indexOf(',');
      ruta[totalSegmentos].distancia = fragmento.substring(2, comaIndex).toInt();
      ruta[totalSegmentos].angulo = fragmento.substring(comaIndex + 3).toInt();
      totalSegmentos++;
    }
    inicioPunto = finPunto;
  }
}

void ejecutarRutaAutonoma() {
  enModoAuto = true;
  
  for (int i = 0; i < totalSegmentos; i++) {
    int distObjetivo = ruta[i].distancia;
    
    ejecutarGiro(ruta[i].angulo); // Gira primero

    contadorPulsos = 0; 
    float distRecorrida = 0.0;
    forward(); // Avanza

    // Bucle del segmento actual
    while (distRecorrida < distObjetivo) {
      // Parada de emergencia con botón 'S'
      if (SerialBT.available() && SerialBT.read() == 'S') {
        stopCar();
        enModoAuto = false;
        mostrarModoManual();
        return;
      }

      distRecorrida = contadorPulsos * CM_POR_PULSO;
      float distRestante = distObjetivo - distRecorrida;
      if (distRestante < 0) distRestante = 0;

      // ACTUALIZACIÓN DE LCD EN TIEMPO REAL (MODO AUTO)
      lcd.setCursor(0, 0);
      lcd.print("MODO AUTO Seg:"); lcd.print(i + 1); lcd.print(" ");
      lcd.setCursor(0, 1);
      lcd.print("Resta: "); lcd.print(distRestante, 1); lcd.print("cm  "); 
      
      delay(30); // Previene parpadeos feos en el LCD
    }
    
    stopCar();
    delay(500); // Pausa entre segmentos
  }

  // Al terminar la ruta, regresa automáticamente a manual
  enModoAuto = false;
  mostrarModoManual();
}

void ejecutarGiro(int grados) {
  if (grados == 0) return;
  int tiempoGiro = abs(grados) * 10; // Calibrar este '10' según tus motores
  
  if (grados > 0) right();
  else left();
  
  delay(tiempoGiro);
  stopCar();
  delay(300);
}

// --- FUNCIONES DE MOVIMIENTO ORIGINALES ---
void forward(){ digitalWrite(IN1,1); digitalWrite(IN2,0); digitalWrite(IN3,1); digitalWrite(IN4,0); }
void back(){ digitalWrite(IN1,0); digitalWrite(IN2,1); digitalWrite(IN3,0); digitalWrite(IN4,1); }
void left(){ digitalWrite(IN1,0); digitalWrite(IN2,1); digitalWrite(IN3,1); digitalWrite(IN4,0); }
void right(){ digitalWrite(IN1,1); digitalWrite(IN2,0); digitalWrite(IN3,0); digitalWrite(IN4,1); }
void stopCar(){ digitalWrite(IN1,0); digitalWrite(IN2,0); digitalWrite(IN3,0); digitalWrite(IN4,0); }
