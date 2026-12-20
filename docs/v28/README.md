# Vol au ras de l’eau

**IKAROS 0.17.1-dev · 20 décembre 2026** · [Accueil](../../README.md) · [English](../../README.en.md) · [Les trois cartes en Vulkan](../v27/README.md)

![Reflet de la tour Eiffel près du pont d’Iéna à deux mètres au-dessus de la Seine](paris-iena.webp)

## Voir les rides sous le drone

Lance `./jouer.sh --vulkan --medium --lac 1`. Reste en GPS, quitte le ponton et stabilise-toi entre 0,5 et 1,2 m au-dessus de l’eau. Bascule en vue verticale, puis monte lentement jusqu’à 4 m. Tu devrais voir le centre du souffle s’élargir et les rides s’estomper. En déplacement, observe le sillage derrière le drone.

| Vulkan | Clavier | DualSense | Xbox |
|---|---|---|---|
| Regarder sous le drone | **V** | **L1 + Triangle** | **LB + Y** |
| Revenir en FPV | **V** | **Triangle** | **Y** |

Le nez du drone indique le haut de l’écran. La vue verticale fonctionne aussi pendant les démos. Le mode de vol reste le même. Un redémarrage ou un impact rétablit la caméra FPV.

## Reflets sur la Swan River

| Avant | Nouveau rendu |
|---|---|
| ![Ferry à Perth avant le changement](perth-reflets-avant.webp) | ![Passerelle derrière le ferry dans le nouveau rendu](../v27/perth-ferry.webp) |

## Même caméra, même instant, seul le régime moteur change

[Ouvrir le comparateur interactif](comparaison.html) depuis une copie locale du projet. Choisis une carte puis déplace la séparation pour voir l’effet des rotors.

Images du jeu en Vulkan à 1 920 × 1 200, de jour et par temps clair. Pour isoler le souffle, le test maintient artificiellement le drone à 55 cm, même quand les moteurs sont coupés. La caméra de contrôle observe la zone de biais. Le filtre temporel est désactivé pour cette comparaison.

| Site | Moteurs coupés | Régime de stationnaire |
|---|---|---|
| Val d’Or | ![Lac sans souffle](lac-calme.webp) | ![Rides sous les hélices sur le lac](lac-souffle.webp) |
| Perth | ![Reflets de Perth sur la Swan](perth-calme.webp) | ![Rides sur la Swan](perth-souffle.webp) |
| Paris | ![Surface de la Seine](paris-calme.webp) | ![Reflets perturbés sur la Seine](paris-souffle.webp) |

## En vol

| Vue verticale à 1,15 m | Vue FPV à 32 cm |
|---|---|
| ![Rides vues à la verticale au Val d’Or](lac-verticale.webp) | ![Montagnes et sapins dans le lac](lac-fpv.webp) |
| ![Souffle vu à la verticale à Perth](perth-verticale.webp) | ![Reflets des immeubles de Perth](perth-fpv.webp) |
| ![Souffle vu à la verticale sur la Seine](paris-verticale.webp) | ![Survol de la Seine](paris-fpv.webp) |

## Ce qui est simulé

Le [calcul du souffle](../../src/rotor_wash.hpp) estime la poussée à partir du régime moyen, de la masse et des paramètres du châssis. L’axe des hélices et le vent décalent le point d’impact. À plat, l’effet disparaît à 3,5 m. Il se coupe aussi au sol, moteurs arrêtés, en vol inversé, après une collision ou lors d’une immersion. Le calcul tient compte des pontons et du relief.

Les [ondes communes à OpenGL et Vulkan](../../src/water_surface.hpp) perturbent les normales de la surface. Les petites vagues se propagent vers l’extérieur et le sillage s’allonge vers l’arrière avec la vitesse. Les détails fins s’atténuent à mesure que leur taille à l’écran diminue. Chaque carte conserve sa propre teinte. Les reflets suivent le roulis de la caméra.

C’est un effet visuel. Le niveau d’eau et la physique du drone restent inchangés. Le sillage est recalculé à chaque image à partir de la pose courante. Il ne persiste pas après la coupure des moteurs.

## Mesures de descente

Une passe par carte sur la Radeon 780M du ThinkPad sous Wayland et Vulkan RADV, en profil Moyen. Résolution de la scène et des reflets de 1 920 × 1 200, MSAA 4×, filtre temporel et limiteur à 60 FPS. Le parcours de contrôle descend de 3,60 m à 32 cm avec la caméra orientée vers la surface et une vitesse horizontale de 1 m/s. La prise de vue s’effectue hors chronométrage.

| Carte | Images | FPS moyens | Travail médian en ms | P99 en ms | Maximum en ms | Images au-delà de 20,83 ms |
|---|---:|---:|---:|---:|---:|---:|
| Perth | 150 | 59,99 | 12,2 | 16,69 | 16,7 | 0 |
| Val d’Or | 150 | 60,0 | 11,6 | 16,67 | 16,68 | 0 |
| Paris | 150 | 60,0 | 11,98 | 16,68 | 16,69 | 0 |

Les intervalles comprennent le limiteur. Le travail médian inclut le calcul CPU et l’attente de fin du rendu Vulkan, hors limiteur et acquisition de la surface. Les [résultats par carte](survols-780m.csv) concernent uniquement ces courtes descentes. Les [parcours de 30 secondes](../v27/README.md) couvrent aussi les villes, les changements de plan et les variations de météo.

Pour reproduire les contrôles, utilise les [deux demandes de mesure Vulkan](../v27/README.md#reproduire-les-essais). Après chaque trajet sur l’eau, le jeu produit un fichier `runs/eau-sdlgpu-*.csv` et les quatre vues `-eau-calme`, `-eau`, `-eau-verticale` et `-eau-fpv` dans `captures/`. Rivoli ne comporte aucune descente sur l’eau.

## Vérification OpenGL

La version OpenGL a également été testée sur la Radeon 780M avec le pilote radeonsi sous Wayland. Une passe de 30 secondes par trajet, en 1 920 × 1 200, profil Élevé, soleil, MSAA 4× et synchronisation verticale désactivée. Le profil, la scène et la cadence diffèrent de ceux du test Vulkan. Ces essais couvrent Paris uniquement.

| Parcours | FPS moyens | 1 % bas | P99 en ms | Rapport local dans `runs/` |
|---|---:|---:|---:|---|
| Rivoli | 75,59 | 56,50 | 16,48 | `benchmark-rivoli-1797779251780.txt` |
| Seine | 92,31 | 61,96 | 15,51 | `benchmark-paris-1797779284350.txt` |
