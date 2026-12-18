# IKAROS 0.5.0 · Les matériaux de Perth

Lance `./jouer.sh --perth` depuis la racine du jeu et appuie sur **Y** pour comparer les rendus sans changer de caméra. Les matériaux détaillés sont actifs par défaut en Équilibré et en Élevé. Éco conserve les textures simples. En Élevé, **U** permet toujours de passer à 125 %. L’option **Y** reste indépendante de la résolution et revient à sa valeur par défaut au prochain lancement.

## Cinq vues à comparer

Ouvre [comparatif.html](comparatif.html) dans un navigateur local avec les PNG du même dossier. Le curseur sépare les deux rendus. Les captures viennent du moteur en Élevé à 100 %, en 1 440 × 900. Les trois premières paires utilisent la touche Y dans la 0.5.0. Les deux dernières comparent le binaire 0.4.0 conservé avant les travaux et le binaire 0.5.0, sur les mêmes trajectoires.

| Point de vue | Rendu simple | Nouveau rendu |
| --- | --- | --- |
| Rue | [Façades et chaussée](perth-rue-simple.png) | [Bitume, vitrages et brique](perth-rue.png) |
| Berge | [Arbres](perth-feuillage-simple.png) | [Feuillage et écorce](perth-feuillage.png) |
| Quartier est | [Quartier résidentiel](perth-quartier-simple.png) | [Toitures et axes de rue](perth-quartier.png) |
| Carrefour | [Trafic vu du dessus](perth-trafic-simple.png) | [Bordures et marquage](perth-trafic.png) |
| Toit nord | [Départ 05](perth-site-4-simple.png) | [Tuiles au premier plan](perth-site-4.png) |

## Techniques et limites

- Les deux planches originales [ground.png](../../assets/perth/materials/ground.png) et [structures.png](../../assets/perth/materials/structures.png) ont été générées pour le jeu avec l’outil de génération d’images d’OpenAI. Huit couches de 608 × 608 pixels séparent bitume, béton, herbe, feuillage, terre cuite, brique, zinc et écorce. Le moteur calcule les pentes locales à partir de la luminance. Le filtrage et les niveaux de détail limitent le scintillement.
- Le moteur applique les matériaux dans les coordonnées du terrain, des façades et des arbres. L’angle de vue fait varier les reflets et décale les stores derrière les vitres. Les pièces et les encadrements sont simulés par le programme de rendu. Les toits suivent la pente du maillage existant.
- Le profil Élevé ajoute des bouquets de feuilles sur les arbres proches. Leur position suit le modèle de l’arbre. Les branches et les zones extérieures conservent une géométrie simplifiée. Les patins, les collisions, les six départs et le périmètre de vol restent inchangés.
- La carte IKR1 est dérivée du fond de Perth et des positions des murs et des arbres. Un calcul hors ligne estime les bords, l’axe des voies et la fiabilité des estimations. Les lignes peuvent onduler ou manquer aux carrefours, sur les voies larges et dans les zones ambiguës. La signalisation et les matériaux sont des interprétations visuelles. Les reflets sur la rivière gardent le rendu simple.
- Les 1 024 blocs routiers sont compressés séparément. La fenêtre active de 16 blocs couvre 1 950 m de côté et utilise 8 Mio en RGBA16F. Les 16 couches de couleur et de pente prennent environ 30 Mio avec leurs niveaux de détail. Le jeu renouvelle uniquement les blocs qui entrent dans la fenêtre. La transition vers le fond régional se termine à 715 m. Le sol, la végétation et les bâtiments gardent leur apparence simplifiée au loin.

## Vérification

Les [résultats](verification.txt) de `./verifier.sh` incluent dix suites de tests, la fenêtre SDL hors écran, 35 vues du Val d’Or et 30 vues de Perth. Le test `perth_surfaces` décode tous les blocs routiers, contrôle les huit matériaux et vérifie quelques positions connues sur la chaussée, à la lisière des murs, sous les arbres et sur la pelouse. Il a aussi été exécuté avec AddressSanitizer et UndefinedBehaviorSanitizer, détection des fuites désactivée.

La traversée de 4,5 km vers l’est dure 30 secondes. Un passage par version, en rendu logiciel llvmpipe à 849 × 530, profil Élevé à 100 % et MSAA 4×, donne les valeurs suivantes.

| Version | Images | Moyenne | 1 % bas | 95e centile | Mesures |
| --- | ---: | ---: | ---: | ---: | --- |
| 0.4.0 | 471 | 15,69 FPS | 8,14 FPS | 93,90 ms | [Rapport](metro-040.txt) · [CSV](metro-040.csv) |
| 0.5.0 | 433 | 14,43 FPS | 7,34 FPS | 98,20 ms | [Rapport](metro-050.txt) · [CSV](metro-050.csv) |

La baisse observée est de 8 % en moyenne sur ce trajet logiciel. Les deux passages dépassent le budget de 40 ms par image. La Radeon 780M reste à mesurer sur le ThinkPad. Pour tester les quartiers et le ponton en Élevé, utilise le même mode plein écran pour les deux parcours.

```bash
./jouer.sh --benchmark-metro 2 100
python3 -B tools/analyse_perth.py
./jouer.sh --benchmark-perth 2 100
python3 -B tools/analyse_perth.py
```

## Reproduction hors ligne

Les textures et la carte routière sont déjà incluses. La reconstruction optionnelle de `streets.iks` utilise Python 3.11 ou ultérieur, NumPy, Pillow et SciPy avec les entrées géographiques déjà présentes dans `.work/perth`. Les empreintes de ces entrées sont vérifiées avant de régénérer les blocs. Les conditions de réutilisation des données figurent dans [NOTICE.txt](../../assets/perth/NOTICE.txt).

```bash
python3 -B tools/perth_streets.py
sha256sum -c docs/v05/SHA256SUMS
python3 -B tools/analyse_perth.py docs/v05/metro-040.csv docs/v05/metro-050.csv
```
