# IKAROS 0.23 · Régularité des quatre vols

Les mesures du 24 décembre 2026 utilisent la Radeon 780M du ThinkPad sous Wayland et Vulkan RADV, en plein écran à 1 920 × 1 200. Le profil Moyen dynamique vise 60 i/s avec TAA, MSAA 4× et météo variable. Chaque campagne comprend un vol de 30 secondes par trajet et quatre séquences de caméra de 300 images par trajet. Le jeu conserve la première image du vol et attend la fin de la file de rendu avant de clôturer le chronométrage.

## Dernière validation sur écran

| Trajet | Images | Moyenne | P99 | Maximum | Au-delà de 20,83 ms |
|---|---:|---:|---:|---:|---:|
| Rivoli | 1 800 | 59,97 i/s | 16,70 ms | 19,50 ms | 0 |
| Seine | 1 800 | 59,97 i/s | 16,74 ms | 17,60 ms | 0 |
| Perth | 1 800 | 59,98 i/s | 16,69 ms | 16,82 ms | 0 |
| Val d’Or | 1 800 | 59,98 i/s | 16,70 ms | 17,09 ms | 0 |

**Les 7 200 images des quatre vols et les 4 800 images des caméras restent sous 20,83 ms.** Les dix passages ciblés respectent le seuil, et le maximum global de 19,50 ms correspond à la première image de Rivoli. La scène et les reflets restent à 100 % sur les 12 000 images.

Au lac, la caméra Cinéma respecte le budget de travail de 16,67 ms sur ses 300 images. Le témoin le dépassait sur 38 images et réduisait la définition du reflet sur 188 images. Entre 7,50 et 8,20 s, le travail médian sur 43 poses passe de 17,57 à 15,61 ms.

## Points corrigés

- À Paris et Perth, le jeu actualise les textures visibles avant les deux vues. Il prépare ensuite au plus une dalle de réserve quand la Radeon travaille déjà sur les ombres et le reflet. La réserve utilise un tampon de transfert réutilisable. Les orthophotos JPEG sont décodées directement en RGBA. Aux limites de quartier, les dalles prêtes sont copiées immédiatement. Un déplacement imprévu garde un chargement direct de secours.
- Au lac, un premier dessin de la profondeur de l’eau et du relief opaque évite de calculer les matériaux des surfaces cachées. Les herbes déplacées par le vent et les lampions restent dans la passe couleur. Les deux dessins du relief utilisent la même liste de triangles.
- Pour les reflets du lac, une grille de 4 m de côté par cellule repère les berges sèches d’après les sommets du terrain. Les cases touchant une surface à 2 cm de l’eau ou moins restent potentiellement humides. Les requêtes hors de la zone certifiée conservent le reflet. Le masque protège aussi les échantillons des vagues et du filtrage. En plongée presque verticale, le moteur évite le coût de ce calcul.

Les tests CPU comparent les textures avec la version de référence, y compris les quatre canaux, les changements de direction et les sauts de quartier. Les tests de visibilité ont contrôlé 90 337 rayons sur 282 masques du lac. Les mesures sur la Radeon restent distinctes de ces contrôles fonctionnels.

## Ce que les mesures permettent de conclure

Lors de la [première campagne](README.md#en-vol-sur-la-radeon-780m), 123 des 7 064 intervalles ont dépassé 20,83 ms. Le témoin instrumenté, avant optimisation, comptait déjà zéro dépassement sur 7 200 images et zéro sur les 4 800 images de caméra. Les pauses de 40 à 50 ms ne peuvent donc pas être attribuées à un changement précis du moteur ou de CachyOS.

Sur la 780M hors écran, à définition identique, la prépasse de profondeur a économisé 2,01 ms en médiane sur 40 comparaisons appariées du plan Cinéma du lac entre 7,25 et 8,20 s. Le test du masque des berges a ensuite mesuré 0,43 ms de gain médian sur 20 paires sur cette portion. Les comparaisons RVB ont porté respectivement sur 18 et 79 images de 1 920 × 1 200, sans pixel différent. Les deux essais ont des références distinctes. Les gains ne s’additionnent pas directement et ne prédisent pas la cadence en plein écran.

Une variante qui attendait la fin du rendu après chaque vue de préparation a porté la première image de Rivoli à 25,81 ms. Sur huit départs hors écran par variante, le travail médian de la première image était de 19,35 ms avec ces attentes et de 12,78 ms avec l’attente groupée d’origine. La version retenue conserve l’attente groupée. La durée du vol, les vues préparées et les seuils de qualité sont inchangés.

## Relire un passage

Le profil Moyen écrit un fichier `runs/etapes-sdlgpu-*.csv` associé à chaque rapport. Les relevés restent en mémoire pendant les séquences chronométrées. Pour examiner les intervalles lents du dernier vol à Rivoli sous Linux, depuis la racine du dépôt, utiliser le rapport correspondant.

```sh
rapport=$(find runs -maxdepth 1 -name 'sdlgpu-rivoli-*.txt' | sort | tail -n 1)
python3 tools/analyse_trames.py "$rapport"
```

[Le lecteur de traces](../../tools/analyse_trames.py) vérifie le rapport Vulkan, la chronologie et les caméras. Il affiche les intervalles supérieurs à 1 000 / 48 ms ou le maximum de chaque vue quand tous les intervalles restent sous ce seuil. La durée murale de chaque étape inclut le temps passé hors processeur. Le temps du fil principal est mesuré séparément sous Linux. Il se recouvre avec cette durée. L’attente finale couvre la file et le réveil du fil. Seul un chronométrage interne au GPU isolerait le temps de calcul sur la puce.

Les [dix passages de référence](../v66/phase-4.md#passages-ciblés) restent utiles pour les futures régressions. La [phase 5](../v66/feuille-de-route.md#phase-5--des-passants-qui-vont-quelque-part) peut avancer en parallèle de ce suivi.
