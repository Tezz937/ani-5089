# SalleEvacuation (VR-31, La salle de classe à évacuer)

Projet ANI-IA-5089 en binôme : une salle de classe en réalité virtuelle, qu'il faut évacuer vers la bonne sortie, avec un mode de simulation sans casque.

État : jalon 3. Un panneau de texte ancré dans la salle et une alarme placée sur la porte de sortie. La salle n'est pas encore mesurée (dimensions provisoires). Voir `journal/` et `docs/`.

![capture du jalon 3](docs/s3-capture.png)

## Construire et lancer (Windows x86_64)

Prérequis, non fournis dans ce dépôt :
- clang 18 avec libc++ (llvm-mingw 18, dans le PATH) ;
- Jenga 2.12.1 ou plus (dépôt RihenUniverse/Jenga, `pip install -e .`) ;
- le kit R3D 1.1.0, posé dans `%LOCALAPPDATA%\Jenga\kits\R3D`.

```bash
jenga build
jenga run
```

Si le programme plante avec Vulkan, choisir une autre API : `NK_GFX_BACKEND=dx11 jenga run` (aussi `opengl`, `dx12`).
Options du programme : `--images N` (s'arrête après N images), `--sans-son` (coupe l'alarme).

## Structure

- `src/main.cpp` : la boucle (session XR en simulateur, rendu des deux yeux).
- `src/interface/` : projection dans l'œil, panneau de texte.
- `src/interaction/` : le son placé.
- `src/piece/` : la salle (sol, repère, porte).
- `docs/` : documentation, protocole de l'étude (`ETUDE.md`), captures.
