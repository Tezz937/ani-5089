#include <iostream>

int main() {
    long long cran = 0, seuil = 0;
    int n = 0;
    std::cin >> cran >> seuil >> n;
    bool arme = true;
    long long cumul = 0;
    int crans = 0;
    int sansArmement = 0;
    for (int i = 1; i <= n; ++i) {
        long long axe = 0;
        std::cin >> axe;
        const long long absolu = axe < 0 ? -axe : axe;
        long long pivot = 0;
        if (absolu < seuil) {
            arme = true;
        } else {
            ++sansArmement;
            if (arme) {
                pivot = axe < 0 ? -cran : cran;
                arme = false;
            }
        }
        if (pivot != 0) ++crans;
        cumul += pivot;
        std::cout << i << ' ' << axe << ' ' << pivot << ' ' << cumul << '\n';
    }
    std::cout << "CRANS " << crans << '\n';
    std::cout << "SANS ARMEMENT " << sansArmement << '\n';
    return 0;
}
