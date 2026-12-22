/*
  Le Labo de Seb · Fiche 06 · L'alerte fenêtre oubliée
  La dernière version, les corrections et l'aide : lelabodeseb.github.io/06

  Le montage de la fiche 01 surveille la pièce : si la température chute d'un coup
  (une fenêtre restée ouverte en hiver), les téléphones reçoivent une alerte. Une
  seconde notification prévient quand la température remonte.

  Branchements : exactement ceux de la fiche 01.
    Capteur +    -> 3V3                     Écran GND -> GND (celle voisine de VIN)
    Capteur out  -> D4                      Écran VCC -> VIN
    Capteur -    -> GND (voisine de 3V3)    Écran SDA -> D13
                                            Écran SCL -> D14

  Notifications par ntfy.sh (gratuit, sans compte) : le même sujet que la fiche 02
  convient, les alertes arrivent alors sur les mêmes téléphones.

  Carte : « ESP32 Dev Module ». Bibliothèques : LiquidCrystal I2C, DHT sensor library.
*/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// À remplir : le Wi-Fi (2,4 GHz) et le sujet ntfy.
const char* WIFI_NOM = "NomDeTaBox";
const char* WIFI_MDP = "MotDePasse";
const char* SUJET    = "TonSujetSecret";

const float CHUTE = 1.5;          // alerte si la pièce perd 1,5 °C ou plus en 10 minutes
const float REMONTEE = 0.5;       // « refermée » quand elle a repris 0,5 °C depuis le plus froid

LiquidCrystal_I2C ecran(0x27, 16, 2);
DHT capteur(4, DHT22);            // le fil « out » du capteur sur D4
const char DEGRE = (char)223;

const int N = 20;                 // 20 mesures, une toutes les 30 secondes : 10 minutes
float mesures[N];
int nbMesures = 0, indice = 0;
bool alerte = false;
float plusFroid = 99;
unsigned long derniereMesure = 0;

bool repond(uint8_t adresse) {
  Wire.beginTransmission(adresse);
  return Wire.endTransmission() == 0;
}

bool envoie(const char* titreEncode, const String& message, const char* emoji) {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url = String("https://ntfy.sh/") + SUJET + "?title=" + titreEncode + "&tags=" + emoji + "&priority=high";
  if (!http.begin(client, url)) return false;
  int code = http.POST(message);
  http.end();
  return code == 200;
}

// Si la box redémarre, la carte retente le Wi-Fi toutes les 30 secondes.
unsigned long dernierEssaiWifi = 0;
void garderWifi() {
  if (WiFi.status() != WL_CONNECTED && millis() - dernierEssaiWifi > 30000) {
    dernierEssaiWifi = millis();
    WiFi.reconnect();
  }
}

void ligne(int n, const char* texte) {
  char l[17];
  snprintf(l, sizeof l, "%-16s", texte);
  ecran.setCursor(0, n);
  ecran.print(l);
}

void setup() {
  Wire.begin(13, 14);                       // SDA sur D13, SCL sur D14
  if (!repond(0x27)) ecran = LiquidCrystal_I2C(0x3F, 16, 2);
  ecran.init();
  ecran.backlight();
  capteur.begin();
  ligne(0, "Fenetre oubliee");
  ligne(1, "Wi-Fi...");
  WiFi.begin(WIFI_NOM, WIFI_MDP);
  while (WiFi.status() != WL_CONNECTED) { garderWifi(); delay(300); }
  ligne(1, "Je me cale...");
}

void loop() {
  garderWifi();
  if (millis() - derniereMesure < 30000 && derniereMesure != 0) return;
  derniereMesure = millis();

  float ici = capteur.readTemperature();
  float humidite = capteur.readHumidity();
  if (isnan(ici)) { ligne(1, "Capteur muet"); return; }

  char l[17];
  snprintf(l, sizeof l, "Ici %4.1f%cC %3.0f%%", ici, DEGRE, humidite);
  ligne(0, l);

  float ilYa10min = mesures[indice];        // la plus ancienne des 20 mesures
  mesures[indice] = ici;
  indice = (indice + 1) % N;
  if (nbMesures < N) {                      // les 10 premières minutes : on observe
    nbMesures++;
    snprintf(l, sizeof l, "Je me cale %2d/%d", nbMesures, N);
    ligne(1, l);
    return;
  }

  float chute = ilYa10min - ici;
  if (!alerte && chute >= CHUTE) {
    String msg = "La pièce a perdu " + String(chute, 1) + " °C en 10 minutes (" + String(ilYa10min, 1) + " → " + String(ici, 1) + " °C).";
    if (envoie("Fen%C3%AAtre%20ouverte%20%3F", msg, "snowflake")) {   // sinon, on réessaie dans 30 s
      alerte = true;
      plusFroid = ici;
    }
  }
  if (alerte) {
    if (ici < plusFroid) plusFroid = ici;
    if (ici >= plusFroid + REMONTEE) {
      if (envoie("Fen%C3%AAtre%20referm%C3%A9e%20%3F", "La température remonte : " + String(ici, 1) + " °C.", "white_check_mark")) {
        alerte = false;
        for (int i = 0; i < N; i++) mesures[i] = ici;   // on repart de cette température
      }
    }
  }

  if (alerte)              ligne(1, "Fenetre ouverte?");
  else if (chute >= 0.5)   { snprintf(l, sizeof l, "-%.1f%cC en 10 min", chute, DEGRE); ligne(1, l); }
  else                     ligne(1, "Tout est calme");
}
