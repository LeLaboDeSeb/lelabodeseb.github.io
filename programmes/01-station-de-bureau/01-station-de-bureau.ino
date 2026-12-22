/*
  Le Labo de Seb · Fiche 01 · La station de bureau
  La dernière version, les corrections et l'aide : lelabodeseb.github.io/01

  L'heure exacte, la température dehors à Anse et le climat de la pièce,
  sur l'écran 16×2.

  Carte : « ESP32 Dev Module » (gestionnaire de cartes : esp32 par Espressif Systems).
  Bibliothèques (gestionnaire de bibliothèques) :
    - LiquidCrystal I2C (Frank de Brabander)
    - DHT sensor library (Adafruit), avec Adafruit Unified Sensor si on te le propose
    - ArduinoJson (Benoit Blanchon), version 7

  Branchements : 7 câbles femelle-femelle, directement sur les broches de la carte
  (pas de plaque d'essai), une broche par câble.
    Capteur +    -> 3V3                     Écran GND -> GND (celle voisine de VIN)
    Capteur out  -> D4                      Écran VCC -> VIN (le 5 V de l'USB)
    Capteur -    -> GND (voisine de 3V3)    Écran SDA -> D13
                                            Écran SCL -> D14
  C'est le branchement que Freenove publie pour cet écran avec un ESP32
  (VCC sur le 5 V, SDA sur 13, SCL sur 14). Ne jamais utiliser D12 pour l'écran :
  tirée vers le haut au démarrage, elle empêche la carte de démarrer.
*/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// À remplir : le nom et le mot de passe de ton Wi-Fi (le réseau 2,4 GHz de la box).
const char* WIFI_NOM = "NomDeTaBox";
const char* WIFI_MDP = "MotDePasse";

// La météo vient d'Open-Meteo : gratuite, sans compte ni clé. Ici, le centre d'Anse.
const char* METEO_URL =
  "https://api.open-meteo.com/v1/forecast?latitude=45.936&longitude=4.719&current=temperature_2m";

LiquidCrystal_I2C ecran(0x27, 16, 2);  // adresse 0x27, ou 0x3F selon la puce : vérifiée au démarrage
DHT capteur(4, DHT22);                 // le fil « out » du capteur sur D4

const char DEGRE = (char)223;          // le signe ° dans l'alphabet de l'écran

float dehors = NAN;                    // la température à Anse, mise à jour toutes les 10 minutes
unsigned long derniereMeteo = 0;

// Si le Wi-Fi manque ou que la box redémarre, la carte retente toutes les 30 secondes.
unsigned long dernierEssaiWifi = 0;
void garderWifi() {
  if (WiFi.status() != WL_CONNECTED && millis() - dernierEssaiWifi > 30000) {
    dernierEssaiWifi = millis();
    WiFi.reconnect();
  }
}

void litMeteo() {
  WiFiClientSecure client;
  client.setInsecure();                // pas de vérification du certificat : suffisant pour la météo
  HTTPClient http;
  if (http.begin(client, METEO_URL)) {
    if (http.GET() == 200) {
      JsonDocument doc;
      if (!deserializeJson(doc, http.getString())) {
        dehors = doc["current"]["temperature_2m"].as<float>();
      }
    }
    http.end();
  }
}

// Vrai si un composant répond à cette adresse sur le bus I2C.
bool repond(uint8_t adresse) {
  Wire.beginTransmission(adresse);
  return Wire.endTransmission() == 0;
}

void setup() {
  Wire.begin(13, 14);                  // SDA sur D13, SCL sur D14
  if (!repond(0x27)) {
    ecran = LiquidCrystal_I2C(0x3F, 16, 2);  // l'autre version de la puce de l'écran
  }
  ecran.init();
  ecran.backlight();
  ecran.print("Bonjour Seb !");
  capteur.begin();

  ecran.setCursor(0, 1);
  ecran.print("Wi-Fi...");
  WiFi.begin(WIFI_NOM, WIFI_MDP);
  while (WiFi.status() != WL_CONNECTED) {
    garderWifi();
    delay(300);
  }

  // L'heure de Paris, été comme hiver, réglée sur des horloges atomiques par Internet.
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org");
  litMeteo();
  derniereMeteo = millis();
  ecran.clear();
}

void loop() {
  garderWifi();
  // La météo toutes les 10 minutes, ou toutes les 30 secondes tant qu'elle n'est pas arrivée.
  unsigned long attente = isnan(dehors) ? 30UL * 1000 : 10UL * 60 * 1000;
  if (millis() - derniereMeteo > attente) {
    litMeteo();
    derniereMeteo = millis();
  }

  char hhmm[6] = "--:--";
  struct tm heure;
  if (getLocalTime(&heure, 100)) {
    snprintf(hhmm, sizeof hhmm, "%02d:%02d", heure.tm_hour, heure.tm_min);
  }
  float ici = capteur.readTemperature();
  float humidite = capteur.readHumidity();

  ecran.setCursor(0, 0);               // ligne du haut :  21:42 Anse   4°C
  ecran.printf("%s Anse %3.0f%cC", hhmm, dehors, DEGRE);
  ecran.setCursor(0, 1);               // ligne du bas  :  Ici 20.5°C  48%
  ecran.printf("Ici %4.1f%cC %3.0f%% ", ici, DEGRE, humidite);

  delay(2000);
}
