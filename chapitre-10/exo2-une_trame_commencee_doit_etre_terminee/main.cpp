#include <iostream>
#include <string>

enum class EtatTrame {
    Repos,
    Attendue,
    Commencee
};

int main() {
    int nombreDeGestes = 0;
    if (!(std::cin >> nombreDeGestes)) {
        return 0;
    }

    EtatTrame etat = EtatTrame::Repos;
    int fautes = 0;
    int premierBlocage = 0;

    for (int i = 1; i <= nombreDeGestes; ++i) {
        std::string geste;
        std::cin >> geste;
        std::string verdict = "OK";

        if (geste == "ATTEND") {
            if (etat == EtatTrame::Repos) {
                etat = EtatTrame::Attendue;
            } else if (etat == EtatTrame::Attendue) {
                verdict = "DEJA ATTENDUE";
            } else {
                verdict = "TRAME EN COURS";
                if (premierBlocage == 0) {
                    premierBlocage = i;
                }
            }
        } else if (geste == "COMMENCE") {
            if (etat == EtatTrame::Attendue) {
                etat = EtatTrame::Commencee;
            } else if (etat == EtatTrame::Repos) {
                verdict = "PAS ATTENDUE";
            } else {
                verdict = "DEJA COMMENCEE";
            }
        } else if (geste == "FINIT") {
            if (etat == EtatTrame::Commencee) {
                etat = EtatTrame::Repos;
            } else {
                verdict = "PAS COMMENCEE";
            }
        }

        if (verdict != "OK") {
            ++fautes;
        }
        std::cout << i << ' ' << geste << ' ' << verdict << '\n';
    }

    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "BLOQUE " << premierBlocage << '\n';
    return 0;
}
