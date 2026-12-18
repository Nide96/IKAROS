# IKAROS 0.11.0 · Paris en vol

[Comparer les deux versions](comparatif.html) · [Données et crédits](../../assets/paris/NOTICE.txt) · [Façades de Rivoli](../v10/README.md)

![La fontaine de Varsovie vue depuis le point de vol signalé](paris-varsovie.png)

## Retrouver les lieux

```bash
./jouer.sh --paris 2 100 2
```

Le départ 2 fait face à la tour Eiffel. Appuyer sur **C** pour la vue FPV, puis sur **Espace** pour décoller. **Entrée** lance la démonstration du pont d’Iéna. **L** bascule entre les éclairages en qualité Élevé. **N** change de site avant le premier décollage.

| Départ | Détail à vérifier |
|---|---|
| 2 · Trocadéro | Passer entre les jets et longer la margelle. L’eau des bassins interrompt le vol au contact. Les jets se traversent. |
| 6 · Invalides | Regarder vers le dôme depuis le toit. La nef de Saint-Louis occupe de nouveau son emprise. |
| 8 · Concorde | Contourner les deux fontaines et l’obélisque. Les huit guérites sont surmontées de figures en pierre. |
| 10 · Louvre | Survoler lentement la cour pour observer les reflets, les toits et les raccords du pavage. |
| 11 · Pont Neuf | Suivre la chaussée jusqu’à la place Dauphine. Les parapets s’arrêtent au carrefour. |
| 14 et 15 · Garnier et Sacré-Cœur | Descendre au niveau des marches. Le terrain est ajusté à l’axe de chaque escalier. |
| 17 à 19 · Rivoli, Louvre et Châtelet | Observer les ferronneries de biais à faible vitesse. Le goudron reste plus réfléchissant à l’heure bleue. |

## Ce qui a changé

Le premier comparatif reprend la pose enregistrée près du pont d’Iéna, à 30,44 m au-dessus de la Seine. L’image du sol et le relief incluaient des formes qui traversaient l’ancienne fontaine. Les nouveaux bassins sont horizontaux, avec des niveaux distincts. Les pelouses, les marches, les parapets, les canons et la maçonnerie ont leur propre géométrie. Les jets translucides restent exclus des collisions et des ombres opaques.

Les emprises et le relief proviennent des données IGN de la carte. La [Ville de Paris](https://cdn.paris.fr/paris/2023/02/09/carnet-balade-urbaine-climat_ma16_031222_compressed-fWgJ.pdf#page=7) et [MEGE](https://mege-paris.org/2021/02/18/les-fontaines-de-varsovie/) décrivent les cascades et les canons. Les [plans de la Concorde](https://cdn.paris.fr/paris/2024/04/29/presentation-reunion-publique-concorde-_-202404-3-_compressed_compressed-ZTBU.pdf#page=70) ont servi de référence pour les guérites. La géométrie des jets, les silhouettes sculptées et les baies de Saint-Louis sont des approximations. Le jeu reste hors ligne.

Sur les quais, les normales des triangles voisins sont moyennées sur les talus, sans déplacer les collisions. Le mémorial des Martyrs de la Déportation reçoit un parement de béton clair. La vue de contrôle de la porte Saint-Denis est recentrée sur son arche.

## Stabilité de l’image

La profondeur inversée en 32 bits flottants distingue mieux les surfaces proches l’une de l’autre à longue distance. Elle s’active à Paris avec OpenGL 4.5 ou `GL_ARB_clip_control`. Les autres configurations conservent la profondeur classique. Pour comparer les deux chemins sur la même machine, préfixer le lancement par `IKAROS_REVERSE_Z=0`.

La caméra conserve son orientation lors des petites translations. Les ombres sont calées sur leur grille de pixels. Les garde-corps sont filtrés selon leur taille à l’écran et les feuilles utilisent les échantillons du MSAA quand il est actif. Des seuils de sortie distincts des seuils d’entrée limitent les bascules de qualité et les apparitions répétées en bord de secteur.

### Protocole

Les deux versions rendent la même séquence de cinq poses espacées de 2 cm, puis répètent la dernière pose. Heure, animation, orientation et trafic sont figés pour isoler les effets du déplacement. Les images mesurent 800 × 450 pixels, en qualité Élevé à 100 %, sous Mesa llvmpipe. Les vues du comparatif sont enregistrées à 1 280 × 720, sans retouche.

L’écart RVB est la moyenne des différences absolues par canal entre deux images consécutives, sur une échelle de 0 à 255. La seconde mesure indique la part des pixels dont au moins un canal varie de plus de 16 niveaux. Un écart comprend aussi la parallaxe et les contours qui se déplacent normalement. Ces mesures renseignent sur la stabilité de ces cinq plans. Elles ne donnent ni un taux de scintillement global ni les FPS de la Radeon.

| Vue | Écart RVB 0.10 | Écart RVB 0.11 | Baisse | Pixels au-delà de 16 en 0.10 | Pixels au-delà de 16 en 0.11 |
|---|---:|---:|---:|---:|---:|
| Rue de Rivoli | 2,1624 | 1,9663 | 9,1 % | 3,235 % | 2,985 % |
| Châtelet | 3,7721 | 3,1673 | 16,0 % | 6,847 % | 5,834 % |
| Louvre | 0,6020 | 0,3244 | 46,1 % | 0,332 % | 0,146 % |
| Seine | 0,2924 | 0,1948 | 33,4 % | 0,221 % | 0,095 % |
| Toits | 0,4834 | 0,3076 | 36,4 % | 0,422 % | 0,142 % |

À pose et temps identiques, aucun pixel ne change dans les cinq vues, pour les deux versions. Le gain mesuré concerne les déplacements.

### Reproduire les contrôles

Les empreintes de cette page correspondent à la version 0.11.0. Pour vérifier les archives de Beaugrenelle, suivre [les contrôles de la 0.11.1](../v12/README.md).

Depuis le dépôt, dans une session hors écran disposant d’EGL, le dernier argument de chaque commande de rendu ci-dessous est la largeur de sortie. Les commandes écrivent dans `captures/` et n’utilisent pas la Blackbox du pilote.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 3 --target all paris_visual
ctest --test-dir build --output-on-failure
export EGL_PLATFORM=surfaceless SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy
./build/paris_visual tour 800
./build/paris_visual landmarks 1280
./build/paris_visual details 1280
./build/paris_visual stability 800
sha256sum -c docs/v11/SHA256SUMS
```

Pour comparer deux builds, conserver les séquences de `stability` dans deux dossiers séparés. Utiliser le même pilote et la même version du programme de capture compilé contre chaque moteur, avec la carte correspondante. Le script de mesure utilise NumPy et Pillow en lecture seule.

```bash
python3 -B tools/paris_stability.py captures-avant captures-apres
```

Le survol de contrôle échantillonne les 19 départs. Le test `paris_assets` décode tous les blocs et toutes les dalles, y compris les secteurs hors champ. Une rue sans défaut détecté dans ces contrôles peut encore présenter des raccords imparfaits à basse altitude. Les détails hors des 58 façades photographiées restent majoritairement procéduraux.
