# PPU commun DMG/CGB

Fetcher BG/fenêtre, FIFO BG et OBJ, scan OAM et cadence des modes LCD ne sont
pas dupliqués entre les deux consoles.

Les différences couleur sont sélectionnées par le mode matériel explicite :
banque VRAM, attributs et palettes CGB, priorité `OPRI` et comportement de
compatibilité. Les portes CPU VRAM/OAM/CRAM restent dans le pipeline commun et
suivent sa phase interne, tandis que les registres d'index CGB demeurent
accessibles en mode 3 et s'auto-incrémentent même lorsque l'écriture de données
palette est rejetée.
