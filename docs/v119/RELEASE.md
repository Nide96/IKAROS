# IKAROS · v0.50.0

[Français](#français) · [English](#english) · Linux x86-64 · [GitHub Releases](https://github.com/Nide96/IKAROS/releases)

## Français

**Retrouve Paris à partir d’une photo.** Depuis l’accueil, appuie sur **D** et choisis le passage du Grand-Cerf dans **Paris Mystère**. En mode Touriste, suis le guidage jusqu’à la zone. Vise le passage, puis appuie sur **Entrée**, **F12** ou **Croix / A** lorsque le viseur indique « Photo prête ». Reviens en mode Photographe pour tenter le même trajet avec le cliché comme seul indice.

### Depuis la version stable 0.40.0

- **Passeport du pilote** · Appuie sur **K**, **Triangle** ou **Y** pour consulter tes records, ton album et tes découvertes sur la carte. Six grades récompensent les 71 défis. Le grade ne verrouille aucune activité.
- **Défis photo** · 50 lieux à retrouver dans Paris Mystère, trois niveaux d’aide et une mission de cadrage de la tour Eiffel à l’heure bleue. Dans Paris Mystère, le GPS et le Sport restent au choix du pilote. Le jeu évalue le cadrage et la stabilité séparément des indices utilisés.
- **19 chronos à Paris et Perth** · Trois nouveaux circuits en Sport FPV relient les passages couverts et les Halles. Essaie Les Trois Verrières, Le Ventre de Paris ou Les Secrets du Sentier. Entraîne-toi sur un secteur sans toucher à ton record.
- **Saint-Lazare** · Suis la cabine arrière d’un train pendant les 25 premières secondes de son départ. Tiens la distance et garde un mouvement fluide.
- **Vol libre à Paris** · Cherche une voie et place ton départ entre 2 et 30 m au-dessus du sol. En vol, ouvre la carte avec **M**, change de destination avec **N** et gère tes favoris avec **F2**. L’index hors ligne couvre 4 593 voies et 46 repères.
- **The First Flight** · Le film de 78 secondes accompagne les compilations longues depuis les sources. Si le menu s’ouvre directement, appuie sur **F7** ou **L1 / LB** depuis l’accueil pour le voir en entier.

### Passer à la 0.50

Garde le même format de paquet pour retrouver tes données. Le jeu lit les anciens records et fantômes du pont d’Iéna dans le nouveau repère du pont, sans réécrire les fichiers d’origine. Les albums, grades et favoris de la préversion sont conservés.

- **OpenGL** donne accès aux 19 chronos. Quand les 19 sont réussis, le passeport propose un record à battre. Les 52 autres défis demandent Vulkan.
- **En cas d’échec** d’une mission Vulkan, reviens au plan avec **P**, prépare un vol libre avec **V** ou un chrono avec **C**. Le jeu conserve ton choix de moteur.
- **Après une reconnexion**, centre les deux sticks et relâche les gâchettes avant de reprendre avec Options ou Menu. Les commandes de vol restent verrouillées jusqu’au retour au neutre.

### Installation et compatibilité

Les [instructions Linux](../../README.md#jouer-sans-compiler) couvrent l’AppImage et le Flatpak. **Vulkan est nécessaire pour les missions photo, le suivi du train et le départ depuis une rue.** Le profil Steam Deck privilégie OpenGL. Les deux formats conservent leurs données dans des dossiers distincts. La recherche d’une rue ne tient pas compte des numéros d’immeuble.

Pour signaler un problème, [ouvre un ticket](https://github.com/Nide96/IKAROS/issues) avec le format installé, la distribution Linux, le GPU, le moteur graphique et les étapes pour reproduire le problème. Précise le lieu et la mission si le défaut apparaît en vol.

## English

**Find Paris from a photograph.** Press **D** on the home screen and choose Passage du Grand-Cerf in **Paris Mystery**. In Tourist mode, follow the guide into the photo area. Aim at the passage, then press **Enter**, **F12** or **Cross / A** when the reticle reads “Ready to shoot”. Try again in Photographer mode with only the picture to guide you.

### Since stable 0.40.0

- **Pilot passport** · Press **K**, **Triangle** or **Y** to view your records, photo album and discovery map. Earn six ranks across 71 challenges. Rank never locks an activity.
- **Photo challenges** · Discover 50 locations in Paris Mystery with three guidance levels, then frame the Eiffel Tower at blue hour. Switch between GPS and Sport at will in Paris Mystery. Framing and stability are scored independently of hints.
- **19 time trials in Paris and Perth** · Fly three new Sport FPV circuits through the covered passages and Les Halles. Try Three Glass Roofs, The Belly of Paris or Secrets of the Sentier. Practice a single sector without affecting your record.
- **Saint-Lazare** · Follow the rear cab of a departing train for 25 seconds. Keep a steady distance and a smooth flight path.
- **Paris free flight** · Search for a street and place your starting point 2 to 30 m above the ground. In flight, press **M** for the map, **N** to change destination and **F2** to manage favorites. The offline index covers 4,593 streets and 46 landmarks.
- **The First Flight** · A 78-second film plays during long source builds. If the menu opens immediately, press **F7** or **L1 / LB** on the home screen for the full film.

### Upgrading to 0.50

Keep the same package format to use your current profile. The game reads older Pont d’Iéna records and ghosts in the updated bridge coordinates without rewriting the original files. Albums, ranks and favorites carry over from the release candidate.

- **OpenGL** supports all 19 time trials. After the last one, the passport suggests a personal best to beat. The remaining 52 challenges require Vulkan.
- **If a Vulkan mission fails to start**, press **P** to review your plan, **V** to set up a free flight or **C** for a time trial. Your preferred renderer stays selected for subsequent flights.
- **After reconnecting**, center both sticks and release the triggers before resuming with Options or Menu. Flight inputs stay locked until the controls return to neutral.

### Installation and compatibility

Follow the [Linux instructions](../../README.en.md#play-without-compiling) for AppImage or Flatpak. **Photo missions, train tracking and street takeoffs require Vulkan.** The Steam Deck profile defaults to OpenGL. AppImage and Flatpak store user data in separate directories. Street search does not resolve building numbers.

To report a problem, [open an issue](https://github.com/Nide96/IKAROS/issues) with your package type, Linux distribution, GPU, renderer and steps to reproduce it. Include the location and mission for in-flight issues.
