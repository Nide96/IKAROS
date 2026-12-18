# IKAROS 0.7.0 · Les lumières de Perth

[Comparer les trois éclairages](comparatif.html) · [Voir la Swan à l’heure bleue](perth-arche-bleu.png) · [Survoler les tours](perth-ville-bleu.png)

Lance `./jouer.sh --perth`. À Elizabeth Quay, laisse le drone sur le ponton et appuie une fois sur **L**. Sur la DualSense, maintiens **L1**, appuie à gauche sur la croix directionnelle, puis relâche les deux. **Entrée** ou **Croix** lance la démonstration sous le pont.

| Éclairage en Élevé | Ce qu’on voit | Valeur de mesure |
|---|---|---|
| Soleil, au lancement | Soleil bas, lumière chaude, reflets sur les vitres et la Swan | 1 |
| Heure bleue, première pression | Ciel bleu et orange, fenêtres éclairées, rampe du pont et phares sur le bitume | 2 |
| Classique, deuxième pression | Éclairage précédent, miroir à 75 % par axe à l’échelle native | 0 |

Une troisième pression retrouve Soleil. Le choix reste actif pendant la session. En photo à Perth, **T** ou **Triangle** fait aussi défiler ces éclairages. En relecture, le réglage agit sur la scène affichée. La trajectoire, la batterie et les données de la Blackbox restent intactes.

Dans le [Val d’Or en Élevé](27-valdor.png), **L** alterne Soleil et Classique. Les reflets du lac et la diffusion des hautes lumières profitent aussi du nouveau rendu. En photo, **T** et **Triangle** continuent de choisir l’heure de la vallée. Les profils Éco et Équilibré conservent leur éclairage.

## Ce que calcule le moteur

- **Eau.** Une seconde vue calcule le reflet des bâtiments, des arbres, du pont et du châssis du drone quand il est visible à basse altitude. Les rides déforment le reflet et étirent les points lumineux dans le sens de la verticale, même quand la caméra FPV s’incline. [Approche en mode Sport](perth-sport-bleu.png).
- **Éclairage.** Une carte calculée au premier affichage à partir des luminaires du quai répartit leur lumière sur l’eau et le pont. Les fenêtres s’allument par groupes stables à l’échelle des étages. À l’heure bleue, les voitures proches projettent [leurs phares et leurs feux arrière](perth-trafic-bleu.png) sur les routes détaillées.
- **Matériaux.** Les vitres, le métal et les portions humides du bitume cherchent leur reflet dans l’image et sa profondeur. En bordure de l’écran ou si l’objet est masqué, le matériau reprend son aspect de base. Les reflets sur l’eau utilisent leur propre vue et peuvent montrer des éléments hors champ.
- **Hautes lumières.** Les tampons de couleur de la scène, du miroir et des halos utilisent 16 bits flottants par canal. Le jeu adoucit les zones brillantes avant de les afficher sur un écran SDR. Aucune activation HDR du bureau n’est nécessaire.

À Perth, en Soleil et Heure bleue, la définition du miroir suit l’échelle de rendu. **F7** commande l’échelle adaptative et **Maj + I** affiche le pourcentage courant. Le premier chargement et le changement de format en passant par Classique peuvent provoquer une brève pause.

| Échelle interne | Miroir par axe, en proportion de l’image interne | Reflets à partir de l’écran et ombres de contact |
|---|---|---|
| 100 à 125 % | 100 % | Actifs |
| 85 à moins de 100 % | 75 % | Actifs |
| Moins de 85 % | 50 % | Inactifs |

## Reproduire les essais

Depuis la racine du jeu, `./verifier.sh` exécute les [11 suites de tests, la vérification SDL et les galeries hors écran](verification.txt). Les tests de commandes utilisent une manette SDL virtuelle. Les 12 PNG du comparatif sont produits directement par `./jouer.sh --light-gallery 1280` dans `captures/`. Les quatre cadrages sont identiques d’une ambiance à l’autre, à 1 280 × 800, en profil Élevé à 100 %.

Pour mesurer les trois ambiances en plein écran sur le même trajet, laisse la fenêtre au premier plan. Chaque passage dure 30 secondes après le préchauffage.

```bash
./jouer.sh --benchmark-perth 2 100 0
./jouer.sh --benchmark-perth 2 100 1
./jouer.sh --benchmark-perth 2 100 2
```

Le parcours `--benchmark-metro` accepte les mêmes arguments et traverse les quartiers vers l’est. Vérifie le pilote, la définition et le champ `Lighting` dans chaque rapport sous `runs/`. La commande `python3 -B tools/analyse_perth.py` contrôle les durées de la dernière mesure.

## Mesures sur processeur

Les relevés ci-dessous proviennent de Mesa llvmpipe, en rendu hors écran à 849 × 530, profil Élevé à 100 %, textures détaillées et MSAA 4×. Chaque trajet est mesuré pendant 30 secondes. La session ne voit aucun périphérique dans `/dev/dri`. Les performances de la Radeon 780M en 0.7.0 restent à mesurer.

| Version et ambiance | Quai, FPS moyens | Quai, 1 % bas | Quartiers, FPS moyens | Quartiers, 1 % bas |
|---|---:|---:|---:|---:|
| 0.6.0 | [3,31](quai-060.txt) | 0,93 | [14,03](metro-060.txt) | 7,49 |
| 0.7.0 Classique | [3,17](quai-classique.txt) | 1,00 | [13,73](metro-classique.txt) | 7,31 |
| 0.7.0 Soleil | [2,69](quai-soleil.txt) | 0,81 | [11,21](metro-soleil.txt) | 5,81 |
| 0.7.0 Heure bleue | [3,02](quai-bleu.txt) | 0,89 | [12,65](metro-bleu.txt) | 6,62 |

Sur ces passages, Soleil donne 15 % de FPS moyens en moins au quai et 18 % de moins dans les quartiers que Classique. La charge du processeur peut varier entre les passages. Le faible nombre d’images au quai rend le 1 % bas particulièrement sensible à une seule image lente. Les [données de la carte](../../assets/perth/NOTICE.txt) restent attribuées à leurs auteurs. Les relevés bruts se contrôlent avec `python3 -B tools/analyse_perth.py docs/v07/*.csv`.
