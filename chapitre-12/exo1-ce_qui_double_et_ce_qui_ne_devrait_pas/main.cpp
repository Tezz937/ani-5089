// Exo 1 : cout d'une trame stereo selon que la boucle est bien ou mal placee.
// Un poste qui depend du point de vue double ; les autres comptent une fois.
#include <iostream>
#include <string>

int main() {
    int n = 0;
    std::cin >> n;
    long long mono = 0, stereo = 0;
    for (int i = 0; i < n; ++i) {
        std::string poste;
        long long cout_us = 0;
        int depend = 0;
        std::cin >> poste >> cout_us >> depend;
        const long long bien = depend == 1 ? cout_us * 2 : cout_us;
        mono += cout_us;
        stereo += bien;
        std::cout << poste << ' ' << bien << '\n';
    }
    const long long fautif = mono * 2;  // la boucle ecrite autour de tout double tout
    std::cout << "MONO " << mono << '\n';
    std::cout << "STEREO " << stereo << '\n';
    std::cout << "FAUTIF " << fautif << '\n';
    std::cout << "GASPILLE " << fautif - stereo << '\n';
    return 0;
}
