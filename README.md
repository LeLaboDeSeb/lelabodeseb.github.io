<a href="https://lelabodeseb.github.io"><img src="site/images/banniere.png" alt="Le Labo de Seb : neuf montages à faire à la maison, et la suite à inventer."></a>

# Le Labo de Seb

Une carte ESP32, un écran, un capteur, un détecteur de mouvement, un ruban de 60 LED, et neuf
montages à faire à la maison. Les programmes sont ici, commentés en français.

**Le site : [lelabodeseb.github.io](https://lelabodeseb.github.io)**. Le numéro de la fiche se
met au bout de l'adresse, par exemple [/09](https://lelabodeseb.github.io/09).
**Première fois ?** Commence par la [fiche 00](https://lelabodeseb.github.io/00).

<table>
  <tr>
    <td width="33%" valign="top"><a href="https://lelabodeseb.github.io/01"><img src="site/images/01.png" alt="Le montage de la fiche 01"></a><br><b><a href="https://lelabodeseb.github.io/01">01 · La station de bureau</a></b><br>L’heure, la météo d’Anse et le climat de la pièce</td>
    <td width="33%" valign="top"><a href="https://lelabodeseb.github.io/02"><img src="site/images/02.png" alt="Le montage de la fiche 02"></a><br><b><a href="https://lelabodeseb.github.io/02">02 · Le bouton « À table ! »</a></b><br>Un appui, et tous les téléphones sonnent</td>
    <td width="33%" valign="top"><a href="https://lelabodeseb.github.io/03"><img src="site/images/03.png" alt="Le montage de la fiche 03"></a><br><b><a href="https://lelabodeseb.github.io/03">03 · La boîte à messages</a></b><br>La famille écrit, l’écran affiche</td>
  </tr>
  <tr>
    <td width="33%" valign="top"><a href="https://lelabodeseb.github.io/04"><img src="site/images/04.png" alt="Le montage de la fiche 04"></a><br><b><a href="https://lelabodeseb.github.io/04">04 · Un, deux, trois… soleil !</a></b><br>La carte mène la partie et voit qui bouge</td>
    <td width="33%" valign="top"><a href="https://lelabodeseb.github.io/05"><img src="site/images/05.png" alt="Le montage de la fiche 05"></a><br><b><a href="https://lelabodeseb.github.io/05">05 · La guirlande</a></b><br>Soixante LED pilotées depuis le téléphone</td>
    <td width="33%" valign="top"><a href="https://lelabodeseb.github.io/06"><img src="site/images/06.png" alt="Le montage de la fiche 06"></a><br><b><a href="https://lelabodeseb.github.io/06">06 · L’alerte fenêtre oubliée</a></b><br>La pièce refroidit, le téléphone prévient</td>
  </tr>
  <tr>
    <td width="33%" valign="top"><a href="https://lelabodeseb.github.io/07"><img src="site/images/07.png" alt="Le montage de la fiche 07"></a><br><b><a href="https://lelabodeseb.github.io/07">07 · Les avions d’Anse</a></b><br>Qui passe là-haut, en direct</td>
    <td width="33%" valign="top"><a href="https://lelabodeseb.github.io/08"><img src="site/images/08.png" alt="Le montage de la fiche 08"></a><br><b><a href="https://lelabodeseb.github.io/08">08 · La lumière de passage</a></b><br>Quelqu’un passe, le couloir s’allume</td>
    <td width="33%" valign="top"><a href="https://lelabodeseb.github.io/09"><img src="site/images/09.png" alt="Le montage de la fiche 09"></a><br><b><a href="https://lelabodeseb.github.io/09">09 · L’horloge de 60 LED</a></b><br>Une LED par minute, l’heure en couleurs</td>
  </tr>
</table>

Et après ? [Six pistes](https://lelabodeseb.github.io/10), puis la
[fiche 11](https://lelabodeseb.github.io/11), à inventer.

En plus, en ligne seulement : [le dino](https://lelabodeseb.github.io/12), le jeu de Chrome quand
Internet est coupé, sur l'écran de la carte.

## Ce qu'il y a ici

| Où | Quoi |
|---|---|
| `programmes/` | un dossier par fiche, à ouvrir dans Arduino IDE, commenté en français |
| `mises-a-jour.json` | ce qui a changé depuis l'impression des fiches, affiché en haut de chaque page |
| `00.html` à `12.html` | les pages du site |
| `site/` | les couleurs, la mise en page, les images et le petit script des pages |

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

Compilés avec les versions 3.3.12 et 4.0.0 du paquet esp32, ils démarrent sur la carte sans
planter et marchent dans un simulateur, avec Internet. Ils n'ont pas encore été essayés avec les
vraies pièces : si quelque chose cloche, c'est le moment de chercher, de corriger, et de le noter
ici.

Le dino (12) a été essayé dans le simulateur, pas encore sur une carte.

Licence MIT.
