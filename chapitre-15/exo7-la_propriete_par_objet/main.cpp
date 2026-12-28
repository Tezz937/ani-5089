// Propriete par objet : un seul proprietaire a la fois, seul le proprietaire envoie la position.
#include <iostream>
#include <map>
#include <string>

int main() {
    std::string hote;
    int n = 0;
    std::cin >> hote >> n;
    std::map<std::string, std::string> proprietaire;  // objet -> proprietaire ; un objet libre appartient a l'hote
    int refus = 0;
    for (int i = 1; i <= n; ++i) {
        std::string acteur, action, objet;
        std::cin >> acteur >> action >> objet;
        if (proprietaire.find(objet) == proprietaire.end()) proprietaire[objet] = hote;
        std::string &possede = proprietaire[objet];

        std::string verdict;
        if (action == "SAISIR") {
            if (possede == hote) {            // libre : on l'accorde
                possede = acteur;
                verdict = "ACCORDE";
            } else if (possede == acteur) {
                verdict = "DEJA A VOUS";
                ++refus;
            } else {
                verdict = "TENU PAR " + possede;
                ++refus;
            }
        } else {  // LACHER
            if (possede == acteur) {
                possede = hote;
                verdict = "RENDU";
            } else {
                verdict = "PAS A VOUS";
                ++refus;
            }
        }
        std::cout << i << ' ' << acteur << ' ' << action << ' ' << objet << ' ' << verdict << '\n';
    }
    int libres = 0;
    for (const auto &entree : proprietaire) if (entree.second == hote) ++libres;
    std::cout << "REFUS " << refus << '\n';
    std::cout << "LIBRES " << libres << '\n';
    return 0;
}
