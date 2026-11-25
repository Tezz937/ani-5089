#include <iostream>
#include <string>

int main() {
    int nombreTrames = 0;
    if (!(std::cin >> nombreTrames)) {
        return 0;
    }

    int refusees = 0;
    int averties = 0;

    for (int i = 0; i < nombreTrames; ++i) {
        std::string nom;
        int commencee = 0;
        int rendu = 0;
        int gauche = 0;
        int droite = 0;
        std::cin >> nom >> commencee >> rendu >> gauche >> droite;

        std::string verdict;
        if (commencee == 0) {
            verdict = "REFUSEE";
            ++refusees;
        } else if (rendu == 0) {
            verdict = (gauche == 0 && droite == 0) ? "OK" : "COUCHE SANS RENDU";
        } else if (gauche != 0 && droite != 0) {
            verdict = "OK";
        } else if (gauche == 0 && droite == 0) {
            verdict = "SOUMISSION VIDE";
        } else if (gauche == 0) {
            verdict = "OEIL NOIR G";
        } else {
            verdict = "OEIL NOIR D";
        }

        if (verdict != "OK" && verdict != "REFUSEE") {
            ++averties;
        }
        std::cout << nom << ' ' << verdict << '\n';
    }

    std::cout << "REFUSEES " << refusees << '\n';
    std::cout << "AVERTIES " << averties << '\n';
    return 0;
}
