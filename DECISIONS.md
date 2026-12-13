# Décisions

Une décision au moins par semaine : le problème, deux options, le choix, la raison.

## 13 décembre 2026 : comment comparer deux modes de déplacement sans fausser l'étude

**Problème.** Le sujet VR-31 place des chaises renversées autrement à chaque essai. Si le mode A est mesuré sur une disposition et le mode B sur une autre, une différence de temps peut venir des obstacles et pas du mode.

**Option 1 : tirer une disposition au hasard à chaque essai.** Simple à programmer, mais les essais ne se comparent pas : un essai chanceux fausse la moyenne, et avec 6 personnes le hasard ne s'équilibre pas.

**Option 2 : 8 dispositions fixées d'avance, les mêmes pour les deux modes.** Chaque personne fait les deux modes sur les mêmes essais ; on compare essai par essai. Coût : un participant revoit les mêmes parcours avec le second mode (apprentissage possible).

**Choix : option 2**, avec l'ordre des modes alterné d'une personne à l'autre.

**Raison.** La comparaison à obstacles identiques supprime la cause principale de biais ; l'alternance de l'ordre compense l'apprentissage, et on peut le vérifier dans les données. Le détail est dans `docs/ETUDE.md`.

## 13 décembre 2026 : quels deux modes comparer

**Problème.** Il faut deux modes réalisables dans le simulateur sans casque et suffisamment différents pour que la comparaison ait un sens.

**Option 1 : téléportation contre déplacement continu.** Deux familles connues et très différentes ; le déplacement continu est plus naturel mais plus inconfortable pour certains ; la téléportation est confortable mais coupe le trajet.

**Option 2 : déplacement continu contre déplacement continu avec marche sur place.** Plus proche, mais la marche sur place est difficile à reproduire sans casque.

**Choix : option 1 (proposé, à valider par l'équipe).**

**Raison.** Les deux sont faisables au clavier ou à la souris dans le simulateur, et elles s'opposent sur ce que le sujet cherche à mesurer : le temps d'évacuation et les contacts avec les obstacles.
