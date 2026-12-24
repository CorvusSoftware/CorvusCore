# Moteur Game Boy partagé

Ce dossier contient l'unique implémentation des modes matériels DMG et CGB :
CPU, PPU, APU, mémoire, DMA, port série, infrarouge et cartouches. Le mode est
choisi par le modèle demandé et par l'en-tête de cartouche.

`cores/gb` et `cores/gbc` n'en sont que les fabriques, avec leurs en-têtes
publics et leurs tests. Ils ne dépendent pas l'un de l'autre, et ce dossier ne
dépend d'aucun des deux : seul `cores/common` est au-dessous de lui.

- `src/` : moteur et en-têtes internes. `src/factory.hpp` est la seule entrée
  utilisée par les deux cœurs.
- `include/corvuscore/gb/` et `include/corvuscore/gbc/` : en-têtes publics dont
  le moteur a besoin. Leurs chemins d'inclusion sont ceux des consommateurs du
  SDK et ne changent pas.

Une GBC fait aussi tourner les jeux Game Boy, d'où le partage : une correction
sert aux deux cœurs. Toute modification doit préserver les cycles et réussir les
tests des deux cœurs. Les choix propres au PPU sont décrits dans
[`src/ppu/README.md`](src/ppu/README.md).
