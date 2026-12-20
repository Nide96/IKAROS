# IKAROS · Musique et sons de vol

[Écouter les huit pistes en 1 min 36](IKAROS-Selection.mp3) · [Écouter un vol de 1 min 08 avec les bruitages](IKAROS-Vol.mp3) · [Sources et crédits](../../CREDITS.md)

L’aperçu enchaîne douze secondes de chaque adaptation. Dans le jeu, chaque morceau dure entre 1 min 24 et 4 min 46. La sélection représente environ 23 min 43 de musique, fins de réverbération comprises.

| Repère | Titre dans le jeu | Partition | Vol |
|---|---|---|---|
| 0:00 | Barcarolle | Mendelssohn, Chant de gondolier vénitien, op. 30 n° 6 | Survol |
| 0:12 | Clair de lune | Debussy, Suite bergamasque, III | Survol |
| 0:24 | Chopin op. 28/4 | Chopin, Prélude en mi mineur | Survol |
| 0:36 | Intermezzo | Brahms, op. 118 n° 2 | Survol |
| 0:48 | Vivaldi RV 356 | Vivaldi, L’estro armonico, concerto n° 6, I | Sport et Acro |
| 1:00 | Prestissimo | Beethoven, Sonate n° 1, IV | Sport et Acro |
| 1:12 | Chopin op. 10/12 | Chopin, Étude en do mineur | Sport et Acro |
| 1:24 | Bach BWV 847 | Bach, Prélude en do mineur, livre I | Sport et Acro |

Le [lanceur bilingue](../v32/README.md) reste silencieux sauf si tu demandes un extrait dans **Audio**. Le menu classique OpenGL et les modes GPS, Altitude et Angle utilisent la première sélection. Le mode de vol détermine la sélection, quelle que soit la caméra. Le passage entre les deux ambiances se fait en fondu après trois secondes dans la nouvelle catégorie. Passer de Sport à Acro ou changer de caméra conserve le morceau en cours.

Le lecteur mélange les quatre titres de chaque sélection au lancement. Chaque tour parcourt les quatre titres et le premier morceau du tour suivant diffère du dernier entendu. Les changements manuels comptent dans la rotation. Un redémarrage du drone ne remet pas la musique au début.

## Commandes en vol

| Action | Clavier | DualSense | Xbox et Steam Deck |
|---|---|---|---|
| Piste suivante de la sélection | **Maj + N** | **L1 + L3** | **LB + LS** |
| Changer le mode musical | **Maj + M** | **L1 + R3** | **LB + RS** |
| Couper ou rétablir tout le son | **M** | | |

Sur la manette, maintiens le bouton supérieur gauche avant de cliquer sur le stick. Le titre s’affiche brièvement après un changement manuel. Pour changer de site au sol en Vulkan, appuie sur **N** seul.

- **Adaptative** est le réglage de départ. Le niveau baisse en vol et avec la vitesse pour laisser entendre les hélices. En pilotage manuel, quinze secondes d’ambiance séparent les morceaux lorsque le drone est en l’air.
- **Coupée** conserve les rotors, la météo, la circulation et les interactions.
- **Constante** garde un niveau musical stable entre le menu et le vol et enchaîne les pistes après leur réverbération.

Les modifications en vol valent pour la session en cours. Pour conserver tes réglages, choisis-les dans l’onglet **Audio** du lanceur. Les deux moteurs utilisent le même [mixage stéréo à 48 kHz](../../src/soundtrack.hpp). La musique s’efface pendant les collisions, les immersions et les relectures. La pause suspend la lecture. Les anciens exports vidéo gardent leur propre bande sonore pour éviter de superposer deux morceaux.

## Des Alpes à la Seine

Le [scénario d’écoute](../../tools/ecoute.cpp) impose la trajectoire, les régimes et le tirage des titres. Les bruitages proviennent du même mélangeur que celui du jeu.

| Repère | À écouter dans [le vol](IKAROS-Vol.mp3) |
|---|---|
| 0 s | Démarrage, verrouillage mécanique et Barcarolle dans le menu |
| 8 s | Arrivée au ponton du Val d’Or, décollage à 10 s et passage des anneaux |
| 14 s | Mode Sport, arrivée de Vivaldi en fondu et souffle au ras du lac |
| 25 s | Traversée de Perth près du ferry, puis averse à partir de 31 s |
| 44 s | Retour en GPS sur la Seine, transition vers Debussy et passage sous le pont d’Iéna |
| 65 s | Entrée dans l’eau et perte progressive du son dans la caméra FPV |

Les [ambiances](../../src/soundscape.hpp) suivent les positions du drone et des sources mobiles. Les voitures et péniches s’entendent à proximité. Une surface couverte atténue la pluie et produit deux réflexions courtes du bruit des moteurs. La détection repose sur le décor résident et reste approximative. Le souffle dans l’eau réutilise le [calcul des rides](../v28/README.md). En Vulkan Moyen, le ferry de Perth, les kayaks et les oiseaux du lac utilisent leurs trajectoires dans la scène.

Les [sons mécaniques](../../src/flight_foley.hpp) signalent le démarrage, le déplacement et la validation dans les menus, le décollage, le posé, le changement de mode et les passages d’anneaux.

## Reproduire les extraits

Depuis la racine du projet, `./tools/ecoute.sh` compile le lecteur hors ligne et écrit quatre MP3 dans `captures/son/` avec FFmpeg et libmp3lame. Il produit la sélection, le vol, les bruitages seuls et l’ancien piano isolé. Le jeu [synthétise les instruments](../../src/flight_music.hpp) à partir des [notes intégrées](../../src/flight_scores.hpp). Il ne lit aucun MP3 et ne télécharge rien.

Pour régénérer les données musicales uniquement, exécuter `python3 tools/flight_scores.py` dans un environnement contenant `mido==1.3.3`. Le script vérifie les empreintes SHA-256 des fichiers Mutopia, téléchargés au premier usage ou placés dans le dossier passé à `--cache`. Le jeu et les extraits se compilent sans cet outil.

Les [anciens extraits du mix](IKAROS.mp3), du [prélude de Bach au piano électrique](IKAROS-Prelude.mp3) et des [bruitages seuls](IKAROS-Bruitages.mp3) restent disponibles pour comparaison. La boucle du BWV 846 n’est plus jouée dans le simulateur.
