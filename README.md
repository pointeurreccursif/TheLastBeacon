# The Last Beacon

Jeu à un seul bouton (TP3 Mécanique & Système, 8DJV105). Vous êtes le dernier gardien d’un phare : une seule lumière pour plusieurs navires en détresse.

## Jouer tout de suite (sans Unreal)

1. Ouvrez l’onglet **Releases** de ce dépôt et téléchargez `TheLastBeacon-Windows.zip`.
2. Décompressez le zip, puis lancez `TheLastBeacon.exe`.

Windows 64 bits requis.

## Commandes

| Écran | Action |
|---|---|
| Menu et améliorations | Cliquez sur un choix, ou flèches + Espace |
| En jeu | **Maintenir Espace** (ou clic) : le faisceau se fige et consomme de l’huile. **Relâcher** : il reprend sa rotation et l’huile se recharge |

Les navires dans le faisceau filent droit vers le port ; dans le noir, ils dérivent au vent vers les récifs. Chaque navire sauvé rend de l’huile. Survivez à cinq nuits : vent, brouillard, créatures, puis tempête.

## Ouvrir le projet dans Unreal

- Unreal Engine 5.8 et Visual Studio 2022 (charge de travail « Développement Desktop C++ »).
- Clonez avec Git LFS (`git lfs install` puis `git clone …`), puis ouvrez `TheLastBeacon.uproject` et acceptez la compilation.

## Contenu

- `Source/` : tout le gameplay en C++ (phare, navires, récifs, créatures, nuits, HUD et menus).
- `Content/` : la carte, les matériaux et les quatre modèles 3D générés avec Meshy.
- `Design/` : le contenu du board Miro et les modèles Meshy d’origine (GLB).
- `Scripts/` : scripts Python de mise en place (matériaux, import des modèles, Nanite).
- `Plugins/McpAutomationBridge` : pont MCP pour piloter l’éditeur (licence MIT, voir son dossier).
