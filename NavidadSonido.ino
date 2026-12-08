/*
  Navidad Sonido - Villancicos para el árbol con ESP32 + buzzer pasivo
  ---------------------------------------------------------------------
  Replica el "sonidito" de las series de luces navideñas: toca villancicos
  en bucle y (opcional) hace parpadear dos LEDs/canales al ritmo de cada nota.

  Conexiones (ver README.md):
    BUZZER_PIN (GPIO 23) -> resistencia 100 ohm -> (+) buzzer PASIVO, (-) a GND
    LED_A_PIN  (GPIO 25) -> resistencia 220 ohm -> LED -> GND   (opcional)
    LED_B_PIN  (GPIO 26) -> resistencia 220 ohm -> LED -> GND   (opcional)
    BOTON_PIN  (GPIO 0)  -> botón BOOT de la placa: siguiente canción

  Compatible con Arduino-ESP32 core 2.x y 3.x (usa tone()/noTone()).
*/

#include <Arduino.h>

// ---------------- Configuración ----------------
const int BUZZER_PIN = 23;
const int LED_A_PIN  = 25;
const int LED_B_PIN  = 26;
const int BOTON_PIN  = 0;      // botón BOOT integrado

const int  TEMPO_MS_SEMICORCHEA = 110;  // duración de 1/16; súbelo para más lento
const int  PAUSA_ENTRE_CANCIONES = 1500; // ms
const bool USAR_LEDS = true;

// ---------------- Notas (Hz) ----------------
#define REST 0
#define NB3  247
#define NC4  262
#define ND4  294
#define NE4  330
#define NF4  349
#define NFS4 370
#define NG4  392
#define NA4  440
#define NB4  494
#define NC5  523
#define ND5  587
#define NE5  659
#define NF5  698
#define NFS5 740
#define NG5  784
#define NA5  880
#define NB5  988
#define NC6  1047
#define ND6  1175
#define NE6  1319
#define NF6  1397

// Cada nota: {frecuencia, duración en semicorcheas (1/16)}
struct Nota { uint16_t freq; uint8_t dur; };

// Duraciones útiles
#define D16 1   // semicorchea
#define D8  2   // corchea
#define D8P 3   // corchea con puntillo
#define D4  4   // negra
#define D4P 6   // negra con puntillo
#define D2  8   // blanca
#define D2P 12  // blanca con puntillo
#define D1  16  // redonda

// ---------------- Canciones (dominio público) ----------------

// Jingle Bells (estrofa "Dashing through the snow" + estribillo)
const Nota jingleBells[] = {
  // Estrofa
  {NG4,D4},{NE5,D4},{ND5,D4},{NC5,D4},
  {NG4,D2P},{NG4,D8},{NG4,D8},
  {NG4,D4},{NE5,D4},{ND5,D4},{NC5,D4},
  {NA4,D1},
  {NA4,D4},{NF5,D4},{NE5,D4},{ND5,D4},
  {NB4,D1},
  {NG5,D4},{NG5,D4},{NF5,D4},{ND5,D4},
  {NE5,D1},
  {NG4,D4},{NE5,D4},{ND5,D4},{NC5,D4},
  {NG4,D1},
  {NG4,D4},{NE5,D4},{ND5,D4},{NC5,D4},
  {NA4,D2P},{NA4,D4},
  {NA4,D4},{NF5,D4},{NE5,D4},{ND5,D4},
  {NG5,D4},{NG5,D4},{NG5,D4},{NG5,D4},
  {NA5,D4},{NG5,D4},{NF5,D4},{ND5,D4},
  {NC5,D2},{NG5,D2},
  // Estribillo
  {NE5,D4},{NE5,D4},{NE5,D2},
  {NE5,D4},{NE5,D4},{NE5,D2},
  {NE5,D4},{NG5,D4},{NC5,D4P},{ND5,D8},
  {NE5,D1},
  {NF5,D4},{NF5,D4},{NF5,D4P},{NF5,D8},
  {NF5,D4},{NE5,D4},{NE5,D4},{NE5,D8},{NE5,D8},
  {NE5,D4},{ND5,D4},{ND5,D4},{NE5,D4},
  {ND5,D2},{NG5,D2},
  {NE5,D4},{NE5,D4},{NE5,D2},
  {NE5,D4},{NE5,D4},{NE5,D2},
  {NE5,D4},{NG5,D4},{NC5,D4P},{ND5,D8},
  {NE5,D1},
  {NF5,D4},{NF5,D4},{NF5,D4P},{NF5,D8},
  {NF5,D4},{NE5,D4},{NE5,D4},{NE5,D8},{NE5,D8},
  {NG5,D4},{NG5,D4},{NF5,D4},{ND5,D4},
  {NC5,D1},
};

// We Wish You a Merry Christmas (3/4)
const Nota weWish[] = {
  {ND5,D4},
  {NG5,D4},{NG5,D8},{NA5,D8},{NG5,D8},{NFS5,D8},
  {NE5,D4},{NE5,D4},{NE5,D4},
  {NA5,D4},{NA5,D8},{NB5,D8},{NA5,D8},{NG5,D8},
  {NFS5,D4},{ND5,D4},{ND5,D4},
  {NB5,D4},{NB5,D8},{NC6,D8},{NB5,D8},{NA5,D8},
  {NG5,D4},{NE5,D4},{ND5,D8},{ND5,D8},
  {NE5,D4},{NA5,D4},{NFS5,D4},
  {NG5,D2},
  // "Good tidings we bring..."
  {ND5,D4},
  {NG5,D4},{NG5,D4},{NG5,D4},
  {NFS5,D2},{NFS5,D4},
  {NG5,D4},{NFS5,D4},{NE5,D4},
  {ND5,D2},{NA5,D4},
  {NB5,D4},{NA5,D4},{NG5,D4},
  {ND6,D4},{ND5,D4},{ND5,D8},{ND5,D8},
  {NE5,D4},{NA5,D4},{NFS5,D4},
  {NG5,D2},
  // Otra vez "We wish you a merry Christmas..."
  {ND5,D4},
  {NG5,D4},{NG5,D8},{NA5,D8},{NG5,D8},{NFS5,D8},
  {NE5,D4},{NE5,D4},{NE5,D4},
  {NA5,D4},{NA5,D8},{NB5,D8},{NA5,D8},{NG5,D8},
  {NFS5,D4},{ND5,D4},{ND5,D4},
  {NB5,D4},{NB5,D8},{NC6,D8},{NB5,D8},{NA5,D8},
  {NG5,D4},{NE5,D4},{ND5,D8},{ND5,D8},
  {NE5,D4},{NA5,D4},{NFS5,D4},
  {NG5,D2P},
};

// Noche de Paz / Silent Night (6/8)
const Nota nocheDePaz[] = {
  {NG4,D8P},{NA4,D16},{NG4,D8},{NE4,D4P*2},
  {NG4,D8P},{NA4,D16},{NG4,D8},{NE4,D4P*2},
  {ND5,D4},{ND5,D8},{NB4,D4P*2},
  {NC5,D4},{NC5,D8},{NG4,D4P*2},
  {NA4,D4},{NA4,D8},{NC5,D8P},{NB4,D16},{NA4,D8},
  {NG4,D8P},{NA4,D16},{NG4,D8},{NE4,D4P*2},
  {NA4,D4},{NA4,D8},{NC5,D8P},{NB4,D16},{NA4,D8},
  {NG4,D8P},{NA4,D16},{NG4,D8},{NE4,D4P*2},
  {ND5,D4},{ND5,D8},{NF5,D8P},{ND5,D16},{NB4,D8},
  {NC5,D4P*2},{NE5,D4P*2},
  {NC5,D8P},{NG4,D16},{NE4,D8},{NG4,D8P},{NF4,D16},{ND4,D8},
  {NC4,D4P*4},
};

// Deck the Halls
const Nota deckTheHalls[] = {
  {NG5,D4P},{NF5,D8},{NE5,D4},{ND5,D4},
  {NC5,D4},{ND5,D4},{NE5,D4},{NC5,D4},
  {ND5,D8},{NE5,D8},{NF5,D8},{ND5,D8},{NE5,D4P},{ND5,D8},
  {NC5,D4},{NB4,D4},{NC5,D2},
  {NG5,D4P},{NF5,D8},{NE5,D4},{ND5,D4},
  {NC5,D4},{ND5,D4},{NE5,D4},{NC5,D4},
  {ND5,D8},{NE5,D8},{NF5,D8},{ND5,D8},{NE5,D4P},{ND5,D8},
  {NC5,D4},{NB4,D4},{NC5,D2},
  {ND5,D4P},{NE5,D8},{NF5,D4},{ND5,D4},
  {NE5,D4P},{NF5,D8},{NG5,D4},{ND5,D4},
  {NE5,D8},{NFS5,D8},{NG5,D4},{NA5,D8},{NB5,D8},{NC6,D4},
  {NB5,D4},{NA5,D4},{NG5,D2},
  {NG5,D4P},{NF5,D8},{NE5,D4},{ND5,D4},
  {NC5,D4},{ND5,D4},{NE5,D4},{NC5,D4},
  {NA5,D8},{NA5,D8},{NA5,D8},{NA5,D8},{NG5,D4P},{NF5,D8},
  {NE5,D4},{ND5,D4},{NC5,D2},
};

// repeticiones: cuántas veces seguidas se toca cada canción (súbelo para alargarlas)
struct Cancion { const char* nombre; const Nota* notas; size_t largo; uint8_t repeticiones; };

#define CANCION(nombre, arr, reps) { nombre, arr, sizeof(arr) / sizeof(arr[0]), reps }

const Cancion canciones[] = {
  CANCION("Jingle Bells", jingleBells, 2),
  CANCION("We Wish You a Merry Christmas", weWish, 2),
  CANCION("Noche de Paz", nocheDePaz, 3),
  CANCION("Deck the Halls", deckTheHalls, 3),
};
const size_t NUM_CANCIONES = sizeof(canciones) / sizeof(canciones[0]);

// ---------------- Estado ----------------
size_t cancionActual = 0;
bool   saltar = false;
bool   ledToggle = false;

bool botonPresionado() {
  static uint32_t ultimo = 0;
  if (digitalRead(BOTON_PIN) == LOW && millis() - ultimo > 300) {
    ultimo = millis();
    return true;
  }
  return false;
}

void ponerLeds(bool sonando) {
  if (!USAR_LEDS) return;
  if (!sonando) {
    digitalWrite(LED_A_PIN, LOW);
    digitalWrite(LED_B_PIN, LOW);
    return;
  }
  digitalWrite(LED_A_PIN, ledToggle ? HIGH : LOW);
  digitalWrite(LED_B_PIN, ledToggle ? LOW : HIGH);
}

// Espera ms milisegundos revisando el botón. Devuelve false si hay que saltar.
bool esperar(uint32_t ms) {
  uint32_t inicio = millis();
  while (millis() - inicio < ms) {
    if (botonPresionado()) { saltar = true; return false; }
    delay(2);
  }
  return true;
}

bool tocarNota(const Nota& n) {
  uint32_t total = (uint32_t)n.dur * TEMPO_MS_SEMICORCHEA;
  uint32_t sonido = total * 85 / 100;   // 85% suena, 15% silencio (articulación)
  if (n.freq == REST) {
    noTone(BUZZER_PIN);
    ponerLeds(false);
    return esperar(total);
  }
  ledToggle = !ledToggle;
  ponerLeds(true);
  tone(BUZZER_PIN, n.freq);
  if (!esperar(sonido)) { noTone(BUZZER_PIN); return false; }
  noTone(BUZZER_PIN);
  return esperar(total - sonido);
}

void tocarCancion(const Cancion& c) {
  Serial.printf("Tocando: %s (x%u)\n", c.nombre, c.repeticiones);
  for (uint8_t r = 0; r < c.repeticiones && !saltar; r++) {
    for (size_t i = 0; i < c.largo; i++) {
      if (!tocarNota(c.notas[i])) break;
    }
    noTone(BUZZER_PIN);
    if (r + 1 < c.repeticiones && !saltar) esperar(TEMPO_MS_SEMICORCHEA * D2);  // respiro entre vueltas
  }
  noTone(BUZZER_PIN);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BOTON_PIN, INPUT_PULLUP);
  if (USAR_LEDS) {
    pinMode(LED_A_PIN, OUTPUT);
    pinMode(LED_B_PIN, OUTPUT);
  }
  Serial.println("Navidad Sonido listo. Presiona BOOT para cambiar de cancion.");
}

void loop() {
  saltar = false;
  tocarCancion(canciones[cancionActual]);
  cancionActual = (cancionActual + 1) % NUM_CANCIONES;
  ponerLeds(false);
  if (!saltar) esperar(PAUSA_ENTRE_CANCIONES);
}
