# Brancher une radio de simulateur à IKAROS

[English](README.en.md) · [Guide du jeu](../../README.md#commandes)

**Radio DJI RC-N ou FPV ?** [Vérifie le modèle et la connexion USB](../after-050/README.md#piloter-avec-une-radio-dji-sous-linux) avant l’étalonnage. La liaison série des RC-N se lance sur demande. Linux doit présenter les FPV 2 et 3 comme joysticks.

Dans le lanceur, **Radio** règle les manches. **Vol** choisit le mode de pilotage et la caméra. Tu peux donc voler en GPS avec la caméra FPV, passer en Sport, puis en Acro sans changer la disposition de ta radio.

![Exemple du lanceur avec une radio SDL virtuelle à huit axes, en mode 3](radio-profile-fr.png)

## Premier réglage

1. En USB, utilise un câble de données et choisis **Joystick** ou **Simulateur** sur la radio. En Bluetooth, associe-la d’abord dans les réglages du PC. Avec un récepteur USB, associe la radio au récepteur.
2. Ouvre **Radio**. Sur **Périphérique**, quitte **Auto · Manettes** avec les flèches et sélectionne ta radio par son nom. Choisis la disposition de tes manches dans le tableau ci-dessous.
3. Choisis **Retour au centre** pour un manche de gaz à ressort, **Repos en bas** pour un manche qui garde sa position. Commence avec la zone morte proposée. Augmente-la légèrement si le drone dérive alors que les autres axes sont centrés.
4. Choisis **Étalonner les manches**. Valide la position de repos, puis les huit butées indiquées. Déplace un seul axe à la fois et garde les autres au repos. Maintiens chaque position et appuie sur **Entrée** ou clique sur **Valider la position**. Laisse les interrupteurs et les molettes en place.
5. Contrôle les deux points. Ils doivent suivre tes gestes. **−A2** indique que le jeu a corrigé le sens de la deuxième voie. **−100 %** en bas représente la position physique du manche, avant les courbes de vol. Sélectionne **Enregistrer** avant de quitter l’onglet.
6. Dans **Vol**, choisis ton départ, ton mode de vol et la caméra. Au démarrage, suis la consigne de repos. Si le jeu attend une première lecture, bouge les deux manches sur leurs deux axes puis remets-les au repos.

[Voir une étape de l’assistant](radio-wizard-fr.png) · Captures du lanceur avec une radio virtuelle.

## Connexion et interrupteurs

Sous le nom de la radio, vérifie la liaison, le nombre d’axes et le nombre de boutons. **USB** décrit la connexion visible du côté du PC. Un récepteur branché en USB peut donc aussi afficher **USB**. Le jeu indique **Bluetooth** quand il identifie ce bus et **Sans fil · USB** quand SDL signale une liaison sans fil sur USB. Si le [type fourni par SDL](https://wiki.libsdl.org/SDL3/SDL_JoystickConnectionState) est moins précis, le menu indique **Filaire**, **Sans fil** ou **Indéterminée**. **Virtuelle** identifie un périphérique simulé par SDL.

Après l’étalonnage, ouvre **Radio → Interrupteurs**. Il faut au moins un bouton ou un axe supplémentaire. Choisis une ligne et actionne le bouton ou bascule l’interrupteur vers la position que tu veux utiliser. Le panneau de droite permet de tester les entrées sans effet sur le vol. Vérifie les états **Repos** et **Actif**, puis clique sur **Enregistrer**.

![Les trois commandes du simulateur affectées à deux boutons et à un axe auxiliaire](radio-switches-fr.png)

| Action | Effet |
|---|---|
| Armer / désarmer | Après affectation, le décollage exige une activation au sol, manches au repos. Baisse les gaz si tu as choisi **Repos en bas**. Une nouvelle activation désarme au sol. En vol, le jeu ignore cette commande. |
| Mode suivant | Comme **F**, passe au mode suivant parmi GPS, Altitude, Angle, Acro et Sport. Les exercices et défis gardent leurs restrictions. |
| Réinitialiser le vol | Comme **R**, recommence au départ. Pour redécoller du sol, réarme si tu as affecté la commande. |

Une position maintenue compte pour une seule activation. Avec un interrupteur à deux positions, ramène-le au repos puis rebascule-le pour donner l’ordre suivant. Un interrupteur déjà activé au branchement ou pendant la pause ne déclenche rien à la reprise. Un atterrissage désarme le drone.

Chaque entrée est réservée à une seule action. Les quatre axes de pilotage restent protégés. **Échap** annule l’écoute. **Effacer** ou **Suppr**, puis **Enregistrer**, libère une entrée. Sans affectation d’armement, le décollage fonctionne comme auparavant, y compris avec un ancien profil.

## Disposition des deux manches

Les quatre [dispositions usuelles de radiocommande](https://www.rc-airplane-world.com/rc-transmitter-modes) fonctionnent en GPS, Altitude, Angle, Acro et Sport. Les exemples du guide principal utilisent le Mode 2.

| Disposition | Gauche ↔ | Gauche ↕ | Droit ↔ | Droit ↕ |
|---|---|---|---|---|
| Mode 1 | Lacet | Tangage | Roulis | Gaz |
| Mode 2 | Lacet | Gaz | Roulis | Tangage |
| Mode 3 | Roulis | Tangage | Lacet | Gaz |
| Mode 4 | Roulis | Gaz | Lacet | Tangage |

Avec des gaz sans ressort, changer le côté des gaz impose un nouvel étalonnage. **Repos en bas** règle la position de sécurité au départ et à la reprise. Le choix de la poussée centrée ou brute reste dans les [réglages des gaz](../../README.md#régler-les-gaz-en-angle-et-en-acro). Pour simuler une radio FPV à gaz directs, choisis aussi **Bruts** dans le profil Acro si c’est le comportement voulu.

## Retrouver ses réglages

- **Auto · Manettes** conserve le fonctionnement précédent. Pour y revenir, sélectionne cette option et enregistre. Les profils individuels restent disponibles.
- **Échap** annule l’étalonnage en cours. Hors assistant, **Annuler les changements** recharge le choix enregistré. Changer d’onglet abandonne les réglages non enregistrés.
- **Commandes → Calibration et profil Acro**, puis **Tab**, reste le chemin pour régler les vitesses de rotation, les courbes, les inversions volontaires et la caméra. **Physique FPV** conserve les profils Origine, École, Freestyle, Racing et Expert.
- Une déconnexion en vol manuel met le jeu en pause. Rebranche la même radio, reprends le vol et remets les manches au repos. Le clavier reste accessible. Le jeu ne choisit pas silencieusement une autre manette.

## Compatibilité et limites

IKAROS liste les périphériques que SDL3 peut ouvrir avec au moins quatre axes. Il faut quatre voies analogiques indépendantes sur un même périphérique. Une radio USB peut fonctionner même si SDL ne connaît pas son modèle de manette. Les voies peuvent être permutées, inversées ou avoir des courses différentes. Avec une radio générique, utilise le clavier pour les commandes annexes. Une liaison série seule, deux joysticks séparés ou une sortie réservée à un logiciel propriétaire ne fournissent pas directement ces quatre axes.

Le lanceur garde la sélection dans `local/rc-selected.cfg` et chaque étalonnage dans `local/rc-<identifiant>.cfg`. Il vérifie l’identité SDL et le nombre d’axes. Si deux radios sont indiscernables, débranche celle que tu n’utilises pas. Après une modification de l’ordre des voies sur l’émetteur, recommence l’étalonnage.

Les deux moteurs utilisent la même conversion des voies avant les courbes et la physique existantes. Les tests sur CPU couvrent [l’assistant](../../tests/rc_menu.cpp), [la sélection et la reconnexion](../../tests/rc_profile.cpp), [les liaisons, les dispositions et les profils FPV](../../tests/rc_layout.cpp), [les interrupteurs](../../tests/rc_switches.cpp) et [la reprise dans les deux moteurs](../../tests/rc_flight.cpp). Ils utilisent des périphériques virtuels. La validation matérielle en USB et Bluetooth reste à faire.
