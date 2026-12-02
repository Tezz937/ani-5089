// Exo 1 : par quel chemin le casque a-t-il ete trouve ?
// Ordre fixe : ENV, LOADER, DIRECT, SIM. Le premier qui aboutit est retenu.
// Si rien n'aboutit : AUCUN, et le programme ne demarre pas.
#include <iostream>
#include <string>

int main() {
    int n = 0;
    std::cin >> n;
    int casques = 0, replis = 0, refus = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        int abouti[4] = {0, 0, 0, 0};  // env, loader, direct, sim
        std::cin >> nom >> abouti[0] >> abouti[1] >> abouti[2] >> abouti[3];
        const char *noms[4] = {"ENV", "LOADER", "DIRECT", "SIM"};
        const char *retenu = "AUCUN";
        int rang = -1;
        for (int k = 0; k < 4; ++k) {
            if (abouti[k] == 1) {
                retenu = noms[k];
                rang = k;
                break;  // les chemins suivants ne sont pas essayes
            }
        }
        if (rang >= 0 && rang <= 2) ++casques;
        else if (rang == 3) ++replis;
        else ++refus;
        std::cout << nom << ' ' << retenu << '\n';
    }
    std::cout << "CASQUES " << casques << '\n';
    std::cout << "REPLIS " << replis << '\n';
    std::cout << "REFUS " << refus << '\n';
    return 0;
}
