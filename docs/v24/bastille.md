# Place de la Bastille

![Vue de la colonne et de l’Opéra depuis l’ouest](place-de-la-bastille.webp)

Le modèle de Codriver regroupe la colonne de Juillet et l’Opéra Bastille.
L’ajustement commun de leurs altitudes enterrait les marches de la colonne.
Le socle est maintenant calé sur la médiane du sol entre 11 et 14 m de son
axe. Le dallage couvre la dépression sous le monument. Au sommet, le Génie
de la Liberté reçoit la lumière du ciel et du soleil.

Les terrasses de l’aile est et les ateliers au sud de l’Opéra suivent les
hauteurs relevées sur la dalle IGN 7-2. Les pans vitrés et la pente métallique
du toit sud reprennent les formes visibles sur l’orthophotographie. La cage
de scène et l’entrée principale conservent leurs volumes.

![Comparaison du socle, des ateliers et de la dorure](bastille.webp)

## Mesures du 20 décembre 2026

Le contrôle compare la surface supérieure du modèle détaillé à la somme du
modèle numérique de terrain et du modèle numérique de hauteur du LiDAR HD de
l’IGN, au pas de 1 m. Il utilise les mêmes 18 702 cellules pour les deux versions
de l’ensemble Opéra et colonne, dont 18 469 sur l’Opéra. L’écart absolu moyen
passe de 7,47 à 3,39 m et la médiane de 2,70 à 1,55 m.
Ces données ont aussi guidé la modélisation. Elles ne permettent pas de
certifier les façades ou les détails sculptés. [Mesures des 33 sites](calage-bastille.csv).

Le test de collision interroge le dallage et les trois marches tous les degrés,
soit 1 440 points. Il vérifie aussi le fût, la dorure dans les deux niveaux de
détail et les hauteurs de deux toitures. Les captures sont des contrôles
OpenGL sur CPU à caméra fixe. Elles ne mesurent pas la Radeon ni Vulkan.

Pour reproduire les vues depuis la racine du dépôt avec les données installées
et le rendu logiciel de contrôle sous Linux, utiliser les commandes suivantes.

```sh
cmake --build build --parallel 4 --target paris_visual paris_test
ctest --test-dir build -R '^paris$' --output-on-failure
EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=true build/paris_visual relief 1152 2 docs/v24/bastille-cameras.txt
```

## Limite côté Arsenal

Les cinq circuits voisins inspectés évitent la presqu’île piétonne. Plus au sud,
l’orthophotographie montre le port mais sa surface n’a pas encore de collision
avec l’eau. Le volume du métro ferme le passage. Il reste à raccorder le
bassin, les quais et l’ouverture sous la station.

## Références

- [Ville de Paris, aménagement du parvis et du port](https://www.paris.fr/pages/bientot-une-nouvelle-place-de-la-bastille-6093)
- [Centre des monuments nationaux, colonne de Juillet](https://www.colonne-de-juillet.fr/en/decouvrir/une-colonne-chargee-de-symboles)
- [Opéra national de Paris, Opéra Bastille](https://www.operadeparis.fr/apropos/theatres-et-ateliers/opera-bastille)
- [Crédits des données IGN et du modèle Codriver adapté](../../assets/paris/NOTICE.txt)
