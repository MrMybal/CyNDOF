# Cyveyl · branche HDR facultative

Les [quatre modifications](changes.patch) ciblent un arbre Cyveyl situé dans `../Cyveyl`. `CYVEYL_ENABLE_CYNDOF` est désactivé par défaut. Les exemples supposent que Cyprisme, CySkalyr et CySokl sont installés dans les dossiers voisins indiqués. La construction de CyveylCore et du shader a été effectuée dans les deux configurations. Aucun périphérique n’est créé par ces commandes, depuis la racine de CyNDOF.

```powershell
tools/dev.cmd cmake -S ../Cyveyl -B build/cy-OFF -G Ninja -DCMAKE_BUILD_TYPE=Release -DCYVEYL_RUNTIME_SLANGC=OFF -DCYVEYL_ENABLE_CYNDOF=OFF '-DCyprisme_DIR=../Cyprism/build/install/lib/cmake/Cyprisme' '-DCySkalyr_DIR=../CySkalyr/build/install/lib/cmake/CySkalyr' '-DCySokl_DIR=../CySokl/build/install/lib/cmake/CySokl'
tools/dev.cmd cmake --build build/cy-OFF --target CyveylCore shaders/DepthOfField.cs.spv --parallel 2
tools/dev.cmd cmake -S ../Cyveyl -B build/cy-ON -G Ninja -DCMAKE_BUILD_TYPE=Release -DCYVEYL_RUNTIME_SLANGC=OFF -DCYVEYL_ENABLE_CYNDOF=ON '-DCyprisme_DIR=../Cyprism/build/install/lib/cmake/Cyprisme' '-DCySkalyr_DIR=../CySkalyr/build/install/lib/cmake/CySkalyr' '-DCySokl_DIR=../CySokl/build/install/lib/cmake/CySokl'
tools/dev.cmd cmake --build build/cy-ON --target CyveylCore shaders/DepthOfField.cs.spv --parallel 2
```

Le client du chemin actif lie aussi `cyndof::core` pour charger les poids, inclut [adapter.hpp](adapter.hpp) et fournit une fonction de copie vers un tampon Vulkan. Les en-têtes et le binaire Cyveyl doivent utiliser la même option.

```cpp
// settings est le RenderSettings de la vue. La copie des valeurs doit être
// réalisée pendant le rappel. Le tampon GPU reste vivant jusqu'à la clôture.
cyndof::cyveyl_host::attach(settings, "models/rt.cnd", uploadAndKeepBuffer);
```

Charger avant le rendu et journaliser toute exception. Un modèle invalide remet l’adresse à zéro, ce qui sélectionne le filtre natif. L’adaptateur complète les matrices de 16 à 32 unités avec des zéros pour respecter le shader à largeur fixe. Le rappel reçoit 1 443 flottants et renvoie une adresse non nulle alignée sur 8. Ne pas lui donner un pointeur CPU. Rendre la copie visible aux lectures compute. Conserver les SPIR-V précalculés avec la bonne option. La compilation dynamique de secours n’a pas été validée.

Profondeur inversée et distances en cm, focale en mm, capteur vertical de 24 mm. L’adaptateur calcule le rayon sur la grille HDR interne et limite son support à 7 pixels. La passe intervient avant le flou de mouvement et la reconstruction temporelle de l’hôte. Aucun mouvement de sortie n’est réappliqué au filtre spatial. Aucun mode par tirage ici.

`tools/check-hosts.cmd` vérifie les conversions, la proportion 1080/1440 et le chargement avec une fausse adresse, dont la conservation des sorties du modèle élargi sur un vecteur. Il reste à comparer sur GPU le filtre natif, la branche active et une adresse nulle, d’abord à taille native puis avec 1 920 × 1 080 vers 2 560 × 1 440.
