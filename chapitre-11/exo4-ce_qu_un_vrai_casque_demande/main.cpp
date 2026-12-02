// Exo 4 : echelle de rendu (en milliemes) et nombre de pixels pour les deux yeux.
#include <iostream>
#include <string>

int main() {
    long long echelle = 0, budget = 0;
    int n = 0;
    std::cin >> echelle >> budget >> n;
    int tiennent = 0;
    long long economises = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0, hauteur = 0;
        std::cin >> nom >> largeur >> hauteur;
        // chaque dimension est tronquee separement, puis on double pour les deux yeux
        const long long l = largeur * echelle / 1000;
        const long long h = hauteur * echelle / 1000;
        const long long total = l * h * 2;
        const long long plein = largeur * hauteur * 2;  // total a l'echelle 1000
        const bool tient = total <= budget;
        if (tient) ++tiennent;
        economises += plein - total;  // meme pour un casque qui depasse
        std::cout << nom << ' ' << l << ' ' << h << ' ' << total << ' ' << (tient ? "TIENT" : "DEPASSE") << '\n';
    }
    std::cout << "TIENNENT " << tiennent << '\n';
    std::cout << "ECONOMISES " << economises << '\n';
    return 0;
}
