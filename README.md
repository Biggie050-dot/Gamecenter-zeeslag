# Gamecenter

Een verzameling spellen in C++ en Qt. Je speelt tegen een bot of tegen een echte tegenstander.

## Spellen

- **Zeeslag**: tegen een bot (makkelijk of moeilijk) of tegen een vriend via een website.

- **Schaken**: tegen een bot (makkelijk of moeilijk), tegen een vriend via een website of met z'n tweeën op één pc.

Je kiest een spel op het startscherm. Beide spellen zijn in 3D: sleep met de muis om de camera te draaien en scrol om te zoomen.

## Zeeslag spelen

1. Kies **Spel → Nieuw spel: makkelijk** of **moeilijk**.
2. Plaats je schepen op het linkerbord. Rechtsklik of **R** draait een schip. Schepen mogen elkaar niet raken.
3. Klik op **Start spel**.
4. Schiet op het rechterbord. Wie eerst alle schepen van de ander laat zinken, wint.

Tegen de computer kun je stoppen en later verderspelen: **Spel → Spel opslaan** en **Spel → Spel laden**.

Op een pc zonder OpenGL 3.3 krijg je automatisch een gewoon 2D-beeld.

## Schaken spelen

Kies in het menu **Spel** tegen wie je speelt. Tegen de computer of een vriend speel jij met wit. Klik op een stuk en daarna op een groen gemarkeerd veld. Een stuk dat je kunt slaan, staat op een rood veld. Rokeren doe je met de koning. Met **R** draai je het bord om.

## Tegen een vriend spelen

1. Kies in Zeeslag of Schaken **Spel → Nieuw spel: tegen een vriend** en stuur de link naar je vriend. Vraagt Windows Firewall om toestemming, sta het dan toe.
2. Je vriend opent de link in zijn browser, op pc of gsm, en vult zijn naam in. Hij hoeft niets te installeren.
3. Bij Zeeslag plaatsen jullie allebei je schepen en klik jij op **Start spel**. Bij schaken begin je meteen.

Jullie moeten op hetzelfde netwerk (wifi) zitten.

## Bouwen

Vereiste 20: 20. working build manual as readme on GitHub (project must be possible to build from scratch on a clean PC)

Met deze stappen bouw je het project vanaf nul op een pc waar nog niets op staat. Alleen Qt moet je installeren: de andere bibliotheek (nlohmann/json) en de website zitten in dit project.

### Windows

1. Download de Qt Online Installer op <https://www.qt.io/download-qt-installer> en maak een gratis Qt-account.
2. Kies in de installer *Custom Installation* en vink aan:
   - onder *Qt*: de nieuwste **Qt 6**-versie met **MinGW 64-bit**
   - onder *Tools*: **Qt Creator**, **MinGW 64-bit**, **CMake** en **Ninja**
3. Klik op deze pagina op **Code → Download ZIP** en pak het bestand uit.
4. Open `CMakeLists.txt` in Qt Creator via **File → Open File or Project**.
5. Kies de kit *Desktop Qt 6 MinGW 64-bit* en klik op **Configure Project**.
6. Klik linksonder op de groene **▶** om te bouwen en te starten.

### Linux (Ubuntu 24.04)

```
sudo apt install build-essential cmake git qt6-base-dev
git clone https://github.com/Biggie050-dot/Gamecenter-zeeslag.git
cd Gamecenter-zeeslag
cmake -S . -B build
cmake --build build
./build/Zeeslag
```

## UML

Vereiste 1: 1. UML diagram of the entire planned project

Het diagram toont alle belangrijke klassen van het Gamecenter. `StartVenster` opent Zeeslag (`HoofdVenster`) of schaken (`SchaakVenster`). Wat beide spellen delen, staat één keer in de abstracte klassen `Beeld3D` (3D-beeld) en `GastServer` (website voor een vriend).

![UML-diagram](uml.png)

## Bugtickets

Vereiste 54: 54. solve bug ticket (with pull request or commit message issue link and issue branch)

- Opgelost bugticket: [issue #1](https://github.com/Biggie050-dot/Gamecenter-zeeslag/issues/1), opgelost in [pull request #2](https://github.com/Biggie050-dot/Gamecenter-zeeslag/pull/2) op de branch `issue-1-poort-bezet`. De link voor een vriend opende een ander programma als poort 8080 al bezet was.
- Gemeld bugticket bij een ander project: *nog in te vullen*
