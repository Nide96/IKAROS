# IKAROS · The First Flight

## Cinématique du lanceur 0.50

Nide a fourni le montage de 78 secondes `IKAROS_The_First_Flight_Master.mov`, créé pour IKAROS dans une autre session ChatGPT. Le film illustre le Val d’Or, Elizabeth Quay à Perth et la galerie Colbert à Paris. Les images sont une interprétation artistique de ces lieux.

D’après le journal de production, le rendu a été réalisé sur processeur dans le cloud. Les trajectoires, les volumes proches et les reflets ont été calculés en C++. Plusieurs textures et fonds lointains ont été générés pour cette réalisation. L’instrumental et les ambiances ont été créés pour le film et fournis sous la forme d’un mix stéréo. Les images du film ne permettent pas d’évaluer le rendu en vol du simulateur.

Le lecteur utilise l’adaptation AV1 et Vorbis de ce master. Quand la musique est désactivée, il utilise uniquement la piste d’ambiances du simulateur issue du montage précédent. L’ancienne partition et les anciens moteurs ne sont plus chargés.

## Premier montage réalisé avec le moteur du jeu

Les notes suivantes documentent les sources historiques et la piste d’ambiances conservée.

Cartes © contributeurs OpenStreetMap, IGN et partenaires pour Paris. Perth Synthetic Reality v1.0.0 et contributeurs pour Perth. Voir les notices de chaque carte pour les crédits complets et les conditions propres aux données.

Images et mouvements originaux calculés dans le simulateur IKAROS, avec les cartes Val d’Or, Perth et Paris. L’emblème reprend les traits et le point ambré de `Canvas::emblem`. Les caractères sont composés en Open Sans selon la [licence du projet de police](../../fonts/OpenSans-OFL.txt).

Les [crédits du projet](../../CREDITS.md), les mentions de [Paris](../../assets/paris/NOTICE.txt) et de [Perth](../../assets/perth/NOTICE.txt) s’appliquent aux vues. Conserver ces mentions lors d’un partage des exports. Les droits des données de carte sont distincts de la licence du code.

Les moteurs, le vent, les coups de pagaie, le bateau et la rue proviennent de `Sound` et de `Soundscape` dans le moteur d’IKAROS. Les prises audio suivent les positions et horloges de cette réalisation. Les régimes sont reconstruits d’après la vitesse de la caméra. Le mixage des espaces couverts utilise des réflexions stéréo retardées. Le montage musical utilise six extraits filtrés et superposés de la première piste instrumentale de 102 s créée avec Sound d’OpenAI pour *Paris à trois vitesses*. Aucune bande-son de film n’est intégrée telle quelle. La partition n’est donc pas entièrement inédite. Les deux nouveaux enregistrements commandés pour ce projet n’ont pas pu être transférés sur la machine.

### Références du premier montage

- [Qwantani Dawn Pure Sky, Poly Haven](https://polyhaven.com/a/qwantani_dawn_puresky) a servi à comparer la séparation des bleus du ciel et des tons chauds du matin. Le relief et le ciel du Val d’Or sont ceux du jeu. Aucun HDRI ajouté.
- [Elizabeth Quay, vue depuis la Swan](https://commons.wikimedia.org/wiki/File:From_the_water_the_footbridge_at_Elizabeth_Quay.jpg) et la photographie *Elizabeth Quay Ferry at Sunset* consultée sur Getty Images ont guidé la lecture de la travée. L’arche est lisible dans sa partie haute, son reflet se fragmente. La ligne des quais suffit à situer l’horizon.
- [Galerie Colbert, Paris 1 Panthéon-Sorbonne](https://patrimoine.pantheonsorbonne.fr/architectures/galerie-colbert) et [la coupole vue du sol, Arcanum](https://arcanum.paris/photos-insolites/466/la-coupole-de-colbert/la-coupole-de-colbert) ont guidé le décalage à gauche de la statue, les nervures et le contraste entre lampes chaudes et ciel à travers le verre. La géométrie du jeu est simplifiée.
- [Twelve Steps from the Sea, notes de production](https://github.com/petergpt/cpp-3d-styles/blob/main/films/twelve-steps-from-the-sea/PRODUCTION.md) a guidé le maintien de la direction d’un mouvement à la coupe. Le kayak du jeu et le ferry se déplacent en sens opposés dans leurs mondes respectifs. Le changement de cap de la caméra aligne les sillages à l’écran.

Aucune photographie, image animée, musique ni ressource 3D de ces références n’a été importée.
