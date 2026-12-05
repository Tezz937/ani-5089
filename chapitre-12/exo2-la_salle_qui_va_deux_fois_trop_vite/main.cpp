// Exo 2 : ce que devient une position quand le pas de temps est applique une fois par oeil.
// Pas en microsecondes, vitesse en milliemes d'unite par seconde, positions en milliemes.
#include <iostream>
#include <string>

int main() {
    int n = 0;
    std::cin >> n;
    int derives = 0, lents = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long pas = 0, vitesse = 0, trames = 0, yeux = 0;
        std::cin >> nom >> pas >> vitesse >> trames >> yeux;
        // on multiplie avant de diviser : diviser d'abord donnerait zero partout
        const long long juste = vitesse * pas * trames / 1000000;
        const long long fautive = vitesse * pas * trames * yeux / 1000000;
        // le remede naif : diviser le pas par deux (division entiere), puis essayer en mono
        const long long remede = vitesse * (pas / 2) * trames / 1000000;
        if (fautive != juste) ++derives;
        if (remede < juste) ++lents;
        std::cout << nom << ' ' << juste << ' ' << fautive << ' ' << remede << '\n';
    }
    std::cout << "DERIVES " << derives << '\n';
    std::cout << "LENTS " << lents << '\n';
    return 0;
}
