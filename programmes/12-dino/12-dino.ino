/*
  Le Labo de Seb · Fiche 12 · Le dino (en ligne seulement)
  La dernière version, les corrections et l'aide : lelabodeseb.github.io/12

  Le dinosaure de Chrome, celui des jours sans Internet, sur l'écran 16×2.
  BOOT fait sauter le dino : par-dessus les cactus, mais surtout pas dans les oiseaux.
  Ça va de plus en plus vite. Le record reste en mémoire, même carte débranchée.

  Branchements : les 4 câbles de l'écran, comme aux fiches 01, 03, 06 et 07.
    Écran GND -> GND (voisine de VIN)      Écran VCC -> VIN
    Écran SDA -> D13                       Écran SCL -> D14
  Le bouton BOOT est déjà sur la carte. Le capteur peut rester branché.

  Pour effacer le record : garde BOOT enfoncé 5 secondes entre deux parties.

  Carte : « ESP32 Dev Module ». Bibliothèque : LiquidCrystal I2C. Ni Wi-Fi, ni compte.
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Preferences.h>

// Les réglages du jeu. Change un nombre, téléverse, regarde ce que ça fait.
const int PAS_LENT = 200;       // au départ, le décor avance d'une case toutes les 200 ms
const int PAS_RAPIDE = 110;     // et au plus vite, toutes les 110 ms
const int DOUBLES = 60;         // à partir de ce score, des cactus vont par deux
const int OISEAUX = 120;        // et à partir de celui-ci, il y a des oiseaux
const int ECART_MIN = 6;        // un obstacle toutes les 6 cases au plus serré...
const int ECART_MAX = 13;       // ... et toutes les 13 au plus large. Sous 6, ça devient infaisable

const int BOUTON = 0;           // le bouton BOOT de la carte
const int LUMIERE = 2;          // la lumière bleue : elle s'allume tous les 100 points
const int DINO = 1;             // la colonne du dino (0 = tout à gauche)

LiquidCrystal_I2C ecran(0x27, 16, 2);
Preferences memoire;            // une petite mémoire qui survit aux coupures
int record = 0;

// Les dessins : chaque case de l'écran fait 5 points de large sur 8 de haut.
// Un 1 allume le point. L'écran en retient huit, rangés sous les numéros 8 à 15.
const char PIED_1 = 8, PIED_2 = 9, SAUT_HAUT = 10, SAUT_BAS = 11;
const char CACTUS = 12, GROS_CACTUS = 13, AILES_HAUT = 14, AILES_BAS = 15;

byte dessins[8][8] = {
  { 0b00111, 0b00101, 0b00111, 0b10110, 0b11111, 0b01110, 0b01010, 0b01000 },   // le dino, un pied
  { 0b00111, 0b00101, 0b00111, 0b10110, 0b11111, 0b01110, 0b01010, 0b00010 },   // le dino, l'autre pied
  { 0b00000, 0b00000, 0b00000, 0b00000, 0b00111, 0b00101, 0b00111, 0b10110 },   // en plein saut : la tête
  { 0b11111, 0b01110, 0b01010, 0b01010, 0b00000, 0b00000, 0b00000, 0b00000 },   // en plein saut : les pattes
  { 0b00000, 0b00100, 0b00101, 0b10101, 0b10111, 0b11100, 0b00100, 0b00100 },   // un cactus
  { 0b01000, 0b01010, 0b11010, 0b11011, 0b11111, 0b01110, 0b01010, 0b01010 },   // deux cactus serrés
  { 0b00000, 0b10001, 0b11011, 0b01110, 0b00100, 0b00000, 0b00000, 0b00000 },   // un oiseau, ailes en haut
  { 0b00000, 0b00000, 0b00100, 0b01110, 0b11011, 0b10001, 0b00000, 0b00000 },   // un oiseau, ailes en bas
};

bool repond(uint8_t adresse) {
  Wire.beginTransmission(adresse);
  return Wire.endTransmission() == 0;
}

bool appui() { return digitalRead(BOUTON) == LOW; }

// Écrit les deux lignes, mais seulement les cases qui changent : l'image reste nette.
char affiche_[2][16];
void affiche(const char* haut, const char* bas) {
  const char* lignes[2] = { haut, bas };
  for (int l = 0; l < 2; l++) {
    bool fini = false;
    for (int c = 0; c < 16; c++) {
      if (lignes[l][c] == 0) fini = true;
      char voulu = fini ? ' ' : lignes[l][c];
      if (affiche_[l][c] == voulu) continue;
      ecran.setCursor(c, l);
      ecran.write(voulu);
      affiche_[l][c] = voulu;
    }
  }
}

// Attend qu'on appuie puis qu'on relâche BOOT. Un appui de 5 secondes efface le record.
void attendDepart() {
  while (appui()) delay(10);
  while (!appui()) delay(10);
  unsigned long debut = millis();
  while (appui()) {
    delay(10);
    if (record > 0 && millis() - debut > 5000) {
      record = 0;
      memoire.putInt("record", 0);
      affiche("Record efface !", "BOOT pour jouer");
      while (appui()) delay(10);
      while (!appui()) delay(10);
      debut = millis();
    }
  }
}

// Une partie, du départ jusqu'au choc. Renvoie le score.
int partie() {
  char ciel[17], sol[17];                 // les oiseaux en haut, les cactus en bas
  memset(ciel, ' ', 16); ciel[16] = 0;
  memset(sol, ' ', 16);  sol[16] = 0;
  int saut = 0;                           // 0 : au sol. 1 à 4 : les quatre temps du saut
  int prochain = 8;                       // cases avant le prochain obstacle
  bool deuxieme = false;                  // le second cactus d'une paire est attendu
  bool veutSauter = false, enfonce = false;

  for (int score = 0; ; score++) {
    unsigned long debut = millis();       // écrire sur l'écran prend du temps : on le compte aussi

    // Le décor avance d'une case vers la gauche.
    memmove(ciel, ciel + 1, 15); ciel[15] = ' ';
    memmove(sol, sol + 1, 15);   sol[15] = ' ';

    // Un nouvel obstacle arrive par la droite.
    prochain--;
    if (deuxieme) {
      sol[15] = CACTUS;
      deuxieme = false;
    } else if (prochain <= 0) {
      prochain = random(ECART_MIN, ECART_MAX + 1);
      if (score >= OISEAUX && random(4) == 0) {
        ciel[15] = AILES_HAUT;
      } else {
        sol[15] = random(2) ? CACTUS : GROS_CACTUS;
        deuxieme = score >= DOUBLES && random(3) == 0;
        if (deuxieme) prochain++;         // une case de plus, puisqu'il en prend deux
      }
    }

    // Le saut : une case pour monter, deux en l'air, une pour redescendre.
    if (saut > 0) saut = (saut + 1) % 5;
    if (saut == 0 && veutSauter) { saut = 1; veutSauter = false; }
    bool enLAir = saut == 2 || saut == 3;

    // L'image : le décor, puis le score, puis le dino par-dessus.
    char haut[17], bas[17], points[8];
    memcpy(haut, ciel, 17);
    memcpy(bas, sol, 17);
    if (score % 2)                        // les oiseaux battent des ailes
      for (int c = 0; c < 16; c++) if (haut[c] == AILES_HAUT) haut[c] = AILES_BAS;
    snprintf(points, sizeof points, "%4d", min(score, 9999));
    memcpy(haut + 12, points, 4);
    if (enLAir) haut[DINO] = PIED_1;
    else if (saut == 0) bas[DINO] = score % 2 ? PIED_1 : PIED_2;
    else { haut[DINO] = SAUT_HAUT; bas[DINO] = SAUT_BAS; }
    affiche(haut, bas);
    digitalWrite(LUMIERE, score >= 100 && score % 100 < 3);

    // Le choc : un cactus quand le dino est au sol, un oiseau quand il est en l'air.
    if ((saut == 0 && sol[DINO] != ' ') || (enLAir && ciel[DINO] != ' ')) {
      digitalWrite(LUMIERE, LOW);
      return score;
    }

    // On attend la case suivante, de moins en moins longtemps, en surveillant BOOT.
    int pas = max(PAS_RAPIDE, PAS_LENT - score / 3);
    while (millis() - debut < (unsigned long)pas) {
      bool maintenant = appui();
      if (maintenant && !enfonce && (saut == 0 || saut == 4)) veutSauter = true;
      enfonce = maintenant;
      delay(5);
    }
  }
}

void setup() {
  pinMode(BOUTON, INPUT_PULLUP);
  pinMode(LUMIERE, OUTPUT);
  Wire.begin(13, 14);                     // SDA sur D13, SCL sur D14
  if (!repond(0x27)) ecran = LiquidCrystal_I2C(0x3F, 16, 2);
  ecran.init();
  ecran.backlight();
  for (int i = 0; i < 8; i++) ecran.createChar(i, dessins[i]);
  ecran.clear();
  memset(affiche_, ' ', sizeof affiche_);

  memoire.begin("dino");
  record = memoire.getInt("record", 0);

  char bas[17] = "  BOOT = sauter ";
  bas[0] = PIED_1;
  bas[15] = CACTUS;
  affiche("Pas d'Internet ?", bas);
  attendDepart();
}

void loop() {
  int score = partie();

  for (int i = 0; i < 3; i++) {           // le choc : l'écran clignote sur la dernière image
    ecran.noBacklight(); delay(120); ecran.backlight(); delay(180);
  }
  delay(500);

  char haut[24], bas[24];
  if (score > record) {
    record = score;
    memoire.putInt("record", record);
    snprintf(bas, sizeof bas, "%d points", score);
    affiche("Nouveau record !", bas);
  } else {
    snprintf(haut, sizeof haut, "PERDU ! %8d", score);
    snprintf(bas, sizeof bas, "Record  %8d", record);
    affiche(haut, bas);
  }
  attendDepart();                         // BOOT, et ça repart
}
