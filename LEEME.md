# Urban Chords Pro 0.1

## Compilar en tu computadora
1. Instala CMake y Git.
2. Windows: Visual Studio 2022 con "Desarrollo para el escritorio con C++". Mac: Xcode.
3. Abre una terminal en esta carpeta:

       cmake -B build
       cmake --build build --config Release

La primera vez descarga JUCE y tarda más.

## Instalar (desde build/UrbanChords_artefacts/Release/)
- Windows: copia la carpeta .vst3 a C:\Program Files\Common Files\VST3
- Mac: copia .vst3 a /Library/Audio/Plug-Ins/VST3 y .component a /Library/Audio/Plug-Ins/Components

## Probar en FL Studio
Options > Manage plugins > Find installed plugins. Añade Urban Chords Pro y pulsa Play.

## Sin Mac
Sube la carpeta a un repositorio de GitHub (incluida .github): se compila sola para Windows y Mac (pestaña Actions).
Para distribuir en Mac harán falta firma y notarización de Apple. Revisa también la licencia de JUCE antes de vender.
