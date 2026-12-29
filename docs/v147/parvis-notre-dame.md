# Planéité du parvis de Notre-Dame

**Français** · [English](parvis-notre-dame.en.md) · [Guide de vol](README.md)

Le revêtement présentait des variations de hauteur perceptibles en vol bas. La correction conserve une pente de 1,315 % au centre, soit 13,15 mm par mètre en descendant vers les portes. Le sol rejoint progressivement les niveaux des rues voisines. Le rendu et les atterrissages utilisent les mêmes sommets corrigés.

## Mesures sur CPU

Chaque ligne compare les mêmes points au sol avant et après correction. Les trois grilles se recouvrent. Les résultats décrivent les écarts verticaux au plan de chaque zone et incluent ses éventuelles transitions latérales.

| Zone | Déport par rapport à la nef | Distance aux portails | Points | RMS avant | RMS après | Réduction |
|---|---:|---:|---:|---:|---:|---:|
| Centre du parvis | ±14 m | 6 à 25 m | 2 223 | 38,467 mm | 3,416 mm | 91,1 % |
| Devant les trois portes | ±18 m | 1 à 25 m | 3 577 | 57,549 mm | 11,327 mm | 80,3 % |
| Approche | ±18 m | 1 à 60 m | 8 687 | 86,110 mm | 15,609 mm | 81,9 % |

Le test échantillonne les deux axes tous les 50 cm, bornes comprises. La grille devant les trois portes comporte donc 73 colonnes et 49 rangées. Pour chaque position, un rayon vertical part de la cote 10,6 m et recherche un appui sur 5 m. Le test échoue si le sol manque dans l’une des deux versions.

Pour chaque grille et chaque version, le test ajuste par moindres carrés un plan de hauteur `h = a × x + b × d + c`, où `x` mesure le déport latéral et `d` la distance aux portails. L’écart quadratique moyen (RMS) vaut `1 000 × √(Σ(y − h)² / N)` en millimètres pour des hauteurs `y` exprimées en mètres. Cette mesure retire la pente d’ensemble. Elle ne donne aucune borne sur l’écart d’un point isolé.

## Continuité et contacts

Les neuf positions corrigées de la jonction des secteurs 2225 et 2289, à la coordonnée mondiale `z = 384 m`, coïncident exactement. Le test vérifie aussi que les changements de sommets se limitent aux hauteurs et aux normales du dallage dans le périmètre du parvis.

Sur chaque boucle piétonne, le test sonde le parcours tous les 5 cm et contrôle le dégagement du drone pour un atterrissage tous les quinze échantillons. Il mesure la différence de hauteur entre le parcours et le sol. Les articulations et l’animation des chaussures restent à examiner à l’écran.

| Premier point du parcours | Appuis valides | Atterrissages dégagés | Écart maximal |
|---|---:|---:|---:|
| 114 | 2 442 / 2 442 | 162 / 162 | 8,621 mm |
| 126 | 2 438 / 2 438 | 162 / 162 | 4,856 mm |

## Reproduire le contrôle

Depuis la racine du dépôt, avec les ressources de Paris installées et le répertoire de compilation configuré, exécuter les deux commandes suivantes.

```sh
cmake --build build --target parvis_notre_dame_test
ctest --test-dir build -R '^parvis_notre_dame$' -V
```

[Le test](../../tests/parvis_notre_dame.cpp) relit les deux blocs d’origine dans les archives livrées avec Paris. Il contrôle leurs empreintes CRC32 puis réapplique la correction antérieure du Petit-Pont. Cette référence est comparée aux contacts réellement chargés par le moteur CPU. Aucun fichier temporaire ni ancien exécutable n’est nécessaire. Le test ne mesure ni les performances GPU ni les effets des matériaux sur la perception du relief.
