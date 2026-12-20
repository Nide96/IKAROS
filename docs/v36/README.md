# IKAROS 0.18.0-dev · Fluidité sous Vulkan

[Français](../../README.md#mesures-vulkan) · [English](../../README.en.md#vulkan-benchmarks) · [Vols de 30 secondes](vols-780m.csv) · [Mesures par caméra](cameras-780m.csv)

Le 20 décembre 2026, sur la **Radeon 780M du ThinkPad**, les quatre vols FPV atteignent entre **59,98 et 59,99 FPS** de médiane. Trois des 21 600 images dépassent 20,83 ms, toutes au même changement de plan à Perth. Le profil Moyen maintient la scène et les reflets à 100 % pendant ces douze vols.

Les séquences supplémentaires des caméras montrent deux ralentissements au Val d’Or. Le détail ci-dessous les conserve, car les médianes seules les masquent.

## Vols FPV avec météo variable

Les mesures utilisent SDL3 GPU, Vulkan RADV PHOENIX sous Wayland, une sortie de 1 920 × 1 200, le MSAA 4×, le filtre temporel et une limite de 60 FPS sans VSync. Le jeu vérifie la Radeon utilisée avant et après le rendu. Le travail est exprimé en millisecondes avant la pause du limiteur.

La colonne « avant » vient d’un passage avec le rendu 0.17.1 instrumenté pour le protocole 0.18. Le reste du tableau utilise les médianes de trois passages de la version finale de développement. Les faibles écarts de temps peuvent relever de la variabilité entre les vols. Aucun parcours n’atteint 11 ms de travail médian.

| Trajet | FPS | 1 % bas | Travail avant | Travail 0.18 | P99 du travail | Pic par passage¹ | Sous 48 FPS |
|---|---:|---:|---:|---:|---:|---:|---:|
| Paris, Rivoli | 59,99 | 59,51 | 12,82 | 12,73 | 14,58 | 17,96 | 0 |
| Paris, Seine | 59,99 | 59,77 | 12,04 | 11,88 | 13,88 | 16,93 | 0 |
| Perth | 59,98 | 58,34 | 12,07 | 11,77 | 13,91 | 21,34 | 3 |
| Val d’Or | 59,99 | 59,68 | 11,70 | 11,67 | 13,59 | 17,28 | 0 |

¹ Médiane des pires intervalles de chaque passage, limiteur inclus. La dernière colonne additionne les images de plus de 20,83 ms sur tous les passages de la 0.18.

## Les quatre caméras

Chaque vue parcourt la même trajectoire à la même heure, par temps clair. Les dix images de chauffe et les captures ne comptent pas dans les 300 images mesurées. Les durées de travail sont les médianes en millisecondes.

| Trajet | Caméra | FPS | 1 % bas | Travail avant | Travail 0.18 | Scène min. | Reflet min. |
|---|---|---:|---:|---:|---:|---:|---:|
| Paris, Rivoli | FPV | 59,99 | 59,88 | 12,72 | 12,59 | 100 % | 100 % |
| Paris, Rivoli | Poursuite | 59,99 | 59,84 | 12,75 | 12,69 | 100 % | 100 % |
| Paris, Rivoli | Cinéma | 59,99 | 59,82 | 12,66 | 12,70 | 100 % | 100 % |
| Paris, Rivoli | Verticale | 59,99 | 59,91 | 12,50 | 12,56 | 100 % | 100 % |
| Paris, Seine | FPV | 59,99 | 59,91 | 12,09 | 11,80 | 100 % | 100 % |
| Paris, Seine | Poursuite | 59,99 | 59,84 | 12,12 | 11,94 | 100 % | 100 % |
| Paris, Seine | Cinéma | 58,93 | 51,16 | 16,42 | 16,32 | 100 % | 100 % |
| Paris, Seine | Verticale | 59,99 | 59,83 | 11,94 | 11,98 | 100 % | 100 % |
| Perth | FPV | 59,99 | 59,81 | 12,24 | 11,91 | 100 % | 100 % |
| Perth | Poursuite | 59,99 | 59,80 | 12,27 | 11,96 | 100 % | 100 % |
| Perth | Cinéma | 59,99 | 59,85 | 12,11 | 11,83 | 100 % | 100 % |
| Perth | Verticale | 59,99 | 59,84 | 6,34 | 6,34 | 100 % | 100 % |
| Val d’Or | FPV | 59,99 | 59,85 | 12,22 | 11,87 | 100 % | 100 % |
| Val d’Or | Poursuite | 59,99 | 59,82 | 13,30 | 13,26 | 90 % | 90 % |
| Val d’Or | Cinéma | 59,94 | 58,19 | 14,43 | 14,20 | 90 % | 90 % |
| Val d’Or | Verticale | 59,99 | 59,86 | 7,07 | 7,23 | 100 % | 100 % |

## Ce que les médianes masquent

- **Paris, Seine**. La première image du plan de la tour Eiffel prend 16,72, 16,67 et 16,72 ms, contre 18,78 ms avant. Sur les trois passages, les ombres sont préparées vers la dix-septième seconde. Le pire intervalle observé sur les trois vols est de 17,21 ms, préparation incluse.
- **Perth**. À 26 secondes, le passage du panorama aux rues atteint 21,34, 21,19 et 21,68 ms, contre 23,25 ms avant. La carte d’ombres est réutilisée et aucun bloc n’est chargé en urgence. Les mesures ne permettent pas d’attribuer le temps restant à un objet précis.
- **Val d’Or**. Sur les 14 400 images des séquences par caméra, les 287 images de plus de 20,83 ms se concentrent sur deux séquences du lac. Au premier passage, Cinéma tombe à 49,30 FPS en moyenne, avec un pic à 71,26 ms. Au deuxième, Poursuite tombe à 27,06 FPS avec un pic à 69,87 ms. La résolution passe à 90 % pendant les deux incidents. Le troisième passage ne reproduit aucun des deux. Leur cause reste à établir.
- **Contrôle indépendant**. Un quatrième passage, exclu des médianes, vérifie les mêmes sources sur les deux cartes. Au Val d’Or, Poursuite atteint 59,99 FPS et Cinéma 59,96 FPS. Sur les huit vues de Perth et du lac, aucune image ne dépasse 20,83 ms. Le vol complet de Perth conserve une pointe à 21,20 ms.

Les rapports du contrôle indépendant sont `sdlgpu-perth-1797789547301` et `sdlgpu-alpine-1797789607273`. Les fichiers bruts, les captures et les identifiants du relais restent sur le ThinkPad.

## Ce qui change en vol

- **Paris et Perth**. Le moteur utilise la vitesse et la direction du drone pour préparer les prochains blocs et les textures de route. La prévision couvre jusqu’à trois secondes de vol dans une limite de 192 m. En démo, le moteur connaît aussi le prochain changement de plan et le retour au début de la boucle. En vol libre, un demi-tour reste possible à tout instant.
- **Ombres en démo**. Avec suffisamment de marge, la 0.18 prépare les ombres solaires du prochain plan dans une texture de 36 Mio. Elle attend que tous les blocs concernés soient disponibles. Si la lumière, la saison des arbres ou la position ne correspondent plus, le moteur recalcule les ombres à l’arrivée. Les compteurs `shadow_staged` et `shadow_reused` distinguent les deux opérations.
- **Circulation**. L’anticrénelage temporel peut suivre jusqu’à six voitures ou fourgonnettes proches dans l’image précédente. Il abandonne le suivi si la correspondance est ambiguë, si le déplacement dépasse 32 pixels ou si plus de 50 ms séparent les deux vues. Les autres acteurs mobiles ont un masque distinct de celui de l’eau.
- **Trois cartes**. Le profil Moyen envoie la première série de commandes à Vulkan dès que les ombres et le reflet sont prêts à calculer. Le processeur peut alors préparer la vue principale pendant leur exécution. Le jeu attend la fin de l’image avant de lire les commandes de vol suivantes.
- **Charge prolongée**. À partir de 24 images consécutives au-dessus de 17,1 ms ou de 12 au-dessus de 20,83 ms, le premier palier réduit le reflet à 90 % par axe. Le deuxième réduit aussi la scène. À 1 920 × 1 200, ce réglage donne 1 728 × 1 080. Le moteur attend environ 150 images de marge avant de remonter d’un palier. Le HUD reste natif et la simulation physique conserve ses 480 Hz.

## Protocole reproductible

Le [script de campagne](../../tools/campagne_780m.py) utilise le [relais du ThinkPad](../v16/relais-780m.md). Depuis la racine du dépôt, lance la commande suivante pour trois passages par trajet.

```bash
python3 tools/campagne_780m.py
```

L’option `--passes 1` réduit la campagne à un seul passage. Les deux itinéraires parisiens se terminent avant le départ vers Perth et le Val d’Or. Le terminal indique comment reprendre une attente interrompue. Le relais contrôle les sources, le périphérique Vulkan sélectionné, le pilote et les fichiers produits. Les traces des quatre vues sont liées au bilan par une empreinte SHA-256.

Le fichier `runs/campagne-780m-*.html` s’ouvre hors ligne dans un navigateur. Il affiche, pour chaque trajet, les pointes de travail par tranches de 50 ms et les quatre vues du premier passage. Les images se trouvent dans le dossier `captures/` du dépôt. Les courbes utilisent la même échelle sur toutes les cartes.

Le [CSV des vols](vols-780m.csv) conserve les passages individuels, les pics et les compteurs de chargement. Le [CSV des vues](cameras-780m.csv) donne les résultats par caméra et les identifiants des rapports. Les fichiers bruts restent dans `runs/`. Une cellule vide indique un compteur absent dans la version de référence.

Les intervalles `ms` incluent l’attente du limiteur. Le temps `work_ms` additionne la préparation et la soumission des commandes (`record_ms`) et l’attente finale (`wait_ms`). L’acquisition de la surface (`acquire_ms`) est mesurée séparément. Ces durées sont relevées par le processeur. Elles ne mesurent ni la durée GPU isolée ni la latence entre la manette et l’écran. Le P99 est le temps sous lequel se situent environ 99 % des images. Le 1 % bas est calculé à partir de la durée moyenne des images les plus lentes.

Chaque trajet se termine par un contrôle visuel distinct. Le moteur force le reflet réduit, puis la scène réduite et enfin le retour au format natif. Ces captures dans `captures/` portent les suffixes `-reflet90`, `-scene90` et `-scene100`. Elles sont exclues des mesures. Les [commandes des quatre caméras](../v35/README.md) restent disponibles en vol libre et en démo.
