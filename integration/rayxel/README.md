# Essais RayXel

Cette intégration cible un arbre RayXel accessible sous `../../Rayxel` depuis CyNDOF. Les fichiers [changes.patch](changes.patch) et [complément](../rayxel-extra/changes.patch) isolent les changements CyNDOF à deux moments du développement parallèle. Les manifestes de chaque répertoire indiquent SHA-256 avant, après et chemin. Vérifier la révision de l’hôte avant intégration. Les deux instantanés ont été préparés à des révisions différentes du sandbox. CyNDOF est ajouté à partir de `CYNDOF_DIR` et réutilise la cible CyNNL 0.4.0 de RayXel. Aucun poids n’est téléchargé.

## Construction effectuée, sans création de périphérique

Dans PowerShell depuis la racine de CyNDOF, après la construction CPU. Les archives Release existantes de `../../Rayxel/build/win64-clang-release/vendor` sont requises pour cette commande locale. `reuse-vendor.py` copie celles disponibles dans le nouveau build, vérifie les empreintes et écrit un fichier Ninja séparé. Il faut le régénérer après une nouvelle configuration CMake. Le fichier local `results/vendor.sha256` est produit par le script. Les archives doivent correspondre à la version et à l’ABI de l’hôte. Pour une compilation complète, utiliser directement le projet Ninja généré par CMake.

```powershell
tools/dev.cmd cmake -S ../../Rayxel -B build/rx -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_LINKER=lld-link -DRAYXEL_BUILD_TESTS=ON
python tools/reuse-vendor.py
tools/dev.cmd ninja -C build/rx -f prebuilt.ninja -j 2 rayxel_cli rayxel_sandbox rayxel_gpu_tests
```

Les binaires restent sous `build/rx`. Les contrôles suivants sont exclusivement CPU. Le contrôle `check-hosts.cmd` requiert aussi les en-têtes de Cyveyl, CySkalyr, CySokl et Cyprisme présents localement. Le sélecteur `--modes-only` est indispensable.

```powershell
build/rx/rayxel_gpu_tests.exe --modes-only
tools/check-hosts.cmd
build/rx/rayxel_cli.exe --help
build/rx/rayxel_sandbox.exe --help
```

Les exemples [rt.rxmod](rt.rxmod) et [pt.rxmod](pt.rxmod) sont relus par `check-hosts.cmd`. Ils se chargent avec `--mod`. Les fichiers existants sans réglages DOF conservent leurs valeurs par défaut. Les entrées historiques Off, Physical et Realtime gardent les valeurs 0, 1 et 2, les ajouts utilisent 3 et 4. Les structures C publiées restent inchangées.

## Choix de rendu

Dans **Image → Profondeur de champ**, les deux options sont **Neural Realtime** et **Neural Path Tracing**. Le menu regroupe le point, l’ouverture, le temporel, l’optique et le diagnostic. F1, F2, F, Z et Tab gardent leurs affectations. Le titre et le journal rapportent le modèle ou le repli. Le contrôle visuel du menu reste à faire.

| CLI et sandbox | Sens |
|---|---|
| `--dof neural-realtime` | Caméra nette, HDR après reconstruction de l’hôte, avant courbe de rendu et interface. Candidats à vérifier sur Wavefront, ReSTIR et les deux profils CyNDL. |
| `--dof neural-pt` | Lentille circulaire physique, Wavefront natif et budget fixe. Chaque image repart de ses propres contributions. ReSTIR, CyNDL, adaptatif, upscaling, CyNKP, CyNFI et Cy3DGNE incompatibles avec ce chemin. Désactiver OIDN pour les comparaisons. |
| `--focus 2.25 --f-stop 0.35` | Point en mètres. Avec un capteur vertical de 24 mm et un champ vertical F, focale = 0,012 / tan(F/2) m et rayon = focale / (2 × nombre f). |
| `--dof-cap 7 --dof-blades 0 --dof-rotation 0` | Plafond dans ]0,24] px. Cercle ou 3 à 32 côtés en RT, angle en radians. Les profils de rayon 4, 7 et 12 du menu changent le coût de la recherche. Les poids sont entraînés avec un plafond de 7. |
| `--dof-temporal 0` ou `1` | Historique dédié sur images réelles. Deux tampons de 32 octets par pixel chacun. Une coupe ou un changement d’objectif le réinitialise. |
| `--dof-model chemin.cnd` | Poids choisis au chargement, par défaut `models/rt.cnd` ou `models/pt.cnd` sous CyNDOF. Changer de chemin ou recréer la session pour relire un fichier remplacé. |
| `--dof-strict 1` | Échec si le réseau requis est indisponible. Sinon repli sur Realtime ou Physical. Vérifier également l’ouverture et le journal. |
| `--spp 1`, `2` ou `4` | Budget total CLI pour Neural PT. Dans le sandbox utiliser `--dof-spp` et vérifier le budget du profil Wavefront. |
| `--dof-export frame.cnf` | CLI, capture du dernier lot physique sans débruitage. Nouveau fichier avec brut et contributions FP32. |
| `--gpu-timing` | CLI, horodatage du pas, du tracé, de CyNDL et de la passe DOF. Le mode diagnostic A/B ajoute le coût du témoin RT. Mesurer les coûts en diagnostic 0. |

Les mods utilisent des traits de soulignement à la place des tirets. L’export, le chronométrage et les sorties HDR relèvent de la CLI. Dans le graphe RayXel, CyNKP et les traitements de reconstruction éventuels précèdent le filtre. CyNFI peut fournir un HDR intermédiaire à filtrer spatialement. Ce chemin garde les adresses d’historique nulles. Une image interpolée, un rafraîchissement OIDN ou un export ne doit pas avancer l’historique. Une validation en mouvement reste nécessaire. La couleur filtrée n’alimente pas l’apprentissage de CyNDL.

| `--dof-debug` | Affichage prévu |
|---:|---|
| 0 | Sortie filtrée |
| 1 | Partie gauche Realtime d’origine ou brut physique, droite réseau, même entrée et même exposition, sans deuxième tracé |
| 2 | CoC signé, proche rouge et lointain bleu |
| 3 | Couverture proche et complément en RT, protection des échantillons nets en PT |
| 4 | Poids accepté en vert, complément en rouge |
| 5 | Confiance du réseau |
| 6 | Valeur absolue de la différence HDR multipliée par huit |
| 7 | Tirages du lot par pixel divisés par quatre, zéro en RT |

## Essai GPU suspendu

Le premier essai a dépassé son délai. Le script de test local est limité à la NVIDIA GeForce RTX 3090 et requiert un inventaire local vérifié `results/binaries.csv` avec les colonnes `Path` et `Hash` du binaire CLI. Cet inventaire dépend de la machine et ne fait pas partie des sources. `--require-gpu` seul accepte une sous-chaîne. La protection est la comparaison exacte de `RAYXEL_VULKAN_DEVICE_NAME` dans le processus enfant avant `vkCreateDevice`, sans sélection de secours. Revalider cette condition après tout changement de binaire.

```powershell
python tools/smoke.py pt
```

Un processus, une image Cornell de 256 × 144, 1 spp, 2 rebonds, A/B strict, délai de 14 secondes. Aucun redémarrage automatique. Une erreur ou une surcharge arrête la série. La variante `rt` demande un autre essai indépendant. Le sandbox interactif est hors de ce protocole.

Uniquement après une sortie PT réussie et la présence de `frame.cnf`, `frame.exr` et `split.png` sous `build/smoke-pt`, exécuter sur CPU les deux contrôles ci-dessous. La parité lit les canaux R, G et B float32 du fichier EXR non compressé et compare la moitié droite au rejeu de la première image. Aucun résultat de parité n’a été obtenu pour le moment.

```powershell
build/cpu/cyndof_lab.exe replay build/smoke-pt/frame.cnf models/pt.cnd
if ($LASTEXITCODE -eq 0) { python tools/parity.py }
```

Le rejeu rejette un maximum de réduction normalisé supérieur à 1e-5. La parité rapporte p99, maximum et nombre de canaux au-delà de 1e-4 + 1e-3 × |référence|. Pour le diagnostic d’un échec, commencer par les indices, les coordonnées de lentille, les rayons terminés tôt et la profondeur axiale avant de comparer le réseau.

## Campagnes différées

Coût et durée inconnus. Prévoir un recadrage par tâche et conserver commande, pose, état du modèle, profil, graines, empreintes et temps dans un dossier distinct. Le lot CNF1 de RayXel occupe 84 + largeur × hauteur × (12 + 40 × spp) octets. À 1080p et 4 spp, compter environ 340 Mio par lot, hors EXR. À 1440p et 4 spp la limite actuelle de rejeu est dépassée. Réduire les fenêtres avant acquisition.

Pour une campagne planifiée avec une limite de charge et de durée, préparer des rendus de référence séparés avec `--dof physical --no-oidn --spp 64 --exr ref64.exr`, puis 256 et 1 024 seulement si nécessaire. Pour chaque pose fixe conserver les variantes `--dof off`, `--dof realtime`, `--dof neural-realtime`, puis `--dof neural-pt --spp 1 --dof-export lot1.cnf` et les budgets 2 et 4. Réutiliser la sélection exacte et un délai par processus. Aucune boucle de campagne n’est lancée par les outils livrés. Reprendre à la première pose manquante après contrôle des fichiers existants. L’entraînement complet sur captures réelles nécessite encore l’appariement des poses avec les références.
