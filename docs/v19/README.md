# Paris et Perth en mouvement

[Comparatif interactif](comparatif.html) · [Données visuelles](stabilite.csv) · [Mesures Radeon](mesures-780m.csv) · [Crédits](../../CREDITS.md)

IKAROS 0.15.0-dev · 20 décembre 2026 · Version locale de développement

Sur les 11 séquences de contrôle, le taux de pixels qui présentent un bref pic ou creux de couleur passe de **0,0765 % à 0,0347 %**. La baisse relative atteint 54,6 %. Le contraste local moyen recule de 2,9 %. Ces résultats décrivent les déplacements testés. Un trait fin qui traverse un pixel peut aussi être compté.

## Essayer la mise à jour

Depuis la racine du jeu, lance une des deux commandes suivantes pour partir rue de Rivoli. Utilise la caméra FPV et le profil Élevé. La première commande active le filtrage temporel par défaut. La seconde permet de le désactiver pour ce lancement, en conservant les nouveaux matériaux et les ombres.

```sh
./jouer.sh --paris 2 100 17
IKAROS_TAA=0 ./jouer.sh --paris 2 100 17
```

- **Rivoli**. Suis les rambardes du premier étage, puis incline la caméra vers les arcades. Essaie aussi le contre-la-montre avec `./jouer.sh --rivoli`.
- **Châtelet**. Observe les fenêtres des façades en biais et les îlots au milieu du carrefour. C’est la vue où la perte de contraste reste la plus sensible.
- **Louvre**. Rejoins le départ 10 et observe les lignes des toits en translation latérale.
- **Perth**. Lance `./jouer.sh --perth 2 100`. La touche L change l’éclairage. Compare les vitrages et la chaussée à l’heure bleue.

Le filtrage suit la **caméra FPV**, quel que soit le mode de pilotage. GPS, Sport et Acro gardent leurs commandes et leurs lois de vol. Le Val d’Or, les caméras extérieures, le mode photo et les menus conservent leur traitement spatial habituel.

## Ce qui change

- **[Anticrénelage temporel](../../src/temporal.hpp)**. Après la résolution MSAA, le jeu retrouve la position de chaque point dans la vue précédente à partir de la profondeur et du mouvement de la caméra. Le déplacement naturel du drone apporte les décalages entre les images. La projection reste fixe en vol stationnaire. Le HUD est dessiné ensuite.
- **Protection contre les traînées**. En cas de changement de profondeur ou de couleur, la contribution de l’image précédente diminue. Elle est bornée par les quatre pixels voisins et disparaît à 48 pixels de déplacement par image. Une correction limitée compense la douceur de l’interpolation sur les axes concernés. Le moteur ne calcule pas la vitesse de chaque objet. Une voiture, un reflet ou une hélice peuvent encore laisser une trace.
- **Coupures**. L’historique repart de zéro après un changement de carte, de taille, de lumière ou de convention de profondeur, une grande rotation, une téléportation ou un retour en arrière. Chocs et immersions suspendent le filtre. Seuls les rendus urbains avec MSAA et ombres de contact l’utilisent. À Paris, le seuil d’activation est de 85 % de résolution interne et le filtre reste actif jusqu’à 80 % en descente. À Perth, le seuil est fixe à 85 %. Les deux textures temporaires RGBA16F occupent environ 35,2 Mio à 1 920 × 1 200.
- **[Façades et ombres parisiennes](../../src/paris_render.hpp)**. Les joints suivent la trame des pierres, les vitrages photographiés conservent davantage de détail sous les reflets et le relief de proximité dépend de la direction du soleil. Pour les ombres proches, quatre lectures bilinéaires suivent la pente de la surface. Le fondu vers les ombres lointaines s’étend de 49 à 71 m.
- **[Chaussées des deux villes](../../src/perth_surfaces.hpp)**. Le grain de la chaussée, les marquages et l’usure des bordures exploitent les textures déjà chargées. Le filtrage des joints de trottoir se fait séparément dans les deux directions. Les sources cartographiques et la géométrie restent celles de la [révision du relief](../v18/README.md).

## Comparaison visuelle

Ouvre le [fichier HTML](comparatif.html) localement. Les 110 images sont intégrées. Choisis une vue, clique sur Lecture, puis déplace le séparateur. Le zoom agrandit la même zone des deux côtés. Les cinq positions sont espacées de 2 cm. La lecture en boucle sert à repérer les changements et ne reproduit pas la vitesse du vol.

| Séquences | 0.14 avant | Matières et ombres | 0.15 avec TAA | Baisse relative totale |
|---|---:|---:|---:|---:|
| Rivoli | 0,1501 % | 0,1479 % | 0,0559 % | 62,8 % |
| Châtelet | 0,2694 % | 0,2489 % | 0,0699 % | 74,0 % |
| Louvre | 0,0173 % | 0,0176 % | 0,0046 % | 73,5 % |
| Paris, 9 vues | 0,0760 % | 0,0727 % | 0,0276 % | 63,6 % |
| Perth, 2 vues | 0,0787 % | 0,0800 % | 0,0667 % | 15,3 % |
| **Ensemble, 11 vues** | **0,0765 %** | **0,0740 %** | **0,0347 %** | **54,6 %** |

Le [CSV](stabilite.csv) contient les trois variantes `old`, `off` et `new`. Le rendu logiciel Mesa sur CPU a produit 198 PNG de contrôle en 672 × 378, avec les mêmes poses, l’instant fixé à 5 s et le profil Élevé. Le comparatif utilise des WebP compressés. Les calculs utilisent les PNG originaux.

Pour chacune des trois images intermédiaires, le test compte un pixel si au moins un canal dépasse de plus de 10 niveaux sur 255 les deux valeurs voisines dans le temps, en haut ou en bas. Le résultat est la moyenne des onze séquences de même taille. Sur la dernière pose, le contraste local est la moyenne des différences absolues de luminance entre pixels adjacents, horizontalement et verticalement. Il passe de 4,483 à 4,353 niveaux. La pose répétée avec le temps arrêté est identique au pixel près pour les 33 séries. Ce dernier contrôle vérifie la reproductibilité, avec le même historique et le même instant.

Ces captures sont des tests de rendu sur CPU. Elles ne prédisent ni les performances de la Radeon ni le comportement de la totalité des deux villes à pleine vitesse. Le bord du quai au premier plan de la vue d’Iéna reste irrégulier. Cette révision ne remodèle pas le pont.

## Radeon 780M

Les six rapports de la [série finale](mesures-780m.csv) identifient la Radeon 780M Graphics dans le contexte OpenGL du jeu, avec radeonsi sous Wayland. Les deux parcours de 30 secondes alternent trois fois, en 1 920 × 1 200, profil Élevé, Soleil, MSAA 4×, VSync désactivée. Les chronométrages OpenGL sont positifs pour chaque image. La [référence 0.14](../v18/mesures-780m.csv) utilise les mêmes réglages.

| Trajet | FPS moyens | 1 % bas | P99 en ms | Rendu GL moyen en ms | Images au-delà de 16,67 ms |
|---|---:|---:|---:|---:|---:|
| Rivoli · 0.14 | 83,18 | 60,35 | 15,72 | 10,73 | 16 / 7 503 |
| Rivoli · 0.15 | 77,65 | 57,32 | 16,54 | 11,48 | 56 / 7 034 |
| Seine · 0.14 | 104,08 | 66,05 | 14,33 | 8,26 | 8 / 9 342 |
| Seine · 0.15 | 95,76 | 61,80 | 15,17 | 9,07 | 11 / 8 601 |

Les quatre premières mesures de chaque ligne sont les médianes de trois passages. La dernière colonne cumule les dépassements des trois parcours. Les FPS moyens diminuent de 6,7 % à Rivoli et de 8,0 % sur la Seine. Le 1 % bas de Rivoli descend sous 60 FPS. Sur 15 635 images, 67 dépassent le budget de 16,67 ms et une seule dépasse 33,33 ms. Elle prend 43,48 ms à 3,02 s sur le dernier vol de la Seine. Le temps OpenGL de cette image est de 24,12 ms. Sa cause exacte reste indéterminée. La première vue de la tour Eiffel après le saut de caméra prend 14,26 ms en médiane.

Les rapports indiquent que le TAA est actif. Le filtre dispose d’une image précédente sur 15 626 images. Les neuf exceptions correspondent aux six débuts de parcours et aux trois coupures vers la tour Eiffel. Ce compteur mesure les images qui proposent un historique au shader. Chaque pixel peut encore le refuser.

Un [passage intermédiaire](mesures-780m-matieres.csv), après les matières et les ombres, avant le filtre temporel, a donné 85,69 FPS à Rivoli et 104,64 FPS sur la Seine. Cette paire de mesures donne un ordre de grandeur. Elle ne suffit pas à isoler précisément le coût GPU de chaque effet. Les vols chronométrés couvrent Paris. Perth a fait l’objet des contrôles visuels sur CPU.

Dans la session graphique autorisée, la commande `python3 tools/mesurer_780m.py` reproduit les six parcours. Le [relais du ThinkPad](../v16/relais-780m.md) peut aussi transmettre cette demande. Les fichiers bruts restent dans `runs/`. Les colonnes `taa` et `history_frames` des CSV de synthèse reprennent les champs `Temporal AA` et `Temporal history frames` des rapports de développement. Le binaire intermédiaire ne disposait pas encore du filtre.

## Reproduire les contrôles

Le test OpenGL hors écran vérifie les deux conventions de profondeur, la reprojection en translation et en lacet à 4 km de l’origine, une surface découverte, les coupures, le changement de taille et la désactivation. Il est intégré à [verifier.sh](../../verifier.sh).

```sh
cmake --build build --parallel 4 --target all paris_visual
ctest --test-dir build --output-on-failure
python3 -B -m unittest discover -s tests -p test_codex_780m.py
EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=true IKAROS_TAA=1 build/paris_visual temporal 672 2
```

Pour refaire les comparaisons, conserver une copie du binaire de référence avant de recompiler. Les commandes suivantes utilisent cet ancien binaire via la variable `IKAROS_AVANT`. Le répertoire temporaire garde les trois séries séparées. NumPy et Pillow sont nécessaires pour l’analyse.

```sh
set -eu
racine=$PWD
avant=$(realpath "${IKAROS_AVANT:?Indiquer le chemin du binaire paris_visual 0.14}")
serie=$(mktemp -d)
for version in old off new; do
    mkdir "$serie/$version"
    ln -s "$racine/assets" "$serie/$version/assets"
    (
        cd "$serie/$version"
        export EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=true IKAROS_TAA=1
        app="$racine/build/paris_visual"
        if [ "$version" = old ]; then app="$avant"; fi
        if [ "$version" = off ]; then export IKAROS_TAA=0; fi
        "$app" stability 672 2
        "$app" roads 672 2
    )
done
python3 tools/paris_stability.py "$serie/old/captures" "$serie/new/captures" \
    --variants "$serie/off/captures" "$serie/stabilite.csv"
printf '%s\n' "$serie/stabilite.csv"
```

Les crédits des données et des photographies figurent dans les notices de [Paris](../../assets/paris/NOTICE.txt) et de [Perth](../../assets/perth/NOTICE.txt). Les nouveaux traitements graphiques ne chargent aucune ressource externe supplémentaire.
