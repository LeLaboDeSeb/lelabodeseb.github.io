# Le Labo de Seb

Neuf montages à faire à la maison avec une carte ESP32, un écran, un capteur, un détecteur
de mouvement et un ruban de 60 LED.

**Le site : [lelabodeseb.github.io](https://lelabodeseb.github.io)**. Chaque fiche a sa page,
son numéro au bout de l'adresse : [/01](https://lelabodeseb.github.io/01),
[/02](https://lelabodeseb.github.io/02), jusqu'à [/11](https://lelabodeseb.github.io/11).

## Ce qu'il y a ici

| Où | Quoi |
|---|---|
| `programmes/` | un dossier par fiche, à ouvrir dans Arduino IDE, commenté en français |
| `mises-a-jour.json` | ce qui a changé depuis l'impression des fiches, affiché en haut de chaque page |
| `00.html` à `11.html` | les pages du site |
| `site/` | les couleurs, la mise en page et le petit script des pages |

## Changer quelque chose

Tout se modifie sur GitHub, avec le crayon en haut à droite d'un fichier. La page est à jour
quelques minutes après.

- **Corriger un programme** : modifie son `.ino` dans `programmes/`. La page de la fiche
  l'affiche tel quel.
- **Le signaler sur la fiche** : ajoute une ligne à son numéro dans `mises-a-jour.json` :

  ```json
  "09": [{ "date": "2 janvier 2027", "texte": "le réglage de nuit est plus doux." }]
  ```

- **Écrire la fiche 11** : c'est `11.html`, et elle est à toi.

Deux choses à ne pas faire : renommer `lelabodeseb` ou les fichiers `00.html` à `11.html`
(les adresses et les QR codes sont imprimés), et publier un programme avec le mot de passe
du Wi-Fi ou un nom de sujet ntfy dedans.

## État des programmes

Compilés avec le paquet esp32 4.0.0, ils démarrent sur la carte sans planter. Ils n'ont pas
encore été essayés avec les pièces branchées : si quelque chose cloche, c'est le moment de
chercher, de corriger, et de le noter ici.

Licence MIT.
