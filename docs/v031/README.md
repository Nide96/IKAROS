# IKAROS 0.3.1 • Escales à Perth

Depuis le ponton, vole vers la pelouse à droite du pont. En mode GPS, relâche le stick droit pour stabiliser le drone. Passe en vue verticale avec **L1 + Triangle** ou **V**. À l’indication **APPUI STABLE**, garde le stick gauche centré et descends avec **L2** ou **Maj gauche + Ctrl**. Après le posé, relâche la commande puis redécolle avec le stick gauche ou **Espace**.

![Le drone sur la pelouse au pied du pont](perth-parc.png)

## Lire l’approche

Le bandeau inférieur affiche la distance sous les patins, jusqu’à 8 m en poursuite et en FPV et jusqu’à 40 m en vue verticale. Le repère orange donne le cap. Le cercle turquoise signale un appui compatible avec la position et la vitesse actuelles. Si le drone dérive, le verdict peut changer avant le contact. Le champ **ALT. SWAN** garde la rivière comme référence.

![En vue verticale, il reste 1,21 m sous les patins au-dessus du toit](perth-verticale.png)

## Le contact

Le moteur interroge les triangles de collision de la scène à 480 Hz. Les terrasses, sols et dalles orientés vers le haut sont candidats. Le calcul contrôle l’appui des quatre patins avec une tolérance de 8 mm et vérifie le dégagement du châssis et des hélices. L’effet de sol tient compte de la hauteur locale.

| Critère pour une escale hors ponton | Limite de simulation |
|---|---|
| Pente du support | 10° |
| Vitesse descendante, verticale et selon la normale | 1,65 m/s |
| Vitesse horizontale | 2,25 m/s |
| Inclinaison du drone par rapport au support | 15° |
| Vitesse angulaire | 2,5 rad/s |

Ces seuils sont des choix de simulation. Le contact accepté aligne le drone sur la surface et arrête les moteurs. Le temps de vol, la charge et la position restent constants jusqu’au redécollage. Le modèle simplifie l’enveloppe du drone et ne simule ni la compression des patins ni la glissade sur une pente. Les éléments décoratifs suivent la précision des collisions de la carte. Les brins d’herbe du profil Élevé sont visuels. L’eau reste un cas d’immersion.

Une escale conserve le huit en cours. Seul le retour au H après les 37 balises valide le parcours. La Blackbox ajoute les champs `urban_stops` et `resting_site` au résumé JSON. Le CSV reste compatible avec les vols précédents.

![Moteurs arrêtés sur une terrasse à 188 m au-dessus de la Swan](perth-toit.png)

## Validation du 17 décembre 2026

Le [test de vol](../../tests/landing.cpp) suit un trajet continu en GPS avec vent simulé. Il envoie les quatre voies de commande depuis le départ normal. Le drone se pose, attend et repart sans changement direct de position. Il s’agit d’un test automatisé, distinct du huit de démonstration.

| Étape | Distance cumulée | Vitesse verticale au contact | Batterie simulée |
|---|---:|---:|---:|
| Pelouse près du pont | 135,15 m | 0,528 m/s | 94,88 % |
| Toit à 188 m | 474,42 m | 0,531 m/s | 81,59 % |
| Retour au ponton | 792,85 m | 0,534 m/s | 67,98 % |

Des approches séparées commencent à 2 m du support. Elles couvrent trois toits, la pelouse, un quai et une pente de 6,68°. Les tests incluent aussi les chocs rapides, les rebords, la pente excessive, la face inférieure d’un toit, le survol de l’eau, les arrêts prolongés et la relecture. Une manette SDL virtuelle teste L1 + Triangle, le retour en FPV, L2 et le redécollage.

Depuis la racine du dépôt, ces commandes reproduisent les contrôles ordinaires et la galerie.

```bash
./verifier.sh
ctest --test-dir build -V -R '^landing$'
LIBGL_ALWAYS_SOFTWARE=true ./jouer.sh --perth-gallery 1920
```

- [verification.txt](verification.txt) contient les huit suites, le contrôle de fenêtre SDL hors écran et les galeries.
- [poses.txt](poses.txt) détaille les étapes du trajet, les approches et la manette virtuelle.
- [asan-ubsan.txt](asan-ubsan.txt) couvre les suites Perth et atterrissage avec AddressSanitizer et UndefinedBehaviorSanitizer. La détection des fuites était désactivée.
- [galerie-1920.txt](galerie-1920.txt) consigne les quatorze vues de Perth. Les captures de cette page proviennent des approches séparées, calculées par IKAROS hors écran en 1 920 × 1 200 sous Mesa llvmpipe.

La DualSense physique et les performances de cette version sur Radeon 780M restent à vérifier sur la machine de jeu. Les [mesures de la version précédente](../v03/README.md) concernent le parcours graphique de cette version.

Données © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright). Scène issue de Perth Synthetic Reality. La base adaptée est sous ODbL 1.0. Voir [NOTICE.txt](../../assets/perth/NOTICE.txt) et [CREDITS.md](../../assets/perth/CREDITS.md).
