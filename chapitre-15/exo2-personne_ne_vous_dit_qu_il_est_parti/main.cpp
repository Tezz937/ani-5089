// Liste des hotes visibles a partir de leurs balises : l'age decide, personne ne dit qu'il est parti.
#include <iostream>
#include <map>
#include <string>
#include <vector>

int main() {
    long long peremption = 0;
    int h = 0;
    std::cin >> peremption >> h;
    std::vector<std::string> noms(h);
    for (std::string &nom : noms) std::cin >> nom;
    std::map<std::string, long long> derniere;  // seulement pour les hotes declares
    int b = 0;
    std::cin >> b;
    for (int i = 0; i < b; ++i) {
        long long instant = 0;
        std::string hote;
        std::cin >> instant >> hote;
        bool connu = false;
        for (const std::string &nom : noms) if (nom == hote) connu = true;
        if (connu) derniere[hote] = instant;  // on garde la derniere balise, pas la premiere ; hote inconnu : ignore
    }
    long long maintenant = 0;
    std::cin >> maintenant;
    int visibles = 0, perdus = 0;
    for (const std::string &nom : noms) {
        const auto it = derniere.find(nom);
        if (it == derniere.end()) {
            std::cout << nom << " JAMAIS VU\n";  // jamais venu : ni visible, ni perdu
            continue;
        }
        const long long age = maintenant - it->second;
        const bool visible = age <= peremption;  // comparaison large
        std::cout << nom << ' ' << it->second << ' ' << age << ' ' << (visible ? "VISIBLE" : "PERDU") << '\n';
        if (visible) ++visibles; else ++perdus;
    }
    std::cout << "VISIBLES " << visibles << '\n';
    std::cout << "PERDUS " << perdus << '\n';
    return 0;
}
