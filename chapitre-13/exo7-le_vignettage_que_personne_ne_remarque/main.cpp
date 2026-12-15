#include <iostream>

int main() {
    long long maxi = 0, duree = 0, pas = 0;
    int n = 0;
    std::cin >> maxi >> duree >> pas >> n;
    long long incr = duree > 0 ? maxi * pas / duree : maxi;
    if (incr < 1 && maxi != 0) incr = 1;
    long long intensite = 0;
    int plein = 0;
    int pleines = 0;
    for (int i = 1; i <= n; ++i) {
        int bouge = 0;
        std::cin >> bouge;
        if (bouge) {
            intensite += incr;
            if (intensite > maxi) intensite = maxi;
        } else {
            intensite -= incr;
            if (intensite < 0) intensite = 0;
        }
        if (intensite == maxi) {
            ++pleines;
            if (plein == 0) plein = i;
        }
        std::cout << i << ' ' << intensite << '\n';
    }
    std::cout << "PLEIN " << plein << '\n';
    std::cout << "PLEINES " << pleines << '\n';
    return 0;
}
