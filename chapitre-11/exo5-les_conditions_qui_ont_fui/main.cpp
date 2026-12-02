// Exo 5 : compter les conditions de backend par zone et reperer ou l'abstraction a cede.
#include <iostream>
#include <string>

int main() {
    int n = 0;
    std::cin >> n;
    int fuites = 0;
    long long branches = 0;
    for (int i = 0; i < n; ++i) {
        std::string fichier, zone;
        long long b = 0;
        std::cin >> fichier >> zone >> b;
        branches += b;  // tout compte, quel que soit le verdict
        std::string verdict = "OK";
        if (b > 0) {
            if (zone == "FABRIQUE") {
                if (b > 1) verdict = "TROP";
            } else if (zone == "INIT") {
                if (b > 3) verdict = "TROP";
            } else {  // BOUCLE ou SCENE : aucune condition admise
                verdict = "A FUI";
            }
        }
        if (verdict == "A FUI") ++fuites;
        std::cout << fichier << ' ' << verdict << '\n';
    }
    std::cout << "FUITES " << fuites << '\n';
    std::cout << "BRANCHES " << branches << '\n';
    return 0;
}
