# IKAROS 0.4.0 • Explorer Perth

Depuis la racine du jeu, lance `./jouer.sh --perth`. Avant de décoller, **N** au clavier ou **L1 + flèche droite** sur la manette passe au départ suivant. Le sixième ramène au premier à la pression suivante. **R** ou **Carré** réinitialise le vol au ponton. **Entrée** ou **Croix** lance la démonstration du huit depuis le ponton.

![La ville depuis le toit de Terrasse Est](perth-site-2.png)

## Six départs dans un disque de 6 km de rayon

| N° | Départ | Distance au centre du parcours | Altitude initiale au-dessus de la Swan |
|---|---|---:|---:|
| 01 | Elizabeth Quay | 41 m | 1,3 m |
| 02 | Parc Ouest | 2 084 m | 50,8 m |
| 03 | Terrasse Est | 1 952 m | 48,8 m |
| 04 | Rive Sud | 3 401 m | 17,8 m |
| 05 | Toit Nord | 4 813 m | 40,6 m |
| 06 | Horizon Est | 5 240 m | 24,9 m |

Les cinq noms ajoutés désignent des points de jeu. Le drone y est orienté vers le centre. La batterie et les paramètres de vol restent identiques. Une traversée de 12 km peut épuiser la batterie. Garde une marge pour le retour ou choisis un départ proche de la zone à explorer.

Le plafond de 1 500 m se mesure au-dessus de la Swan. Le vol s’arrête au dépassement du rayon ou du plafond. Les 113,1 km² comprennent la rivière. Les bâtiments proviennent du modèle géographique existant. Les quartiers extérieurs ont moins de détails, notamment au niveau des rues. Le circuit des 37 balises reste au pont.

![Survol à l’est de Perth](perth-est.png)

## Ce que le moteur charge

- Le centre reste en mémoire avec 2 327 776 triangles et 22 593 cellules. Un index de collision couvre toute cette géométrie.
- L’archive IKS1 contient 8 564 blocs comprimés séparément. Le moteur lit la table des emprises et se déplace directement vers les blocs utiles. La grille mesure 384 m pour le relief et les bâtiments, 192 m pour les objets de rue et 128 m pour les arbres. Les 102 879 arbres extérieurs utilisent trois modèles simplifiés. Le relief régional utilise une texture de 4 096 pixels de côté.
- Pour chaque déplacement de plus de 32 m de la caméra, le moteur actualise la liste des blocs visibles à terme. Il anticipe de 130 m et conserve 160 m de marge avant libération. En vol continu, il charge au maximum trois blocs par image. Un changement de départ ou de profil charge les blocs nécessaires immédiatement. Les lectures et la décompression sont synchrones et peuvent occasionner des pauses.
- Le calcul des collisions charge ses propres blocs autour du drone en fonction de leurs emprises réelles. Il reste actif indépendamment des réglages graphiques et du champ de la caméra. Le moteur conserve la carte d’ombres précédente jusqu’à la fin du calcul suivant.
- 542 voitures suivent des boucles rectilignes sur des portions de route identifiées dans la scène d’origine. Elles utilisent le temps de vol, y compris en relecture. Le contact avec une voiture en mouvement repose sur une boîte orientée. Les voitures réapparaissent au début du tronçon et le trafic se fige pendant une escale. Les autres véhicules et les bateaux restent fixes. La circulation aux intersections et les feux ne sont pas simulés.

## Vérification

```bash
./verifier.sh
ctest --test-dir build -V -R '^(landing|metro)$'
sha256sum -c docs/v04/SHA256SUMS
```

Le test metro décompresse chaque bloc et vérifie que les sommets restent dans ses bornes. Il sonde les quatre axes à 310 m, le plafond et les limites, puis exerce les six décollages et retours au sol en GPS. Il teste aussi des toits à plus de 5,7 km, le dégagement sous les voitures par pas d’un mètre et un impact. Ces sondages ne couvrent pas chaque trajectoire possible. Le test landing contrôle le raccourci de sélection avec une manette SDL virtuelle.

Les [contrôles mémoire](metro-sanitizers.txt) couvrent le test metro avec AddressSanitizer et UndefinedBehaviorSanitizer, détection des fuites désactivée. Les images de ce dossier sont des captures du jeu sous Mesa llvmpipe. Les performances sur Radeon 780M et la DualSense physique restent à vérifier.

Pour mesurer le chargement en mouvement en plein écran sur la machine de jeu, lance `./jouer.sh --benchmark-metro 2 100` puis `python3 -B tools/analyse_perth.py`. Le parcours de 30 secondes déplace la caméra à 150 m/s de 900 à 5 400 m à l’est du centre, avec un décalage de 350 m vers le nord. Cette vitesse accélère les changements de secteur. Vérifie le pilote et la résolution du rapport avant de comparer les temps de trame.

Pour reconstruire les quatre fichiers ensemble, exécute `python3 -B tools/perth_fetch.py` puis `python3 -B tools/perth_pack.py` depuis la racine. Le jeu fonctionne hors connexion. Les mesures de la 0.3.0 concernent uniquement le parcours historique.

Données © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). Scène issue de Perth Synthetic Reality 1.0.0. Base adaptée sous ODbL 1.0. Voir [NOTICE.txt](../../assets/perth/NOTICE.txt) et [CREDITS.md](../../assets/perth/CREDITS.md).
