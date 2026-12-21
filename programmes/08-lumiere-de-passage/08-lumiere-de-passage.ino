/*
  Le Labo de Seb · Fiche 08 · La lumière de passage
  La dernière version, les corrections et l'aide : lelabodeseb.github.io/08

  Quelqu'un passe devant le détecteur : la guirlande s'allume doucement, en vague,
  d'une lumière chaude. Elle s'éteint 30 secondes après le dernier mouvement.
  Les fiches 04 (le détecteur) et 05 (le ruban) réunies, sans Wi-Fi.

  Branchements :
    VIN -> bande + de la plaque (mâle-femelle)      GND (voisine de VIN) -> bande − (mâle-femelle)
    Petit câble du ruban : rouge dans la bande +, blanc dans la bande −, vert dans une colonne
    Colonne du fil vert -> D13 (mâle-femelle)
    Bande + -> Détecteur VCC (mâle-femelle)
    Détecteur GND -> GND (voisine de 3V3)            Détecteur OUT -> D4

  Ce programme remplace WLED sur la carte : pour retrouver la fiche 05, réinstalle WLED.

  Carte : « ESP32 Dev Module ». Bibliothèque : Adafruit NeoPixel.
*/

#include <Adafruit_NeoPixel.h>

const int DETECTEUR = 4;         // sortie OUT du détecteur sur D4
const int RUBAN = 13;            // fil vert (DIN) du ruban, par la plaque, sur D13
const int NB_LED = 60;

// Luminosité, sur 255. À 60, tout le ruban tire environ 0,5 A : l'USB suit.
// Ne dépasse pas 80.
const int LUMIERE_MAX = 60;
const unsigned long RESTE_ALLUME = 30000;   // 30 s après le dernier mouvement

Adafruit_NeoPixel ruban(NB_LED, RUBAN, NEO_GRB + NEO_KHZ800);
const uint32_t CHAUD = Adafruit_NeoPixel::Color(255, 147, 41);   // blanc chaud, comme une bougie

bool allume = false;
unsigned long dernierMouvement = 0;

void vagueAllumage() {
  ruban.setBrightness(LUMIERE_MAX);
  for (int i = 0; i < NB_LED; i++) {        // de l'entrée du ruban vers le bout
    ruban.setPixelColor(i, CHAUD);
    ruban.show();
    delay(15);
  }
}

void extinctionDouce() {
  for (int b = LUMIERE_MAX; b >= 0; b -= 2) {
    ruban.setBrightness(b);
    ruban.fill(CHAUD);
    ruban.show();
    delay(40);
  }
  ruban.clear();
  ruban.show();
}

void setup() {
  pinMode(DETECTEUR, INPUT);
  ruban.begin();
  ruban.clear();
  ruban.show();
  // Le détecteur chauffe une minute : la première LED clignote en bleu.
  ruban.setBrightness(LUMIERE_MAX);
  for (int s = 0; s < 60; s++) {
    ruban.setPixelColor(0, ruban.Color(0, 0, 255)); ruban.show(); delay(500);
    ruban.setPixelColor(0, 0);                     ruban.show(); delay(500);
  }
}

void loop() {
  if (digitalRead(DETECTEUR) == HIGH) {
    dernierMouvement = millis();
    if (!allume) {
      vagueAllumage();
      allume = true;
    }
  }
  if (allume && millis() - dernierMouvement > RESTE_ALLUME) {
    extinctionDouce();
    allume = false;
  }
  delay(20);
}
