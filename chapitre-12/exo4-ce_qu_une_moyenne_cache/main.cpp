// Exo 4 : cinq nombres au lieu d'un, sur une serie de durees d'image (microsecondes).
#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    long long budget = 0;
    int n = 0;
    std::cin >> budget >> n;
    std::vector<long long> durees(n > 0 ? n : 0);
    for (long long &d : durees) std::cin >> d;

    long long moyenne = 0, mediane = 0, maximum = 0;
    int depassements = 0, pireSuite = 0;
    if (!durees.empty()) {
        long long somme = 0;
        int suite = 0;
        for (long long d : durees) {
            somme += d;
            maximum = std::max(maximum, d);
            if (d > budget) {  // comparaison stricte : pile au budget ne depasse pas
                ++depassements;
                ++suite;
                pireSuite = std::max(pireSuite, suite);
            } else {
                suite = 0;
            }
        }
        moyenne = somme / (long long)durees.size();
        std::vector<long long> triees = durees;  // on trie une copie : l'ordre de lecture sert a la suite
        std::sort(triees.begin(), triees.end());
        const size_t m = triees.size();
        mediane = (m % 2 == 1) ? triees[m / 2] : (triees[m / 2 - 1] + triees[m / 2]) / 2;
    }
    std::cout << "MOYENNE " << moyenne << '\n';
    std::cout << "MEDIANE " << mediane << '\n';
    std::cout << "MAXIMUM " << maximum << '\n';
    std::cout << "DEPASSEMENTS " << depassements << '\n';
    std::cout << "PIRE SUITE " << pireSuite << '\n';
    return 0;
}
