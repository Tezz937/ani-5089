// Exo 6 : ordres de dessin d'une trame stereo, avec et sans instanciation.
#include <algorithm>
#include <iostream>
#include <string>

int main() {
    int n = 0;
    std::cin >> n;
    long long economises = 0;
    int suspectes = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long objets = 0, groupes = 0, elimines = 0;
        std::cin >> nom >> objets >> groupes >> elimines;
        const long long restants = std::max(0LL, objets - elimines);
        const long long sans = restants * 2;                     // un ordre par objet, par oeil
        const long long employes = std::min(groupes, restants);  // zero quand il ne reste rien
        const long long avec = employes * 2;                     // un ordre par groupe, par oeil
        const bool absentes = elimines == 0;                     // rien d'elimine : boites englobantes suspectes
        if (absentes) ++suspectes;
        economises += sans - avec;
        std::cout << nom << ' ' << restants << ' ' << sans << ' ' << avec << ' ' << (absentes ? "AABB ABSENTES" : "OK")
                  << '\n';
    }
    std::cout << "ECONOMISES " << economises << '\n';
    std::cout << "SUSPECTES " << suspectes << '\n';
    return 0;
}
