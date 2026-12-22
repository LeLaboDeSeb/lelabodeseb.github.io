/*
  Le Labo de Seb · Fiche 02 · Le bouton « À table ! »
  La dernière version, les corrections et l'aide : lelabodeseb.github.io/02

  Un appui sur le bouton BOOT de la carte, et tous les téléphones de la maison
  sonnent « À table ! ». Appui long (2 secondes) : « Dans 5 minutes ».

  Aucun câble : le bouton BOOT est déjà soudé sur la carte (broche 0) et la petite
  lumière bleue aussi (broche 2).

  Les notifications passent par ntfy.sh : gratuit, sans compte. Sur chaque téléphone,
  installe l'appli « ntfy » et abonne-toi au même SUJET que ci-dessous. Le sujet sert
  de mot de passe : choisis un nom introuvable (lettres, chiffres, - et _).

  Carte : « ESP32 Dev Module ». Aucune bibliothèque à installer.
*/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

// À remplir : le Wi-Fi (2,4 GHz) et le sujet ntfy choisi sur les téléphones.
const char* WIFI_NOM = "NomDeTaBox";
const char* WIFI_MDP = "MotDePasse";
const char* SUJET    = "TonSujetSecret";

const int BOUTON = 0;    // le bouton BOOT : vaut LOW quand on appuie
const int LUMIERE = 2;   // la petite lumière bleue de la carte

// Envoie une notification. Le titre passe dans l'adresse, encodé, pour garder les accents.
bool envoie(const char* titreEncode, const char* message, const char* emoji) {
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

void clignote(int fois, int duree) {
  for (int i = 0; i < fois; i++) {
    digitalWrite(LUMIERE, HIGH); delay(duree);
    digitalWrite(LUMIERE, LOW);  delay(duree);
  }
}

void setup() {
  pinMode(BOUTON, INPUT_PULLUP);
  pinMode(LUMIERE, OUTPUT);
  WiFi.begin(WIFI_NOM, WIFI_MDP);
  while (WiFi.status() != WL_CONNECTED) {
    garderWifi();
    clignote(1, 150);                  // clignote vite tant que le Wi-Fi n'est pas là
  }
  digitalWrite(LUMIERE, HIGH);         // allumée en continu : prête
}

void loop() {
  garderWifi();
  if (digitalRead(BOUTON) == LOW) {
    delay(30);                         // on laisse le contact se stabiliser
    if (digitalRead(BOUTON) == HIGH) return;   // simple parasite : on ignore
    unsigned long debut = millis();
    while (digitalRead(BOUTON) == LOW && millis() - debut < 2000) delay(10);
    bool long_appui = millis() - debut >= 2000;
    digitalWrite(LUMIERE, LOW);

    bool ok;
    if (long_appui) {
      ok = envoie("Dans%205%20minutes", "On passe à table dans 5 minutes.", "hourglass_flowing_sand");
    } else {
      ok = envoie("%C3%80%20table%20!", "C'est prêt, on mange !", "fork_and_knife");
    }

    if (ok) clignote(3, 200);          // 3 clignotements : c'est parti
    else    clignote(10, 60);          // clignotement rapide : souci de Wi-Fi ou d'Internet
    while (digitalRead(BOUTON) == LOW) delay(10);   // attend qu'on lâche le bouton
    delay(1000);                       // pas deux envois d'affilée
    digitalWrite(LUMIERE, HIGH);
  }
}
