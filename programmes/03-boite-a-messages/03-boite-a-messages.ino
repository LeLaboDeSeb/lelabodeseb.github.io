/*
  Le Labo de Seb · Fiche 03 · La boîte à messages
  La dernière version, les corrections et l'aide : lelabodeseb.github.io/03

  La famille écrit depuis son téléphone, le message s'affiche sur l'écran de Seb.
  Les messages passent par ntfy.sh (gratuit, sans compte) : on écrit dans l'appli ntfy
  (Android) ou sur la page https://ntfy.sh/<sujet> (iPhone, ordinateur). Le titre du
  message s'affiche en haut : mettez-y votre prénom.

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

// À remplir : le Wi-Fi (2,4 GHz) et le sujet ntfy, un nom introuvable.
const char* WIFI_NOM = "NomDeTaBox";
const char* WIFI_MDP = "MotDePasse";
const char* SUJET    = "TonSujetSecret";

LiquidCrystal_I2C ecran(0x27, 16, 2);

String dernierId = "";        // identifiant du dernier message lu
String titre = "Messages";
String texte = "En attente...";
time_t momentRecu = 0;        // heure d'envoi du message (secondes depuis 1970)
unsigned int decalage = 0;    // pour faire défiler les messages longs
unsigned long dernierReleve = 0, dernierDefilement = 0;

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

// L'écran ne connaît pas les accents : on les remplace, et on enlève les émojis.
String sansAccents(String s) {
  const char* paires[][2] = {
    {"é","e"},{"è","e"},{"ê","e"},{"ë","e"},{"à","a"},{"â","a"},{"ä","a"},{"î","i"},{"ï","i"},
    {"ô","o"},{"ö","o"},{"ù","u"},{"û","u"},{"ü","u"},{"ç","c"},{"É","E"},{"È","E"},{"Ê","E"},
    {"À","A"},{"Ç","C"},{"œ","oe"},{"Œ","OE"},{"’","'"},{"«","\""},{"»","\""},{"…","..."}
  };
  for (auto& p : paires) s.replace(p[0], p[1]);
  String propre = "";
  for (unsigned int i = 0; i < s.length(); i++) {
    if ((uint8_t)s[i] < 128 && s[i] != '\n' && s[i] != '\r') propre += s[i];
    else if (s[i] == '\n') propre += ' ';
  }
  return propre;
}

// Va chercher les nouveaux messages. Renvoie vrai s'il y en a un.
bool releve() {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String depuis = dernierId.length() ? dernierId : "latest";
  String url = String("https://ntfy.sh/") + SUJET + "/json?poll=1&since=" + depuis;
  bool nouveau = false;
  if (http.begin(client, url)) {
    if (http.GET() == 200) {
      String corps = http.getString();      // un message JSON par ligne
      int debut = 0;
      while (debut < (int)corps.length()) {
        int fin = corps.indexOf('\n', debut);
        if (fin < 0) fin = corps.length();
        JsonDocument doc;
        if (!deserializeJson(doc, corps.substring(debut, fin)) && doc["event"] == "message") {
          dernierId = doc["id"].as<String>();
          titre = sansAccents(doc["title"] | "Message");
          texte = sansAccents(doc["message"] | "");
          momentRecu = doc["time"].as<long>();
          nouveau = true;
        }
        debut = fin + 1;
      }
    }
    http.end();
  }
  return nouveau;
}

void affiche() {
  char hh[6] = "";
  if (momentRecu > 0) {                     // l'heure d'envoi, à l'heure de Paris
    struct tm heure;
    localtime_r(&momentRecu, &heure);
    snprintf(hh, sizeof hh, "%02d:%02d", heure.tm_hour, heure.tm_min);
  }
  String haut = titre.substring(0, 10);
  while (haut.length() < 11) haut += ' ';
  haut += hh;
  ecran.setCursor(0, 0);
  ecran.print(haut.substring(0, 16));

  String bas;
  if (texte.length() <= 16) {
    bas = texte;
  } else {                                  // message long : il défile
    String boucle = texte + "    " + texte;
    bas = boucle.substring(decalage % (texte.length() + 4), decalage % (texte.length() + 4) + 16);
  }
  while (bas.length() < 16) bas += ' ';
  ecran.setCursor(0, 1);
  ecran.print(bas);
}

void setup() {
  Wire.begin(13, 14);                       // SDA sur D13, SCL sur D14
  if (!repond(0x27)) ecran = LiquidCrystal_I2C(0x3F, 16, 2);
  ecran.init();
  ecran.backlight();
  ecran.print("Boite a messages");
  ecran.setCursor(0, 1);
  ecran.print("Wi-Fi...");
  WiFi.begin(WIFI_NOM, WIFI_MDP);
  while (WiFi.status() != WL_CONNECTED) { garderWifi(); delay(300); }
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org");
  ecran.clear();
  releve();                                 // le dernier message, s'il a moins de 12 h
  affiche();
  delay(2000);
}

void loop() {
  garderWifi();
  if (millis() - dernierReleve > 20000) {   // toutes les 20 secondes
    dernierReleve = millis();
    if (releve()) {
      decalage = 0;
      for (int i = 0; i < 4; i++) {         // l'écran clignote : nouveau message
        ecran.noBacklight(); delay(250);
        ecran.backlight();   delay(250);
      }
      ecran.clear();
      affiche();
      delay(2000);                          // le temps de lire le début avant qu'il défile
    }
  }
  if (millis() - dernierDefilement > 350) {
    dernierDefilement = millis();
    decalage++;
    affiche();
  }
}
