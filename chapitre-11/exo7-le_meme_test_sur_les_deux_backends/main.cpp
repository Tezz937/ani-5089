// Exo 7 : comparer les valeurs d'un meme test numerique sur le simulateur et sur le casque.
#include <iostream>
#include <string>

int main() {
    long long tolerance = 0;
    int n = 0;
    std::cin >> tolerance >> n;
    int divergents = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long sim = 0, casque = 0;
        std::cin >> nom >> sim >> casque;
        long long ecart = sim - casque;
        if (ecart < 0) ecart = -ecart;  // valeur absolue : les signes ne changent rien
        const char *verdict = "IDENTIQUE";
        if (ecart > tolerance) verdict = "DIVERGE";
        else if (ecart != 0) verdict = "TOLERE";  // l'ecart nul est traite en premier
        if (ecart > tolerance) ++divergents;
        std::cout << nom << ' ' << ecart << ' ' << verdict << '\n';
    }
    std::cout << "DIVERGENTS " << divergents << '\n';
    std::cout << "PROUVE " << ((n > 0 && divergents == 0) ? 1 : 0) << '\n';
    return 0;
}
