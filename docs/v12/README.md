# IKAROS 0.11.1 · Front de Seine et vol libre

[Comparer les deux versions](comparatif.html) · [Données et crédits](../../assets/paris/NOTICE.txt) · [Commandes](../../README.md#mode-sport)

## Retrouver Beaugrenelle

Depuis le dépôt, lancer `./jouer.sh --paris 2 100 5` pour partir de l’île aux Cygnes. Le pont de Grenelle débouche sur la rue Linois. La tour rouge est l’ancien hôtel Nikko, devenu Novotel Paris Centre Tour Eiffel.

Les deux premiers points de contrôle reprennent la position et l’orientation du drone à 102,24 s puis à 134,20 s d’un vol FPV enregistré en Sport. Le comparatif présente d’abord la vue générale du pont. La caméra, le temps simulé et la lumière sont identiques dans les deux versions. Le cadrage 16:9 diffère légèrement de celui de l’écran 16:10 du pilote.

## Pourquoi les tours semblaient transparentes

L’ancien matériau des tours appliquait un reflet du ciel sur tout le mur. Le même matériau désactivait les meneaux et l’éclairage des pièces. La carte 0.11.1 conserve la largeur des travées et le nombre de niveaux dans les coordonnées de texture. Le moteur limite le reflet aux vitrages et filtre les détails plus petits qu’un pixel.

Dans le 15ᵉ, les identifiants BD TOPO permettent de distinguer les tours, les terrasses et les deux îlots du centre commercial. Les 16 grandes tours du secteur contrôlées dans le modèle numérique de hauteur ont été conservées. Pour le toit des tours, le calcul additionne le terrain et la hauteur au même point avant de retenir le 90ᵉ centile à l’intérieur de l’emprise. Cette méthode évite de compter deux fois la dalle. Le toit du Novotel passe ainsi d’environ 106 à 100 m au-dessus de la Seine.

Les panneaux rouges aux fenêtres arrondies du Novotel reprennent la description du [PLU de Paris, annexe X, p. 339](https://regles-urbanisme.paris.fr/plu-bioclimatique/servlet/plugins/document/resource?id=190&id_attribute=93&working_content=true#page=340). Les trames du béton, du métal et du verre sont procédurales. Les retraits de la tour Totem sont suggérés sur les faces de l’emprise simplifiée. Les verrières ovales et les jardins de toiture s’appuient sur l’orthophoto IGN et les vues du [centre Beaugrenelle](https://v-p.com/projet/centre-commercial-beaugrenelle/). La passerelle de la rue Linois reprend [la portée de 31 m](https://www.gig.at/en/project/beaugrenelle/) avec une altitude estimée. Le vol sous la passerelle et le contact avec la galerie sont contrôlés séparément. Les 72 projections photographiques existantes restent celles du secteur Rivoli et Louvre.

## Pilotage

Le vol libre des trois cartes utilise une alimentation constante. On peut longer la limite et revenir sur la carte sans arrêter les moteurs. Les exercices et le premier parcours gardent la décharge simulée. La Blackbox conserve les mesures de consommation à titre indicatif et identifie les nouveaux vols par le champ JSON `unlimited`. En son absence, elle relit les anciens enregistrements avec leur batterie.

| Essai à 480 Hz | Résultat |
| --- | --- |
| Montée verticale, quatre châssis, air calme | +12,02 m/s environ à 5 s |
| Descente verticale dans les mêmes conditions | −8,04 à −8,06 m/s à 5 s |
| Descente de précision avec L2 | −0,86 m/s environ |
| Traversée de Paris à 500 m, stick latéral maintenu | 6,8 km, freinage au bord, déplacement tangent et retour |
| Vol circulaire de 30 min dans le Val d’Or à 280 m | 37,6 km sans coupure, relecture des 20 dernières minutes |
| Reprise de quatre états enregistrés au seuil de 1 350 mAh | Retour au stationnaire sur les quatre essais, commandes centrées pendant 15 s |

Le relâchement des commandes demande une distance de freinage. En air calme, prévoir environ 5 m après une montée verticale à pleine vitesse et 3 m après une descente. En virage ascendant rapide, le drone peut encore prendre environ 8 m. Pour viser une plateforme, maintenir L2, stick gauche centré. La vérification utilise le moteur physique, une manette SDL virtuelle et Mesa llvmpipe pour les captures. Elle ne donne aucune mesure de performances sur la Radeon.

## Reproduire les essais

Les 13 tests CTest passent sur la carte installée. Les vérifications parisiennes couvrent les 19 départs, trois parcours à Iéna, les collisions de la rue Linois et la lecture des 48 712 blocs. La simulation de 30 minutes et la reprise de quatre situations issues de la Blackbox sont des essais complémentaires.

Les tests s’exécutent depuis la racine du dépôt. Le dernier argument du programme de capture sélectionne le profil graphique. Les fichiers de contrôle sont isolés du dossier de vol du pilote.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4 --target all paris_visual
ctest --test-dir build --output-on-failure
sha256sum -c docs/v12/SHA256SUMS
mkdir -p .work/grenelle
ln -sfn "$PWD/assets" .work/grenelle/assets
cp flight.cfg .work/grenelle/
(cd .work/grenelle && EGL_PLATFORM=surfaceless ../../build/paris_visual grenelle 1280 2)
```

La commande de préparation des données reste celle du [guide des façades](../v10/README.md). Le script `tools/paris_pack.py` importe `tools/paris_grenelle.py` et `tools/paris_linois.py`. Le jeu charge directement ses archives locales.
