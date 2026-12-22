/*
  Le Labo de Seb · Fiche 04 · Un, deux, trois… soleil !
  La dernière version, les corrections et l'aide : lelabodeseb.github.io/04

  La carte est le meneur de jeu : pendant « 1, 2, 3... », les joueurs avancent vers
  elle ; à « SOLEIL ! », plus personne ne bouge. Le détecteur de mouvement surveille :
  s'il voit bouger, c'est perdu, tout le monde retourne au départ. Le premier qui
  atteint la carte appuie sur BOOT pendant « 1, 2, 3... » : gagné.

  Branchements (8 câbles) :
    VIN          -> bande + de la plaque d'essai (câble mâle-femelle)
    bande +      -> Écran VCC          (mâle-femelle)
    bande +      -> Détecteur VCC      (mâle-femelle)
    Écran GND    -> GND (voisine de VIN)       Écran SDA -> D13    Écran SCL -> D14
    Détecteur GND -> GND (voisine de 3V3)      Détecteur OUT -> D4
  L'écran et le détecteur veulent tous deux le 5 V, et la carte n'a qu'une broche VIN :
  la bande + de la plaque d'essai sert de multiprise.

  Réglages du détecteur (dessous) : les deux petites vis orange à fond dans le sens inverse
  des aiguilles d'une montre (durée la plus courte, portée d'environ 3 m). Ne touche pas au
  cavalier jaune.

  Carte : « ESP32 Dev Module ». Bibliothèque : LiquidCrystal I2C.
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const int DETECTEUR = 4;      // sortie OUT du détecteur sur D4 (3,3 V : sans danger)
const int BOUTON = 0;         // le bouton BOOT de la carte

LiquidCrystal_I2C ecran(0x27, 16, 2);

bool repond(uint8_t adresse) {
  Wire.beginTransmission(adresse);
  return Wire.endTransmission() == 0;
}

void affiche(const char* haut, const char* bas) {
  char l[17];
  snprintf(l, sizeof l, "%-16s", haut); ecran.setCursor(0, 0); ecran.print(l);
  snprintf(l, sizeof l, "%-16s", bas);  ecran.setCursor(0, 1); ecran.print(l);
}

bool appui() { return digitalRead(BOUTON) == LOW; }
bool mouvement() { return digitalRead(DETECTEUR) == HIGH; }

// Attend `duree` millisecondes ; renvoie vrai si quelqu'un a appuyé sur BOOT (gagné).
bool attend(unsigned long duree) {
  unsigned long debut = millis();
  while (millis() - debut < duree) {
    if (appui()) return true;
    delay(10);
  }
  return false;
}

void gagne() {
  for (int i = 0; i < 3; i++) {
    affiche("   GAGNE !", "  Bravo, bravo"); delay(600);
    ecran.noBacklight(); delay(250); ecran.backlight();
  }
  delay(3000);
}

void perdu(const char* raison) {
  for (int i = 0; i < 6; i++) {        // l'écran clignote
    ecran.noBacklight(); delay(150); ecran.backlight(); delay(150);
  }
  affiche("PERDU ! Ca bouge", raison);
  delay(4000);
}

void setup() {
  pinMode(DETECTEUR, INPUT);
  pinMode(BOUTON, INPUT_PULLUP);
  Wire.begin(13, 14);                   // SDA sur D13, SCL sur D14
  if (!repond(0x27)) ecran = LiquidCrystal_I2C(0x3F, 16, 2);
  ecran.init();
  ecran.backlight();
  for (int s = 60; s > 0; s--) {        // le détecteur se met en route pendant une minute
    char l[17];
    snprintf(l, sizeof l, "demarre... %2d s", s);
    affiche("Le detecteur", l);
    delay(1000);
  }
}

void loop() {
  affiche("1, 2, 3, soleil", "BOOT pour jouer");
  while (!appui()) delay(10);
  while (appui()) delay(10);
  affiche("Tout le monde", "au depart !");
  delay(4000);

  for (int manche = 1; ; manche++) {
    // Les joueurs avancent pendant 3 à 7 secondes, au hasard.
    char l[17];
    snprintf(l, sizeof l, "Manche %d", manche);
    affiche("1, 2, 3...", l);
    if (attend(random(3000, 7000))) { gagne(); return; }

    // SOLEIL : on se fige, et BOOT ne répond plus. Le détecteur a besoin de quelques secondes
    // pour se calmer : il juge ensuite, pendant « Surveillance ».
    affiche("   SOLEIL !", "Plus un geste");
    unsigned long debut = millis();
    while (mouvement() && millis() - debut < 12000) delay(20);
    if (mouvement()) { perdu("Retour au depart"); continue; }
    delay(3000);                             // temps mort du détecteur après un mouvement

    // Quatre secondes sous surveillance : le moindre mouvement, et c'est perdu.
    bool bouge = false;
    for (int s = 4; s > 0 && !bouge; s--) {
      snprintf(l, sizeof l, "Surveillance %d", s);
      affiche("   SOLEIL !", l);
      unsigned long t = millis();
      while (millis() - t < 1000) {
        if (mouvement()) { bouge = true; break; }
        delay(10);
      }
    }
    if (bouge) { perdu("Retour au depart"); continue; }
    affiche("Personne n'a", "bouge, on avance");
    if (attend(2000)) { gagne(); return; }
  }
}
