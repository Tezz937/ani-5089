# MESURES : jalon 4, cout de la stereo

Toutes les valeurs ci-dessous ont ete chronometrees sur la machine de l'equipe (PC portable Windows,
processeur graphique integre, build **Debug**, API DirectX 11, simulateur NKXR, fenetre 960 x 480 avec vsync)
avec `std::chrono::steady_clock`. Les lignes brutes sont dans `mesures-s4.txt` (12 lignes, une par execution).
Aucun chiffre n'est estime ni emprunte.

## Methode

- Mesure : temps CPU passe a **dessiner la salle et le panneau** pour les yeux, image par image
  (de l'appel de dessin du premier oeil jusqu'a la fin du dernier). Ce n'est pas le temps GPU.
- 1500 images par execution, les 60 premieres ignorees (chauffe), soit 1440 images mesurees.
- Quatre configurations, trois tours chacune (`mesurer.sh`) :
  stereo (deux yeux) ou mono (oeil gauche seul, reference), code de base ou code optimise (`--optimise`).
- L'alarme sonore est coupee (`--sans-son`) pour ne mesurer que le dessin.

## Resultats (moyenne des trois tours, en microsecondes par image)

| Configuration | Dessin moyen | Mediane | 95e centile | Plage des trois moyennes |
|---|---:|---:|---:|---:|
| Stereo, code de base | 188,8 | 174,9 | 266,1 | 151,9 a 236,9 |
| Stereo, code optimise | 187,4 | 185,6 | 235,8 | 160,0 a 210,8 |
| Mono, code de base | 103,7 | 100,9 | 137,7 | 57,0 a 129,9 |
| Mono, code optimise | 108,0 | 108,5 | 131,8 | 94,0 a 116,7 |

## Ce que les chiffres montrent

1. **La stereo coute environ le double du mono pour le dessin** : 188,8 contre 103,7 us (x1,82) avec le code de
   base, soit environ +85 us par image. C'est coherent : on dessine la scene deux fois.
2. **L'optimisation n'a pas d'effet mesurable.** Stereo : 188,8 -> 187,4 us (-0,8 %). Mono : 103,7 -> 108,0 us
   (+4,2 %, donc pas un gain). L'ecart entre deux tours d'une meme configuration (par exemple 151,9 a 236,9 us
   en stereo de base) est bien plus grand que l'ecart avant/apres. Avec ces mesures on ne peut pas dire que le
   code optimise est plus rapide.
3. **Le dessin n'est pas ce qui limite l'image.** Il pese environ 0,19 ms, soit 1,1 % d'un budget de 16,67 ms
   (60 Hz), 1,4 % a 72 Hz et 1,7 % a 90 Hz. La duree moyenne d'une image mesuree va de 18,1 a 28,1 ms
   selon l'execution, donc le temps est passe ailleurs (attente de la synchronisation verticale, presentation,
   simulateur, build Debug). Cette partie n'est pas encore mesuree.

## Limites

- Build Debug : l'effet d'une optimisation de calcul peut differer en Release. Non mesure.
- Une seule machine, une seule API graphique (DirectX 11), scene tres simple (environ 35 segments par oeil).
- Le temps CPU de soumission des dessins n'est pas le temps GPU.
- Les 3 tours sont bruyants (autres programmes ouverts, ordonnancement Windows) ; aucune precaution
  particuliere (processus ferme, priorite) n'a ete prise.

## Suite

- Mesurer ou passent les 18 a 28 ms d'une image (attente d'image, dessin, presentation) avant d'optimiser autre chose.
- Refaire la mesure en Release.
- Quand la salle reelle sera modelisee (docs/PIECE.md), refaire la mesure : le nombre de segments augmentera
  et l'ecart stereo/mono aussi.

## Version du code

Voir le commit du jalon 4 : modes `--mono`, `--optimise` et `--mesure` (`src/interface/Mesure.h`, `src/main.cpp`).
