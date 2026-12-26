# Projet de synthèse d'image

M2 IV, USTHB 2026/2027. Scène 3D animée en C++ / OpenGL 3.3 dans laquelle deux éléments interagissent.

**État actuel :** base technique seulement (sol, objet OBJ, textures, éclairement de Phong, caméra libre). La scène et l'interaction restent à faire.

## Compiler et lancer (Windows 64 bits)

GLFW, GLAD et GLM sont inclus dans le dépôt.

- **MinGW-w64** : installer CMake et MinGW-w64, puis lancer `run.bat`.
- **Visual Studio** : ouvrir le dossier (prise en charge de CMake), ou générer une solution avec `cmake -S . -B build`.

Le programme doit être lancé depuis la racine du projet, pour trouver `shaders/` et `assets/`.

## Commandes

| Touche | Action |
|---|---|
| Z Q S D (AZERTY) / W A S D (QWERTY) | Déplacer la caméra |
| Souris | Orienter la caméra |
| Échap | Quitter |

## Organisation

- `src/`, `include/` : code C++
- `shaders/` : shaders GLSL
- `assets/` : modèles `.obj` et textures `.raw`
- `external/` : GLFW et GLM
