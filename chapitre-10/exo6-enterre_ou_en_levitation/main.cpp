#include <iostream>
#include <string>

int main() {
    long long hauteurYeux = 0;
    int nombreCas = 0;
    if (!(std::cin >> hauteurYeux >> nombreCas)) {
        return 0;
    }

    int decalees = 0;
    for (int i = 0; i < nombreCas; ++i) {
        std::string nom;
        std::string espacePose;
        std::string espaceCouche;
        std::cin >> nom >> espacePose >> espaceCouche;

        long long decalage = 0;
        std::string verdict = "OK";
        if (espacePose == "STAGE" && espaceCouche == "LOCAL") {
            decalage = hauteurYeux;
            verdict = "LEVITATION";
        } else if (espacePose == "LOCAL" && espaceCouche == "STAGE") {
            decalage = -hauteurYeux;
            verdict = "ENTERRE";
        }

        if (verdict != "OK") {
            ++decalees;
        }
        std::cout << nom << ' ' << decalage << ' ' << verdict << '\n';
    }

    std::cout << "DECALEES " << decalees << '\n';
    return 0;
}
