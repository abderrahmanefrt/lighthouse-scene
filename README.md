# Le phare

Projet de synthèse d'image, M2 IV, USTHB 2026/2027. Scène 3D animée en C++ / OpenGL 3.3.

![Le bateau contourne le récif](docs/apercu.jpg)

## L'interaction

Par une nuit de tempête, un bateau fait route droit sur un récif.

- **Le faisceau du phare éclaire le bateau** : il voit le danger, sa lanterne passe du rouge au vert et il contourne le récif.
- **Le phare est éteint ou pointé ailleurs** : le bateau heurte les rochers et coule. Si le faisceau l'éclaire trop tard, il ne peut plus éviter le choc.

## Compiler et lancer (Windows 64 bits)

GLFW, GLAD et GLM sont inclus dans le dépôt.

- **MinGW-w64** : installer CMake et MinGW-w64, puis lancer `run.bat`.
- **Visual Studio** : ouvrir le dossier (prise en charge de CMake), ou générer une solution avec `cmake -S . -B build`.

Le programme doit être lancé depuis la racine du projet, pour trouver `shaders/`.

## Commandes

| Touche | Action |
|---|---|
| L | Allumer / éteindre le phare |
| Espace | Arrêter / relancer la rotation du faisceau |
| ← → | Orienter le faisceau |
| R | Remettre le bateau au départ |
| C | Caméra libre / caméra qui suit le bateau |
| P | Pluie et éclairs |
| Z Q S D (AZERTY) / W A S D (QWERTY) | Déplacer la caméra |
| Souris | Orienter la caméra |
| Échap | Quitter |

## Techniques

| Thème | Dans le projet | Fichiers |
|---|---|---|
| Modélisation | Surfaces de révolution (tour), coque par sections, rochers déformés | `src/mesh.cpp`, `src/scene.cpp` |
| Transformations | Matrices Model / View / Projection, repère du bateau posé sur les vagues | `src/boat.cpp`, `src/main.cpp` |
| Animation | Vagues de Gerstner, trajectoire en courbes de Bézier à vitesse constante, naufrage | `src/waves.cpp`, `src/boat.cpp` |
| Interaction | Test angle + distance entre le faisceau et le bateau, collision avec le récif | `src/boat.cpp` |
| Éclairage | Phong avec lune, projecteur du phare et lanterne | `shaders/object.frag` |
| Ombres | Shadow map vue depuis la lampe, bords adoucis (PCF) | `shaders/common.glsl` |
| Eau | Reflet du ciel (Fresnel), écume, sillage | `shaders/water.*` |
| Atmosphère | Ciel procédural, brouillard, faisceau visible, pluie, éclairs, gerbes d'eau | `shaders/sky.frag`, `beam.frag`, `rain.*`, `splash.*` |
| Post-traitement | HDR, halo lumineux (bloom), tone mapping, anti-aliasing | `shaders/blur.frag`, `final.frag` |

Les textures (roche, planches, eau, nuages) sont procédurales : elles sont calculées dans les shaders.

## Captures

`build\scene.exe --capture prefixe 8 21` enregistre l'image aux instants 8 s et 21 s (format PPM). Options : `--sans-lampe`, `--suivre`.
