# Immersion et rives • 17 décembre 2026

## Contrôle visuel

Les 35 images de la galerie proviennent du jeu, via OpenGL et Mesa llvmpipe hors écran. Les vues 28 à 35 couvrent le contact d’un quad en Acro, le passage de la caméra dans l’eau, la vue embarquée immergée, la gerbe extérieure, les ondes, la coupure de la liaison, le bilan et la relecture. Le scénario de test part de 4,7 m d’altitude avec un déplacement de 6 m/s en X et de -8 m/s en Z. À l’impact, les mesures sont de 7,77 m/s en descente et de 7,31 m/s dans le plan horizontal. Le mode FPV utilise un effet de lentille et de perte de signal. Le lac n’est pas un environnement sous-marin explorable.

Pour comparer les rives sur deux galeries de même résolution, le script suivant intègre les PNG de la station, du premier anneau, du paysage et de l’approche sans modifier les images. Les rendus de référence précèdent le changement du profil Élevé. Dans la copie de développement, ce sont les dossiers `.work/lake/hd-before/captures` et `.work/lake/hd/captures`.

```bash
python3 tools/comparer.py --rives chemin-avant/captures chemin-apres/captures captures/IKAROS-Rives.html
```

La vérification du curseur et des boutons utilise Node et des éléments d’interface simulés. Les images du jeu ont été contrôlées directement. Le journal de vol personnel reste dans le dossier du pilote. Il est absent du dépôt et du paquet.

## Mesure logicielle

Chaque variante a parcouru une fois le trajet de démonstration complet sur le CPU avec SDL hors écran. Les trois mesures ont été effectuées successivement. Résolution de fenêtre 1 024 × 768 et rendu interne 870 × 652, échelle 85 %. Les deux premières secondes sont exclues. Les fichiers texte et CSV contiennent respectivement les statistiques et les temps de trame bruts. Le trajet se termine sur le ponton. Il ne mesure pas le coût de la gerbe.

Aucun de ces chiffres ne caractérise la Radeon 780M. La cible de 60 images/s demande un temps par image de 16,67 ms. Sur le ThinkPad, comparer les profils avec le même parcours et surveiller les centiles de durée en plus de la moyenne. Lancer les deux commandes dans la copie de jeu, sans presser Croix ni Entrée pendant les mesures.

```bash
./jouer.sh --benchmark 1 85
./jouer.sh --benchmark 2 85
```

| Variante sur llvmpipe | Images | FPS moyens | 1 % bas en FPS | p95 en ms | p99 en ms |
|---|---:|---:|---:|---:|---:|
| 0.2.1 Équilibré | 393 | 15,009 | 12,384 | 72,034 | 75,686 |
| 0.2.2 Équilibré | 393 | 14,968 | 12,886 | 71,823 | 74,800 |
| 0.2.2 Élevé | 355 | 13,516 | 11,083 | 84,688 | 87,598 |

Les essais ont précédé la correction de l’arrondi du pourcentage en ligne de commande. Cette correction conserve 870 × 652 dans ce contexte et assure 1 632 × 1 020 à 85 % de 1 920 × 1 200. Pour vérifier ce dernier cas, la suite `alpine` teste directement les dimensions. Une passe par profil ne permet pas de trancher sur des écarts de quelques dixièmes de pour cent.
