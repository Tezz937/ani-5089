#include <iostream>
#include <string>

int main() {
    long long rendementRendu = 0;
    long long rendementDeformation = 0;
    long long rendementReprojection = 0;
    long long seuil = 0;
    if (!(std::cin >> rendementRendu >> rendementDeformation
                  >> rendementReprojection >> seuil)) {
        return 0;
    }

    int nombrePanneaux = 0;
    std::cin >> nombrePanneaux;

    int gagnes = 0;
    int perdus = 0;
    for (int i = 0; i < nombrePanneaux; ++i) {
        std::string nom;
        long long pixels = 0;
        std::cin >> nom >> pixels;

        long long hauteurScene = pixels;
        hauteurScene = hauteurScene * rendementRendu / 1000;
        hauteurScene = hauteurScene * rendementDeformation / 1000;
        hauteurScene = hauteurScene * rendementReprojection / 1000;
        const long long hauteurQuad = pixels;

        const bool sceneLisible = hauteurScene >= seuil;
        const bool quadLisible = hauteurQuad >= seuil;
        const char* verdictScene = sceneLisible ? "LISIBLE" : "FLOU";
        const char* verdictQuad = quadLisible ? "LISIBLE" : "FLOU";

        if (!sceneLisible && quadLisible) {
            ++gagnes;
        } else if (sceneLisible && !quadLisible) {
            ++perdus;
        }

        std::cout << nom << ' ' << hauteurScene << ' ' << hauteurQuad << ' '
                  << verdictScene << ' ' << verdictQuad << '\n';
    }

    std::cout << "GAGNES " << gagnes << '\n';
    std::cout << "PERDUS " << perdus << '\n';
    return 0;
}
