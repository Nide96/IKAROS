# Du Sentier à la rue de Dunkerque

[Relevé de départ](../v99/registre.csv) · [Générateur](../../tools/paris_nord100.py) · [Méthode de contrôle](../v99/README.md)

## Priorité aux obstacles en vol rasant

- **Rue Chaptal, rue Choron et rue Albert-Camus** · Les premières branches de neuf petits arbres coupaient la trajectoire à 1,80 m. La taille reprend le principe du [colonel Fabien](../v94/verdun.md). Garder la position, la hauteur du sommet, l’orientation et la teinte de chaque arbre, réduire sa couronne pour dégager 2,55 m sous les branches, prolonger le tronc jusqu’au sol et poser une grille. Les troncs restent solides. Le dégagement et les grilles sont des choix de conception.
- **Rue Scribe, rue de Dunkerque, rue du Grenier-Saint-Lazare et passage Brady** · Les fûts de quatre candélabres sont décalés latéralement de 1,25 à 1,56 m. Une console maintient la lanterne au point lumineux d’origine et conserve les ancrages des guirlandes. À Brady, le pied quitte la ligne de la traversée du boulevard de Strasbourg vers le sud. Les deux sens de l'ancien axe piéton 1194238626 ont été contrôlés avec le gabarit du drone. Le trafic reste dynamique.

Les positions de départ proviennent de la carte locale et de l’inventaire parisien [des supports d’éclairage](../../tools/paris_pack.py). Les positions d’arrivée sont interprétées à partir des axes de marche et des profils du jeu. Les axes et limites utilisent les données © contributeurs OpenStreetMap, ODbL 1.0. Aucun nouveau relevé photographique ni LiDAR sur cette passe.

## Résultats sur CPU

Sur une copie de la carte à 54 302 blocs intégrant uniquement les corrections nord, 8 blocs remplacés et 8 ajoutés. Les quatre groupes de triangles lumineux sont identiques octet pour octet. La régénération du calque isolé produit les mêmes octets. Les 51 466 stations incluent 430 mesures incomplètes du 10ᵉ, écartées comme au relevé initial. Aucun nouveau signal.

| Secteur | Avant | Après | Dont contacts après |
|---|---:|---:|---:|
| 2ᵉ | 4 | 4 | 0 |
| 3ᵉ | 7 | 6 | 1 |
| 9ᵉ | 16 | 5 | 4 |
| 10ᵉ | 16 | 13 | 9 |
| Total | 43 | 28 | 14 |

Sept axes ont été testés dans les deux sens à trois hauteurs avec la [sonde de gabarit](../v97/traverse.cpp). Sur chacun, les sept lignes latérales espacées de 10 cm autour de l’axe restent libres, de −30 à +30 cm et aux hauteurs nominale et décalées de ±35 cm. Les balayages sont statiques.

## Ce qui reste à relire

- **Neuf contacts** aux grilles et candélabres de Verdun, Boutron et Raoul-Follereau. Les [tests du mobilier](../../tests/verdun94.cpp) et les [parcours latéraux](../../tests/gares92.cpp) préservent les obstacles visibles et les voies de contournement.
- **Deux contacts** à Bellefond, où la sonde de terrain lit la rue basse sous le tablier. **Trois contacts** au passage E/9 et dans la ruelle de la Roche. L’ouverture des murs requiert des observations sur les accès réels.
- **Quatorze écarts de relief sans contact** à Sainte-Foy, au Maure, à Jouffroy, rue d’Alsace, rue Monseigneur-Rodhain et place Raoul-Follereau. Préserver les paliers, murs et marches en attendant le contrôle des niveaux.
