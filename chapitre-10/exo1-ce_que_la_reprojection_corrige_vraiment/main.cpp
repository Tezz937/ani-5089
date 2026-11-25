#include <cstdlib>
#include <iostream>

int main() {
    int nombreDeCas = 0;
    if (!(std::cin >> nombreDeCas)) {
        return 0;
    }

    int justes = 0;
    int pires = 0;

    for (int i = 0; i < nombreDeCas; ++i) {
        long long rendu = 0;
        long long reel = 0;
        long long soumis = 0;
        std::cin >> rendu >> reel >> soumis;

        const long long sans = rendu - reel;
        const long long avec = rendu - soumis;
        const long long erreurSans = std::llabs(sans);
        const long long erreurAvec = std::llabs(avec);

        const char* verdict = "";
        if (avec == 0) {
            verdict = "JUSTE";
            ++justes;
        } else if (erreurAvec < erreurSans) {
            verdict = "PARTIEL";
        } else if (erreurAvec == erreurSans) {
            verdict = "SANS EFFET";
        } else {
            verdict = "PIRE";
            ++pires;
        }

        std::cout << "SANS " << sans << " AVEC " << avec << ' ' << verdict << '\n';
    }

    std::cout << "JUSTES " << justes << '\n';
    std::cout << "PIRES " << pires << '\n';
    return 0;
}
