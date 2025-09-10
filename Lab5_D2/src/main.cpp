#include <Arduino.h>
#include <LiquidCrystal.h>

// ======= LCD 4-bit: usas los mismos pines de tu Parte A =======
#define RS 33
#define EN 14
#define D4 27
#define D5 26
#define D6 25
#define D7 32
LiquidCrystal lcd(RS, EN, D4, D5, D6, D7);

// ======= ADCs (POT1 y POT2) =======
#define POT1_PIN 34   // POT1 debajo de "Pot1:"
#define POT2_PIN 35   // POT2 debajo de "Pot2:"

// ======= Botones (contador 8 bits) =======
#define BTN_INC 4     // incrementa contador
#define BTN_DEC 5     // decrementa contador

// ======= Estado del contador (8 bits) =======
uint8_t contador = 0;

// ======= Utilidad: imprimir campo fijo (limpia antes) =======
static void printField(uint8_t col, uint8_t row, const String& s, uint8_t width) {
  lcd.setCursor(col, row);
  for (uint8_t i = 0; i < width; ++i) lcd.print(' ');
  lcd.setCursor(col, row);
  lcd.print(s.substring(0, width));
}

// ======= Lectura con pequeño filtro exponencial =======
static int readADCfilt(int pin) {
  static float f1 = 0, f2 = 0;
  int raw = analogRead(pin);           // 0..4095
  float &acc = (pin == POT1_PIN) ? f1 : f2;
  acc = 0.85f * acc + 0.15f * raw;     // suavizado
  return (int)(acc + 0.5f);
}

// ======= Debounce y flanco (activo en LOW) =======
static bool edgePressed(uint8_t pin) {
  static uint8_t last[40] = {HIGH};
  static uint32_t t0[40] = {0};
  uint8_t idx = pin % 40;

  uint8_t r = digitalRead(pin);
  if (r != last[idx]) {
    // anti-rebote 35 ms
    if (millis() - t0[idx] > 35) {
      bool pressed = (r == LOW) && (last[idx] == HIGH);
      last[idx] = r;
      t0[idx] = millis();
      return pressed;
    }
  }
  return false;
}

void setup() {
  // LCD
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Pot1:    Pot2:    Cont:"); // Parte A

  // ADC
  analogReadResolution(12);  // 0..4095
  // Si tu core lo soporta: analogSetPinAttenuation(POT1_PIN, ADC_11db);
  // Si tu core lo soporta: analogSetPinAttenuation(POT2_PIN, ADC_11db);

  // Botones
  pinMode(BTN_INC, INPUT_PULLUP);
  pinMode(BTN_DEC, INPUT_PULLUP);
}

void loop() {
  // ====== Partes B y C: leer POT1 y POT2 simultáneamente ======
  int pot1_raw = readADCfilt(POT1_PIN);                 // 0..4095
  int pot2_raw = readADCfilt(POT2_PIN);                 // 0..4095
  float pot2_V  = (pot2_raw / 4095.0f) * 3.3f;          // voltaje para Pot2

  // Mostrar debajo de cada etiqueta (línea 1):
  // Reservamos ancho fijo para no "ensuciar" la línea.
  // Pot1 debajo de columna 0 (ancho 6): valor crudo
  printField(0, 1, String(pot1_raw), 6);

  // Pot2 debajo aprox. de columna 7 (ancho 6): voltaje con 2 decimales
  // Formato "x.xxV"
  char buf[8];
  snprintf(buf, sizeof(buf), "%.2fV", pot2_V);
  printField(7, 1, String(buf), 6);

  // ====== Parte D: contador 8 bits con dos botones ======
  if (edgePressed(BTN_INC)) {
    contador = contador + 1;   // wrap automático 0..255
  }
  if (edgePressed(BTN_DEC)) {
    contador = contador - 1;   // wrap automático 0..255
  }

  // Mostrar contador debajo de "Cont:" (columna ~13, ancho 3)
  // Se verá 0..255
  printField(13, 1, String(contador), 3);

  delay(40);  // tasa de actualización cómoda
}
