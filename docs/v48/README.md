# IKAROS 0.21 · Physique FPV

## Essayer un profil

1. Lance `./jouer.sh`. Dans **Vol**, choisis une carte et un départ. Le ponton sud du Val d’Or laisse de la place pour les premiers tonneaux.
2. Ouvre **Physique FPV**. Clique sur une des quatre cartes ou utilise la ligne **Profil**. Tu peux changer de profil sans perdre les réglages Expert.
3. Appuie sur **3** ou choisis **Préparer un vol libre Acro / FPV**. Vérifie le résumé en haut à droite et valide avec **Espace**, **Options** sur DualSense ou **Start** sur Xbox. Le drone attend tes commandes au sol.
4. Pour comparer deux profils, garde le même départ et coupe le vent dans **Environnement**. Après le premier vol, appuie sur **Échap** puis **B** au clavier pour revenir au lanceur.

![Les quatre profils et le retour à la configuration d’origine](physique.png)

**Acro** laisse au pilote les gaz et les rotations. Même avec le profil École, le drone reste incliné quand tu relâches le manche. La caméra FPV est indépendante du mode de pilotage. Tu peux aussi partir en GPS, prendre de la hauteur puis appuyer trois fois sur **F** pour passer en Acro.

## Choisir sa réponse aux manches

| Profil | Roulis / tangage / lacet à pleine course | Réponse d’un moteur | Poussée par moteur |
|---|---|---|---|
| Origine | Réglages habituels | Selon la configuration | Selon la configuration |
| École | 379 / 358 / 376 °/s · TII ellipse et huit | 31 ms | 10,60 N |
| Freestyle | 650 / 650 / 367 °/s · courbe personnelle | 27,9 ms | 10,60 N |
| Racing | 708 / 487 / 434 °/s · TII circuit | 24,5 ms | 12,08 N |
| Expert | Courbe personnelle ou une des deux courbes TII | 70 à 130 % | 80 à 120 % |

Le tableau utilise le [fichier de vol fourni](../../flight.cfg). Les vitesses sont des consignes arrondies. Les valeurs personnelles de vitesse et d’expo ont la priorité sur chaque axe. Tu peux les vérifier dans **Commandes → Calibration et profil Acro**, puis **Tab**. [Origine des courbes TII](../v39/README.md)

Les profils reprennent la réponse moteur et les vitesses de rotation des châssis de référence. La masse, la batterie et l’inertie du drone restent celles du vol. Les trois profils prêts à voler activent les six réglages de la physique Acro 0.20.

## Ajuster le profil Expert

Dans **Réglages**, change de rubrique avec les flèches ou la croix directionnelle. Les curseurs évoluent par pas de cinq points. **100 %** correspond à la valeur de base de `flight.cfg`. Les valeurs physiques affichées tiennent compte des limites du simulateur.

### Manches et moteurs

Un temps de réponse plus court fait monter le régime plus vite. La courbe orange suit une hausse de consigne sur un seul moteur. La courbe verte suit la même hausse sur les quatre moteurs ensemble. Avec **Poussée dynamique** désactivée, les deux réponses se confondent.

![Temps de réponse et poussée des moteurs](moteurs.png)

### PID

Choisis le roulis, le tangage ou le lacet. **P** réagit à l’écart de vitesse de rotation, **I** compense un écart persistant et **D** amortit les variations rapides. Commence par modifier un seul gain de 5 % et refais la même figure. Le tableau affiche les gains avant compensation. Désactiver **PID 0.20** reprend le contrôleur précédent. Les curseurs continuent de régler ses gains.

![Les neuf gains du contrôleur](pid.png)

### Aérodynamique

La courbe simule une descente verticale à 5 m/s pendant 150 ms, puis le retour en stationnaire. Le sillage progressif met un court instant à se former puis à se dissiper. Pour tester la correction de lacet, fais un tonneau devant un repère fixe sans toucher au manche de lacet.

![Formation et dissipation du sillage](aero.png)

Le modèle des rotors permet d’activer les courbes TII et le PID 0.20. Le PID 0.20 permet la poussée dynamique, qui permet à son tour la portance limitée. Le sillage progressif et la correction du lacet sont indépendants une fois cette portance activée. Un réglage grisé retrouve sa valeur quand les conditions sont réunies.

## Sauvegarde et retour en arrière

- Le lanceur sauvegarde les choix dans `local/launcher.cfg` au lancement du vol ou à la fermeture du menu. Un ancien fichier garde le profil **Origine**.
- Pour retrouver le comportement précédent, choisis **Origine**. Pour effacer les réglages Expert des trois rubriques, valide deux fois **Réinitialiser le profil Expert**. **Échap** annule la confirmation.
- Les profils s’appliquent en vol libre Acro sur les trois cartes, sous OpenGL et Vulkan. Les commandes directes qui sautent le lanceur, les mesures automatisées, les étapes de l’école et les épreuves chronométrées gardent leurs propres réglages.
- Le lanceur laisse `flight.cfg`, l’atelier et les profils de périphériques intacts. Pour comparer les anciennes phases en modifiant `flight.cfg`, garde le profil **Origine**.

## Vérification sur processeur

Les tests simulent les entrées, la sauvegarde, le retour au lanceur, la bascule vers OpenGL et les 64 combinaisons des six interrupteurs. Sur une seconde simulée à 480 Hz par mode, ils comparent la position, les vitesses de rotation et le régime des moteurs à chaque pas avec les mêmes paramètres appliqués directement. Les aperçus du menu proviennent du rendu 2D sur processeur.

```sh
cmake --build build --parallel 4 --target ikaros_launch launch_menu_test menu_window_test launch_gl_test gpu_pilot_test
ctest --test-dir build --output-on-failure -R '^(launch_menu|menu_window|launch_gl|gpu_pilot)$'
build/menu_window_test .work/apercus-lanceur
```
