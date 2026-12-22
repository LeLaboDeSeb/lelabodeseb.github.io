/*
  Le Labo de Seb · Fiche 07 · Les avions d'Anse
  La dernière version, les corrections et l'aide : lelabodeseb.github.io/07

  Les avions qui volent à moins de 46 km du centre d'Anse, en direct sur l'écran :
  indicatif, type d'appareil, altitude, distance et direction. Le plus proche d'abord,
  puis les suivants, un toutes les 4 secondes.

  Les données viennent d'adsb.fi (gratuit, sans compte, pour un usage personnel) :
  des milliers de passionnés captent les signaux que les avions émettent eux-mêmes.

  Branchements (les mêmes que l'écran de la fiche 01) :
    Écran GND -> GND (celle voisine de VIN)    Écran SDA -> D13
    Écran VCC -> VIN                           Écran SCL -> D14

  Carte : « ESP32 Dev Module ». Bibliothèques : LiquidCrystal I2C, ArduinoJson.
*/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// À remplir : le Wi-Fi (2,4 GHz).
const char* WIFI_NOM = "NomDeTaBox";
const char* WIFI_MDP = "MotDePasse";

// Le centre d'Anse, et un rayon de 25 milles nautiques (46 km).
const char* URL = "https://opendata.adsb.fi/api/v3/lat/45.936/lon/4.719/dist/25";

LiquidCrystal_I2C ecran(0x27, 16, 2);

struct Avion { char indicatif[9]; char type[5]; int altitude; float distance; float direction; };
const int MAX = 8;
Avion avions[MAX];
int nbAvions = 0, montre = 0;
unsigned long dernierReleve = 0, dernierAffichage = 0;
bool premier = true;
int echecs = 0;                           // relevés ratés d'affilée

bool repond(uint8_t adresse) {
  Wire.beginTransmission(adresse);
  return Wire.endTransmission() == 0;
}

// Si la box redémarre, la carte retente le Wi-Fi toutes les 30 secondes.
unsigned long dernierEssaiWifi = 0;
void garderWifi() {
  if (WiFi.status() != WL_CONNECTED && millis() - dernierEssaiWifi > 30000) {
    dernierEssaiWifi = millis();
    WiFi.reconnect();
  }
}

const char* boussole(float degres) {      // la direction vue depuis la maison
  const char* points[] = {"N", "NE", "E", "SE", "S", "SO", "O", "NO"};
  return points[(int)((degres + 22.5) / 45) % 8];
}

bool releve() {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.useHTTP10(true);                   // réponse d'un seul bloc, lue au fil de l'eau
  if (!http.begin(client, URL)) return false;
  if (http.GET() != 200) { http.end(); return false; }

  JsonDocument filtre;                    // on ne garde que ce qui sert
  filtre["ac"][0]["flight"] = true;
  filtre["ac"][0]["t"] = true;
  filtre["ac"][0]["alt_baro"] = true;
  filtre["ac"][0]["dst"] = true;
  filtre["ac"][0]["dir"] = true;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filtre));
  http.end();
  if (err) return false;

  nbAvions = 0;
  for (JsonObject a : doc["ac"].as<JsonArray>()) {
    if (a["dst"].isNull()) continue;
    Avion av;
    strlcpy(av.indicatif, a["flight"] | "?", sizeof av.indicatif);
    for (int i = strlen(av.indicatif) - 1; i >= 0 && av.indicatif[i] == ' '; i--) av.indicatif[i] = 0;
    strlcpy(av.type, a["t"] | "", sizeof av.type);
    if (a["alt_baro"].isNull())               av.altitude = -1;   // altitude inconnue
    else if (a["alt_baro"].is<const char*>()) av.altitude = 0;    // "ground" : au sol
    else av.altitude = (int)(a["alt_baro"].as<float>() * 0.3048); // pieds -> mètres
    av.distance = a["dst"].as<float>() * 1.852;                                                    // milles nautiques -> km
    av.direction = a["dir"] | 0.0f;
    // rangement du plus proche au plus loin, on garde les 8 premiers
    int i = nbAvions < MAX ? nbAvions++ : MAX;
    while (i > 0 && avions[i - 1].distance > av.distance) {
      if (i < MAX) avions[i] = avions[i - 1];
      i--;
    }
    if (i < MAX) avions[i] = av;
  }
  return true;
}

void affiche() {
  char l1[17], l2[17];
  if (echecs >= 2 || (echecs && nbAvions == 0)) {
    snprintf(l1, sizeof l1, "%-16s", "Pas de reseau");
    snprintf(l2, sizeof l2, "%-16s", "je reessaie...");
  } else if (nbAvions == 0) {
    snprintf(l1, sizeof l1, "%-16s", "Ciel vide");
    snprintf(l2, sizeof l2, "%-16s", "a moins de 46 km");
  } else {
    Avion& a = avions[montre % nbAvions];
    snprintf(l1, sizeof l1, "%-8s%8s", a.indicatif, a.type);
    if (a.altitude > 0)       snprintf(l2, sizeof l2, "%5dm  %2dkm  %-2s", a.altitude, (int)a.distance, boussole(a.direction));
    else if (a.altitude == 0) snprintf(l2, sizeof l2, "  sol   %2dkm  %-2s", (int)a.distance, boussole(a.direction));
    else                      snprintf(l2, sizeof l2, "    ?   %2dkm  %-2s", (int)a.distance, boussole(a.direction));
  }
  ecran.setCursor(0, 0); ecran.print(l1);
  ecran.setCursor(0, 1); ecran.print(l2);
}

void setup() {
  Wire.begin(13, 14);                       // SDA sur D13, SCL sur D14
  if (!repond(0x27)) ecran = LiquidCrystal_I2C(0x3F, 16, 2);
  ecran.init();
  ecran.backlight();
  ecran.print("Avions d'Anse");
  ecran.setCursor(0, 1);
  ecran.print("Wi-Fi...");
  WiFi.begin(WIFI_NOM, WIFI_MDP);
  while (WiFi.status() != WL_CONNECTED) { garderWifi(); delay(300); }
}

void loop() {
  garderWifi();
  // Nouvelles positions toutes les 30 secondes, ou nouvel essai au bout de 10 après un raté.
  if (premier || millis() - dernierReleve > (echecs ? 10000UL : 30000UL)) {
    premier = false;
    dernierReleve = millis();
    if (releve()) { montre = 0; echecs = 0; }
    else echecs++;
  }
  if (millis() - dernierAffichage > 4000) {            // un avion toutes les 4 s
    dernierAffichage = millis();
    affiche();
    montre++;
  }
}
