/*
  Le Labo de Seb · Fiche 09 · L'horloge de 60 LED
  La dernière version, les corrections et l'aide : lelabodeseb.github.io/09

  Soixante LED, soixante minutes : le ruban, posé en cercle, devient une horloge.
    LED bleue    : les minutes (une LED par minute)
    LED orange   : les heures (elle avance de 5 LED par heure, comme la petite aiguille)
    point blanc  : les secondes
    une LED sur 5, très faible : les repères des heures
  L'heure vient d'Internet (horloges atomiques, heure de Paris, été comme hiver).
  De 22 h à 7 h, l'horloge baisse sa lumière.

  Branchements : ceux de la fiche 05.
    Petit câble du ruban dans la plaque d'essai, un fil par colonne
    Colonne du fil rouge (+5V) -> VIN     Colonne du fil blanc (GND) -> GND (voisine de VIN)
    Colonne du fil vert (DIN)  -> D13     (3 câbles mâle-femelle)

  Le ruban en cercle, un seul tour, LED vers l'extérieur, collé sur la tranche d'un rond de
  32 cm de diamètre et d'au moins 1 cm d'épaisseur : un mètre de ruban en fait juste le tour.
  Plus petit, le ruban se chevauche et l'heure est fausse. L'entrée (LED 0) en haut, les flèches dans le sens des
  aiguilles d'une montre.
  Ce programme remplace WLED sur la carte.

  Carte : « ESP32 Dev Module ». Bibliothèque : Adafruit NeoPixel.
*/

#include <WiFi.h>
#include <Adafruit_NeoPixel.h>

// À remplir : le Wi-Fi (2,4 GHz).
const char* WIFI_NOM = "NomDeTaBox";
const char* WIFI_MDP = "MotDePasse";

const int RUBAN = 13;             // fil vert (DIN) du ruban, par la plaque, sur D13
const int NB_LED = 60;
const int LUMIERE_JOUR = 40;      // sur 255 ; quelques LED seulement : l'USB suit sans peine
const int LUMIERE_NUIT = 8;

Adafruit_NeoPixel ruban(NB_LED, RUBAN, NEO_GRB + NEO_KHZ800);
const uint32_t HEURE   = Adafruit_NeoPixel::Color(255, 90, 0);
const uint32_t MINUTE  = Adafruit_NeoPixel::Color(0, 90, 255);
const uint32_t MELANGE = Adafruit_NeoPixel::Color(170, 0, 255);   // heure et minute sur la même LED
const uint32_t SECONDE = Adafruit_NeoPixel::Color(90, 90, 90);
const uint32_t REPERE  = Adafruit_NeoPixel::Color(32, 32, 32);   // reste visible la nuit, à LUMIERE_NUIT

// Si la box redémarre, la carte retente le Wi-Fi toutes les 30 secondes.
unsigned long dernierEssaiWifi = 0;
void garderWifi() {
  if (WiFi.status() != WL_CONNECTED && millis() - dernierEssaiWifi > 30000) {
    dernierEssaiWifi = millis();
    WiFi.reconnect();
  }
}

void setup() {
  ruban.begin();
  ruban.setBrightness(LUMIERE_JOUR);
  ruban.clear();
  ruban.show();
  WiFi.begin(WIFI_NOM, WIFI_MDP);
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org");
  struct tm t;
  while (!getLocalTime(&t, 100)) {          // la première LED clignote en rouge en attendant l'heure
    garderWifi();
    ruban.setPixelColor(0, ruban.Color(255, 0, 0)); ruban.show(); delay(400);
    ruban.setPixelColor(0, 0);                     ruban.show(); delay(400);
  }
}

void loop() {
  garderWifi();
  struct tm t;
  if (!getLocalTime(&t, 100)) return;

  bool nuit = t.tm_hour >= 22 || t.tm_hour < 7;
  ruban.setBrightness(nuit ? LUMIERE_NUIT : LUMIERE_JOUR);
  ruban.clear();
  for (int i = 0; i < NB_LED; i += 5) ruban.setPixelColor(i, REPERE);

  int heure = (t.tm_hour % 12) * 5 + t.tm_min / 12;   // la petite aiguille avance pendant l'heure
  ruban.setPixelColor(t.tm_sec, SECONDE);
  ruban.setPixelColor(t.tm_min, MINUTE);
  ruban.setPixelColor(heure, heure == t.tm_min ? MELANGE : HEURE);
  ruban.show();
  delay(200);
}
