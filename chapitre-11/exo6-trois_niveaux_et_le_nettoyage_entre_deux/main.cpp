// Exo 6 : descendre la pile de replis CASQUE -> CARTE -> LOGICIEL, reperer les etats hybrides.
#include <iostream>
#include <string>

int main() {
    int n = 0;
    std::cin >> n;
    int casques = 0, hybrides = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        int niveau[3] = {0, 0, 0};
        int nettoie = 0;
        std::cin >> nom >> niveau[0] >> niveau[1] >> niveau[2] >> nettoie;
        const char *noms[3] = {"CASQUE", "CARTE", "LOGICIEL"};
        int descentes = 3;  // si rien n'aboutit : les trois niveaux ont ete essayes
        const char *retenu = "AUCUN";
        for (int k = 0; k < 3; ++k) {
            if (niveau[k] == 1) {
                retenu = noms[k];
                descentes = k;  // niveaux essayes en vain avant celui-ci
                break;
            }
        }
        if (descentes == 0) ++casques;
        const bool hybride = descentes >= 1 && nettoie == 0;
        if (hybride) ++hybrides;
        std::cout << nom << ' ' << retenu << ' ' << descentes << ' ' << (hybride ? "HYBRIDE" : "PROPRE") << '\n';
    }
    std::cout << "CASQUES " << casques << '\n';
    std::cout << "HYBRIDES " << hybrides << '\n';
    return 0;
}
