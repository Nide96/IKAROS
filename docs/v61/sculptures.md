# Sculptures de Paris · IKAROS 0.22.0-dev

En vol libre, choisis **Paris → 26 · Fontaine Saint-Michel**, **23 · Sainte-Chapelle** ou **24 · République**. Pour suivre les trois sites en un seul vol, lance `./jouer.sh --vulkan --visite-monuments`. [Repères de vol et galerie](../media/paris-022/README.md)

![Même angle et même lumière avant et après le travail des sculptures. Captures du jeu sur Radeon 780M.](sculptures.webp)

## What changed

The underlying elevations, street levels and building axes use the saved [Cité](../v60/cite.md) and [Rives](rives.md) survey controls. The figures are original models built by comparing photographs taken from several angles. Faces, inscriptions, the backs of some figures and hidden folds are interpretations. The point clouds constrain the monuments' scale and placement. They do not resolve fingers or inscriptions.

- **Fontaine Saint-Michel.** The sword hand now passes behind the head. The fallen figure turns back towards the angel. Wing ribs, the two water-spouting chimeras, the four Virtues with their attributes and the figures flanking the shield have separate silhouettes. The [City of Paris restoration account](https://www.paris.fr/pages/la-fontaine-saint-michel-comme-neuve-36203) documents the return of the Virtues.
- **Sainte-Chapelle.** A crowned Virgin and Child at the lower entrance and a Christ holding a book above it distinguish the [two portals](https://www.sainte-chapelle.fr/decouvrir/les-decors-sculptes-de-la-sainte-chapelle). Their tympana show the Coronation and the Last Judgement. Look above the rose for two kneeling angels. On the eastern side, the [archangel's cross reaches the dragon](https://www.citedelarchitecture.fr/fr/oeuvre/archange-du-pignon-est-de-la-fleche-de-la-sainte-chapelle-paris-0).
- **Place de la République.** The lion and ballot box face the square. Look for Liberty's torch, Equality's level and the book shared by the children beside Fraternity. Above them, Marianne holds an olive branch and a tablet. [City history and photographs](https://www.paris.fr/pages/1-lieu-3-histoires-la-place-de-la-republique-33595).

## Reference photographs

These links open the photographers' pages. The comparison above and the [flight gallery](../media/paris-022/README.en.md) show game renders. No reference photograph is bundled with these figures.

| Site | Photograph | Credit |
| --- | --- | --- |
| République | [Marianne](https://commons.wikimedia.org/wiki/File:Statue_R%C3%A9publique_Monument_R%C3%A9publique_Paris_1.jpg) | Chabe01 |
| République | [Le rameau d’olivier](https://commons.wikimedia.org/wiki/File:Statue_R%C3%A9publique_Monument_R%C3%A9publique_Paris_3.jpg) | Chabe01 |
| République | [La tablette des droits](https://commons.wikimedia.org/wiki/File:Statue_R%C3%A9publique_Monument_R%C3%A9publique_Paris_9.jpg) | Chabe01 |
| République | [La Liberté](https://commons.wikimedia.org/wiki/File:Place_de_la_R%C3%A9publique_-_Libert%C3%A9.jpg) | Coyau |
| République | [L’Égalité](https://commons.wikimedia.org/wiki/File:Place_de_la_R%C3%A9publique_-_%C3%89galit%C3%A9.jpg) | Coyau |
| République | [La Fraternité](https://commons.wikimedia.org/wiki/File:Statue_of_Fraternity_%28Monument_to_the_Republic%29_2010-03-23_02.jpg) | Teofilo |
| République | [Le lion et l’urne](https://commons.wikimedia.org/wiki/File:Statue_Lion_Monument_R%C3%A9publique_Paris_1.jpg) | Chabe01 |
| République | [La place de la République](https://commons.wikimedia.org/wiki/File:Statue_R%C3%A9publique_Monument_R%C3%A9publique_Paris_7.jpg) | Chabe01 |
| Saint-Michel | [Le démon renversé](https://commons.wikimedia.org/wiki/File:Saint_Michel_terrassant_le_d%C3%A9mon_place_St-Michel_1er_mars_2022.jpg) | VVVCFFrance |
| Saint-Michel | [Les deux chimères](https://commons.wikimedia.org/wiki/File:Fontaine_Saint-Michel_%28Paris%29,_chim%C3%A8re_ail%C3%A9e,_Henri-Alfred_Jacquemart_01.jpg) | Coyau |
| Saint-Michel | [La Prudence et la Force](https://commons.wikimedia.org/wiki/File:Fontaine_Saint-Michel_%28Paris%29,_colonnes_de_gauche.jpg) | Coyau |
| Saint-Michel | [La Justice et la Tempérance](https://commons.wikimedia.org/wiki/File:Fontaine_Saint-Michel_%28Paris%29,_amortissement_de_la_colonne_de_droite.jpg) | Coyau |
| Saint-Michel | [Le fronton de la fontaine](https://commons.wikimedia.org/wiki/File:Fontaine_Saint_Michel_-_Paris_VI_%28FR75%29_-_2026-08-12_-_1.jpg) | Chabe01 |
| Sainte-Chapelle | [La Vierge à l’Enfant](https://commons.wikimedia.org/wiki/File:Vierge_%C3%A0_l%27enfant_J%C3%A9sus.JPG) | Ibex73 |
| Sainte-Chapelle | [Le Couronnement de la Vierge](https://commons.wikimedia.org/wiki/File:Sainte-Chapelle_Paris_3.jpg) | Adam Bishop |
| Sainte-Chapelle | [Le Christ bénissant](https://commons.wikimedia.org/wiki/File:Paris_Sainte-Chapelle_Portal_2.jpg) | Zairon |
| Sainte-Chapelle | [Le Jugement dernier](https://commons.wikimedia.org/wiki/File:Paris_Sainte-Chapelle_Portal_1.jpg) | Zairon |
| Sainte-Chapelle | [Les anges de la rose](https://commons.wikimedia.org/wiki/File:Paris_Sainte-Chapelle_Giebel.jpg) | Zairon |
| Sainte-Chapelle | [L’archange du chevet](https://commons.wikimedia.org/wiki/File:Paris_Sainte-Chapelle_9.jpg) | Zairon |

## Geometry and lighting

[Figure generation](../../tools/paris_figures.py) and the [occlusion baker](../../tools/paris_visibility.cpp) share a fixed set of 96 directions. The baker compares both hemispheres and uses the less occluded one at each sample. A ray stops at 41.5 cm. The result is baked into the surface, so the game needs no Embree runtime. Material tags distinguish bronze, pale sculpture stone and the surrounding masonry.

| Archive | Full-detail triangles before | After |
| --- | ---: | ---: |
| `michel.ikh` | 24,981 | 130,636 |
| `chapelle.ikh` | 67,646 | 145,470 |
| `republique.ikh` | 32,002 | 111,130 |

Counts cover the entire detailed patch including nearby structures. The final archives contained no exact duplicate triangles in these three patches. The Cité and Rives data sets are sequential. A different triangle count in an earlier patch changes the references in later files.

To verify a rebuild, configure CMake first to assemble the distributed map files. Use the [Paris preparation environment](../v59/coeur.md), a C++20 compiler with OpenMP, GLM and the Embree 4 development files. The temporary copy protects the installed map.

```sh
set -eu
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
study=$(mktemp -d build/statues.XXXXXX)
cp -a assets/paris "$study/paris"
python3 tools/paris_cite.py --root "$study/paris"
python3 tools/paris_rives.py --root "$study/paris"
for area in chapelle bourse republique michel auxerrois royal luxembourg
do
    cmp "assets/paris/$area.ikh" "$study/paris/$area.ikh"
done
cmake --build build --target cite_test rives_test monuments_test
ctest --test-dir build -R '^(cite|rives|monuments)$' --output-on-failure
python3 -m unittest discover -s tests -p 'test_paris_sculptures.py'
```

All seven regenerated archives matched the installed files byte for byte. The CPU tests include 90 bidirectional probes and 100 radial roof samples for Cité, plus 92 bidirectional probes for Rives. Separately, 90 matched pairs of game screenshots and 25 additional angles were captured at 1920 × 1200, 100% render scale, 4× MSAA and TAA.

## Hardware checks after the sculpture update · 23 December 2026

One timed offscreen pass per route. The selected Vulkan device was **AMD Radeon 780M Graphics (RADV PHOENIX)** on Wayland, confirmed at startup and in the reports. Both used the Medium dynamic preset, 1920 × 1200 output, TAA, 4× MSAA and a 60 FPS cap. Scene and reflection scale reached 90%. Each of the 33,000 samples matched the relevant CPU flight.

| Route | Frames | Mean FPS | 99th percentile | Longest frame | Over 20 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Cité → République | 15,300 | 59.18 | 19.69 ms | 27.04 ms | 113 |
| Luxembourg → Palais-Royal | 17,700 | 59.26 | 19.88 ms | 23.07 ms | 143 |

The Cité pass peaked over the Bourse dome at 137.20 s. On that route the Seine section reached 25.36 ms. The Rives peak was in the Latin Quarter at 51.32 s. One pass cannot establish the cause of those peaks. The full-screen grand tour has no timing report and is excluded from this table.
