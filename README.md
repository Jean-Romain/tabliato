# Tabliato

[Tabliato](https://jean-romain.github.io/tabliato/) est un logiciel pour GNU/Linux et Windows permettant d'écrire des tablatures d'accordéon diatonique de grande qualité aux formats CADB ou Corgeron. [Télécharger Tabliato](https://jean-romain.github.io/tabliato/download.html) et lire le [tutoriel](https://jean-romain.github.io/tabliato/doc.html).

[![](docs/img/slideview.png)](https://jean-romain.github.io/tabliato/)

## Compilation

Les informations suivantes ne sont intéressantes que pour les développeurs logiciel. Si vous souhaitez simplement utiliser le logiciel rendez-vous sur le [site](https://jean-romain.github.io/tabliato/).

### Linux

Qt 6.2 ou plus récent (celui de la distribution) et CMake. Ubuntu 22.04 / Mint 21 ne fournissent pas poppler-qt6 : il est compilé une fois, en statique, par `bin/linux/build-poppler.sh`.

```
sudo apt install build-essential cmake ninja-build pkg-config curl qt6-base-dev qt6-multimedia-dev libqt6svg6 libfreetype-dev libfontconfig-dev libjpeg-dev libpng-dev zlib1g-dev lilypond timidity timidity-interfaces-extra freepats
bin/linux/build-poppler.sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Sur une distribution qui fournit `libpoppler-qt6-dev` (Ubuntu 24.04, Debian 12), l'étape `build-poppler.sh` est inutile.

Paquet `.deb` : `bin/linux/build-deb.sh` produit `bin/linux/tabliato_<version>_amd64.deb`, qui dépend du Qt de la distribution (aucune bibliothèque Qt n'est livrée).

### Windows

Avec [MSYS2](https://www.msys2.org) (UCRT64, qui fournit Qt 6 et poppler-qt6) et [Inno Setup 6](https://jrsoftware.org/isinfo.php). TiMidity++ pour Windows doit se trouver dans `windows\TiMidity++` (il n'est pas dans le dépôt).

```
powershell -ExecutionPolicy Bypass -File bin\windows\build-installer.ps1 -InstallDeps
```

produit l'installateur `bin\windows\tabliato-<version>.exe` (ou double-cliquer `bin\windows\build-installer.bat`).
