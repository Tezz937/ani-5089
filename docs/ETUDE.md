# Étude : deux modes de déplacement comparés (VR-31, la salle à évacuer)

> **Statut : protocole.** Écrit le 13 décembre 2026, avant toute passation. Aucune passation n'a eu lieu à ce jour.
> Ce document fixe les règles avant de voir un seul résultat. Les parties « Résultats » et « Analyse » (4 pages) seront ajoutées après les passations.

## 1. Question

Dans la salle de classe rebâtie à l'échelle 1, **quel mode de déplacement permet de gagner la bonne issue le plus vite, avec le moins de contacts avec les obstacles, quand l'alarme retentit ?**

## 2. Les deux modes comparés

Les deux modes sont décrits ici de façon à pouvoir être refaits par quelqu'un d'autre. Le choix des deux modes est consigné dans `DECISIONS.md`.

- **Mode A, la téléportation** : la personne vise un point du sol et valide ; elle est placée là sans trajet intermédiaire.
- **Mode B, le déplacement continu** : la personne avance, recule et pivote en continu à une vitesse fixe (valeur mesurée et écrite dans `MESURES.md` avant la première passation).

Les deux modes sont utilisables dans le simulateur, sans casque (commandes au clavier ou à la souris, identiques pour tous les participants).

## 3. La tâche chronométrée

1. La personne est placée à une place tirée dans une liste de places de départ (voir §5).
2. L'alarme retentit (son placé dans le couloir) et la lumière baisse de moitié. Le chronomètre démarre au signal.
3. La personne gagne l'issue prévue par le plan d'évacuation de la salle. Le chronomètre s'arrête quand elle franchit l'issue.
4. Des chaises renversées sont placées selon un fichier de disposition (voir §5).

## 4. Participants

- **Nombre : 6 personnes**, jamais moins de 5 (minimum du cours). Raison du 6 : voir §8, un nombre pair permet d'alterner l'ordre des modes de façon équilibrée.
- Adultes volontaires, qui ne connaissent pas les dispositions d'obstacles à l'avance.
- Chaque personne reçoit un code (P01, P02, ...) ; **aucun nom ni matricule n'apparaît dans les données**.
- On note pour chaque personne son expérience préalable de la VR (0 = jamais, 1 = quelques fois, 2 = régulièrement).
- Un participant qui ne peut pas finir (gêne, malaise) est arrêté, et son abandon est noté dans les données : il n'est pas retiré en silence.

## 5. Plan d'expérience : le même parcours pour les deux modes

**Le point difficile du sujet :** comparer deux déplacements sur des essais aux obstacles différents fausserait l'étude, car un essai chanceux (obstacles écartés) ne dit rien sur le mode. Le plan écarte ce défaut ainsi :

- **8 dispositions d'obstacles** (fichiers `disposition-1` à `disposition-8`) et **une place de départ** par disposition, tirées une fois pour toutes avant la première passation, à partir d'une graine écrite dans `MESURES.md`. Les fichiers sont commités avant la première passation.
- **Chaque participant fait les deux modes sur les 8 mêmes essais** (même disposition, même départ). La comparaison se fait donc *essai par essai, à obstacles identiques*, jamais entre essais différents.
- **Ordre des modes équilibré** : les participants impairs font A puis B, les pairs font B puis A. Cela compense l'apprentissage (le deuxième mode profite d'avoir déjà vu les parcours).
- **Ordre des 8 dispositions** : mélangé pour chaque participant, par une graine propre à chaque participant, écrite dans les données.
- **Un essai d'entraînement par mode**, sur une disposition qui ne sert pas à la mesure, pour apprendre les commandes. Il n'est pas compté.
- Pause d'au moins une minute entre les deux modes.

## 6. Ce qui est mesuré à chaque essai

| Mesure | Unité | Comment |
|---|---|---|
| Temps d'évacuation | millisecondes | du signal d'alarme au franchissement de l'issue, relevé par le programme |
| Contacts | nombre | chaque contact avec un obstacle compte un, relevé par le programme |
| Issue | correcte / erronée | la personne a-t-elle gagné l'issue prévue ? |

Après chaque mode, une note de confort de 1 (très inconfortable) à 5 (très confortable).

## 7. Données brutes

Un fichier `docs/donnees/essais.csv`, une ligne par essai, commité tel que relevé, sans correction à la main :

```
participant,experience_vr,ordre,mode,disposition,depart,temps_ms,contacts,issue_correcte
```

Les notes de confort sont dans `docs/donnees/confort.csv` (`participant,mode,note`).

## 8. Analyse prévue (décidée avant de voir les données)

1. Pour chaque participant, **médiane des écarts appariés** : pour chaque essai, (valeur du mode B) − (valeur du mode A), sur la même disposition ; puis médiane sur les 8 essais. On fait cela pour le temps et pour les contacts.
2. On présente chaque participant : un point par personne, avec le sens de l'écart. On donne aussi la médiane des 6 médianes.
3. **Test : test des rangs signés de Wilcoxon exact, bilatéral**, sur les 6 écarts (un par participant).
4. **Limite à dire d'avance :** avec 5 participants, la plus petite p-valeur possible vaut 2/32 = 0,0625 : on ne pourrait jamais passer sous 0,05, quels que soient les résultats. Avec 6, elle vaut 2/64 = 0,03125. C'est la raison de viser 6 personnes.
5. Les essais avec issue erronée sont analysés à part (leur temps n'est pas comparable) et signalés, jamais supprimés.

## 9. Limites connues

- Simulateur sur écran, sans casque : le confort et le mal des transports ne se mesurent pas comme dans un casque.
- Échantillon petit (6) : on rapporte le sens et la taille des écarts, pas une certitude.
- Les participants sont des proches de l'équipe : risque de conseils informels ; on ne donne que les consignes écrites.
- Un effet d'apprentissage reste possible malgré l'alternance des modes ; on le vérifie en comparant les groupes « A d'abord » et « B d'abord ».

## 10. Avant la première passation

- [ ] Vitesse du mode B mesurée et écrite dans `MESURES.md`
- [ ] 8 dispositions et 8 places de départ commitées
- [ ] Consigne écrite lue à chaque participant, identique pour tous
- [ ] Ce protocole commité (cette version)
