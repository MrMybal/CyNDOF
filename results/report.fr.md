# CyNDOF 0.1.0 · Qualité et stabilité

**Décision**
Les deux modes restent expérimentaux. Avec historique sur les deux séquences synthétiques réservées, le modèle par tirage réduit la MAE logarithmique de **13,99 à 33,22 %** et la médiane temporelle diminue dans les six cas. Realtime manque la cible de 10 % et augmente la médiane dans les deux cas. Aucun temps de rendu complet ou résultat sur scène réelle n’est disponible.

[Comparateur hors ligne](compare.html) · [42 observations agrégées](metrics.csv) · [Jeu miniature](dataset.json) · [Commandes](../README.fr.md) · [Limites connues](../VERSION.fr.md)

## Lire les images

![Scène 4, fil net, disques HDR puis fond découvert. De gauche à droite, net, port CPU RayXel, analytique, neuronal et référence.](crops.svg)

Chaque fenêtre mesure 16 × 16 pixels dans la scène 4. Le fil à gauche des lumières est net à t1, origine (14,15). À t3, le point passe à 1,55 m, les disques restent flous (24,16) et le bord droit de l’obstacle découvre le fond (8,12). On peut passer de t2 à t3 dans le comparateur. Les deux colonnes CyNDOF utilisent l’historique. La colonne RayXel reprend le filtre existant en C++ sur le même HDR. Son équivalence au shader reste à établir. Pour l’affichage seul, chaque canal passe par x/(1+x), puis une puissance 1/2,2 et une quantification sur 8 bits.

## Protocole

- Deux plans à 1 et 5 m, radiance directe, lumières HDR, fil et obstacle. La scène 5 ajoute une barre horizontale. Le générateur calcule la visibilité pour chaque point sur le disque. La caméra translate jusqu’à t3. Le point suit 1, 1, 1, 1,55, 5 puis 5 m. Le champ vertical vaut 1,05 rad, la pré-exposition 1. Les ouvertures de test ont des rayons de 0,170 et 0,182 m. Ces valeurs accentuent le flou sur la petite grille.
- Les scènes 0 à 2 entraînent, la 3 sélectionne, les 4 et 5 testent. Le déplacement et la géométrie varient par scène. Les six images consécutives restent ensemble. Ces jeux appartiennent à une seule famille. Les variantes d’architecture sont sélectionnées sur validation. Le jeu réservé a été relu lors des corrections de code, il faudra un nouveau lot indépendant pour qualifier une version de production.
- Chaque séquence couvre 6 × 48 × 48 pixels, marge de 8 autour du carré central de 32, rayon plafonné à 7. Graine 711, un impact, aucun éclairage indirect, aucun débruitage, aucune accumulation progressive. La première image démarre sans passé. Les deux estimateurs PT reçoivent exactement les mêmes 1, 2 ou 4 tirages individuels que la moyenne d’entrée.
- Mesure spatiale en MAE de `log1p` par canal sur la zone centrale. Le gain est 100 × (1 − réseau/témoin). Pour le temps, on soustrait au résidu signé courant le résidu précédent reprojeté, puis on moyenne les valeurs absolues RVB. Correspondance au pixel le plus proche avec même identifiant de surface. Cette lecture au pixel entier favorise un historique lu de la même façon : depuis la correction B1 (historique interpolé), la médiane temporelle avec historique varie de −2 à +17 %, pour une MAE stable à 0,4 % près. Sur cinq transitions par scène, 153 des 5 120 positions sont exclues (2,99 %). Les percentiles regroupent les pixels correspondants, hors première image.
- Référence de mesure à 512 tirages stratifiés distincts des entrées. [Deux estimations indépendantes](convergence.csv) à t3 donnent sur le carré central une MAE de 0,02159 et 0,03084 à 64 tirages, 0,00471 et 0,00594 à 512, 0,00310 et 0,00393 à 1 024. La convergence est progressive. Les faibles écarts de Realtime sont inférieurs à cet ordre de grandeur. La référence ne permet pas de trancher un gain aussi faible.

## Résultats par scène et budget

L’entrée est le net en RT ou le brut en PT. Le témoin est le filtre analytique CyNDOF de même entrée. Les flèches vont du témoin au réseau. Une valeur négative dans la colonne du gain indique une dégradation. Le [port CPU du Realtime RayXel](../integration/rayxel/reference.hpp) obtient 0,09008 et 0,11783 de MAE, sans historique.

### Avec historique

| Scène | Mode | Entrée | Témoin | Réseau | Gain | Médiane temporelle | p95 temporel |
|---|---|---:|---:|---:|---:|---:|---:|
| 4 | RT | 0,22160 | 0,07459 | 0,07509 | -0,66 % | 0,00217 → 0,00292 | 0,27686 → 0,27131 |
| 4 | PT 1 | 0,23508 | 0,16769 | 0,14313 | 14,64 % | 0,02253 → 0,02226 | 1,05986 → 0,74411 |
| 4 | PT 2 | 0,22589 | 0,14753 | 0,10957 | 25,73 % | 0,03666 → 0,03008 | 1,02008 → 0,66339 |
| 4 | PT 4 | 0,20200 | 0,12285 | 0,08204 | 33,22 % | 0,04010 → 0,02854 | 0,80119 → 0,50651 |
| 5 | RT | 0,27718 | 0,10234 | 0,10181 | 0,51 % | 0,00574 → 0,00665 | 0,44389 → 0,43608 |
| 5 | PT 1 | 0,27620 | 0,19713 | 0,16955 | 13,99 % | 0,03203 → 0,03132 | 1,11795 → 0,80379 |
| 5 | PT 2 | 0,26188 | 0,17675 | 0,13587 | 23,13 % | 0,05067 → 0,03918 | 1,04979 → 0,73095 |
| 5 | PT 4 | 0,23415 | 0,14852 | 0,10064 | 32,24 % | 0,04613 → 0,03096 | 0,82726 → 0,58290 |

### Sans historique

| Scène | Mode | Entrée | Témoin | Réseau | Gain | Médiane temporelle | p95 temporel |
|---|---|---:|---:|---:|---:|---:|---:|
| 4 | RT | 0,22160 | 0,07325 | 0,07287 | 0,52 % | 0,00095 → 0,00122 | 0,29380 → 0,28556 |
| 4 | PT 1 | 0,23508 | 0,16975 | 0,14604 | 13,97 % | 0,02181 → 0,02266 | 1,05986 → 0,76086 |
| 4 | PT 2 | 0,22589 | 0,15069 | 0,11570 | 23,22 % | 0,03347 → 0,03008 | 1,01658 → 0,67602 |
| 4 | PT 4 | 0,20200 | 0,12599 | 0,08914 | 29,25 % | 0,04437 → 0,03179 | 0,80323 → 0,53478 |
| 5 | RT | 0,27718 | 0,10108 | 0,09961 | 1,45 % | 0,00509 → 0,00591 | 0,45722 → 0,44572 |
| 5 | PT 1 | 0,27620 | 0,19904 | 0,17186 | 13,65 % | 0,03203 → 0,03514 | 1,11625 → 0,80738 |
| 5 | PT 2 | 0,26188 | 0,17954 | 0,14028 | 21,87 % | 0,04904 → 0,04399 | 1,05655 → 0,75393 |
| 5 | PT 4 | 0,23415 | 0,15165 | 0,10653 | 29,75 % | 0,05657 → 0,04105 | 0,83018 → 0,59893 |

Le PT à 1 spp sans historique dégrade la médiane temporelle dans les deux scènes malgré une baisse de l’erreur spatiale. En Realtime, le petit gain sur les silhouettes côté proche ne résout pas la fuite côté fond. Le fond réellement caché n’est accessible qu’aux rayons de lentille qui passent à côté du fil.

| RT avec historique | Bord à 1 m | Bord à 5 m | Fond découvert | Changements du point t3 et t4 |
|---|---:|---:|---:|---:|
| Scène 4 | 0,13075 → 0,12582 | 0,13413 → 0,13488 | 0,16583 → 0,16817 | 0,05741 → 0,05697 |
| Scène 5 | 0,15592 → 0,14601 | 0,16087 → 0,16328 | 0,25911 → 0,25835 | 0,08125 → 0,07883 |

Les bords sont repérés par différence des identifiants gauche et droit. Le CSV distingue les changements d’identifiant dans les deux directions (`disocclusion_mae`) du seul fond révélé (`revealed_mae`, 102 et 119 pixels). Ces valeurs mesurent l’erreur de couleur, qui inclut les fuites et le bruit.

**Demi-résolution.** Sur les six observations de [half.csv](half.csv), la remontée guidée par la profondeur et le CoC augmente l’erreur globale et celle des bords. À t3 pour la scène 4, la MAE des bords passe de 0,22162 à 0,27013. Cette branche reste un outil de diagnostic. Elle ne mesure pas l’upscaler de Cyveyl.

## Apprentissage et contrôles

Le MLP reçoit huit variables et fournit trois logits. Deux couches ReLU, paramètres FP32, pas de 0,006, graine réseau 931, tirage des lots 902. Les 90 premiers pas sont spatiaux, les 90 suivants utilisent un passé analytique détaché. Lots de 96 pixels. La perte temporelle d’entraînement utilise une approximation composée du passé, y compris pour le RT à deux couches. [Formules et normalisation](../docs/contrat.md). Le tableau reprend la perte de validation complète au pas 180. Les variantes d’ablation ne participent pas au choix de la largeur.

| Variante | [RT](../models/rt.cnd.csv) | [PT](../models/pt.cnd.csv) |
|---|---:|---:|
| 16, tous termes | **0,0622654** | 0,126773 |
| 32, tous termes | 0,0624732 | **0,122407** |
| 16, sans terme linéaire | 0,0627071 | 0,127453 |
| 16, sans surpoids aux contours | 0,0625180 | 0,126378 |
| 16, sans pénalité temporelle | 0,0624128 | 0,127631 |
| 16, sans log global, log conservé aux contours | 0,0627398 | 0,125150 |

Sur 24 exemples de bord répétés pendant 80 pas, la perte RT baisse de 0,013702 à 0,008985 et la perte PT de 0,079929 à 0,055814. Les [tests CPU](../tests/reconstruction.cpp) couvrent les dérivées par différences finies, la permutation, les modèles invalides et la réduction brute exacte à 4 spp. Sur un point isolé d’intensité 3, 32 puis 500, les rapports d’énergie sont 1, 0,999999 et 1. Le rayon de support mesuré atteint 5,385 px pour 5,125 px analytiques. Ce contrôle concerne le filtre analytique CPU.

## Coût et validité des mesures

| Configuration | PT brut | PT + CyNDOF | CyNDOF seul | Référence convergée |
|---|---:|---:|---:|---:|
| Cornell 256 × 144, 1 spp, 2 rebonds | — | — | — | — |
| 1080p interne, puis sortie 1440p | — | — | — | — |

L’unique tentative RayXel a été arrêtée au délai, après 14,17 s de temps mur, sans image ni horodatage exploitable. Le nom exact de la RTX 3090 était imposé, l’ouverture du périphérique n’est pas confirmée. Zéro observation GPU valide dans un moteur. Les champs GPU du CSV sont donc vides. Préparation CPU de l’hôte, chargement, premières images, médiane et p95 en régime stable, coût mémoire GPU et temps à qualité équivalente restent à mesurer. Le budget de 1 à 2 ms à 1080p et les 16,67 ms du moteur entier demeurent des objectifs. Le filtre seul a été mesuré ensuite sur RTX 3090, voir [O1 dans les notes de version](../VERSION.fr.md).

Sur 48 × 48, les principaux tableaux CPU de la dernière image neuronale occupent 156 672 octets persistants et 525 312 temporaires en RT. En PT, 119 808 persistants et 433 152, 737 280 ou 1 345 536 temporaires selon le budget. Estimation des vecteurs, hors poids, allocations CyNNL, entrées et sortie. Aucun pic système n’a été mesuré.

Le prochain contrôle prioritaire est la réduction de l’export réel puis la parité spatiale FP32. Restent aussi les séquences longues d’orbite, les mouvements d’objet, le verre, les reflets métalliques, le ciel, les profils CyNDL, les captures HDR et la stabilité avec remontée en résolution. [Procédure et limites de charge](../integration/rayxel/README.md).
