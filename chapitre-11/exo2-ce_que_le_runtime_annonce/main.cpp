// Exo 2 : a quelles fonctionnalites renoncer sur ce casque ?
// Une fonctionnalite est DISPONIBLE si son extension est offerte (comparaison exacte).
#include <iostream>
#include <set>
#include <string>

int main() {
    int e = 0;
    std::cin >> e;
    std::set<std::string> offertes;
    for (int i = 0; i < e; ++i) {
        std::string ext;
        std::cin >> ext;
        offertes.insert(ext);
    }
    int f = 0;
    std::cin >> f;
    int renoncees = 0;
    for (int i = 0; i < f; ++i) {
        std::string fonction, ext;
        std::cin >> fonction >> ext;
        const bool dispo = offertes.count(ext) > 0;
        if (!dispo) ++renoncees;
        std::cout << fonction << ' ' << (dispo ? "DISPONIBLE" : "RENONCEE") << '\n';
    }
    // OFFERTES compte les extensions annoncees (lignes lues), pas les fonctionnalites.
    std::cout << "OFFERTES " << e << '\n';
    std::cout << "RENONCEES " << renoncees << '\n';
    return 0;
}
