// Exo 5 : predire le temps GPU d'une echelle de rendu, puis chercher la plus grande qui tient.
// Temps en microsecondes, echelles en milliemes.
#include <iostream>
#include <string>

namespace {

long long Pixels(long long largeur, long long hauteur, long long echelle) {
    const long long l = largeur * echelle / 1000;  // chaque dimension est tronquee separement
    const long long h = hauteur * echelle / 1000;
    return l * h;
}

long long TempsGpu(long long fixe, long long pente, long long pixels) {
    return fixe + pente * pixels / 1000000;  // on multiplie avant de diviser
}

}  // namespace

int main() {
    long long fixe = 0, pente = 0, budget = 0;
    int n = 0;
    std::cin >> fixe >> pente >> budget >> n;
    int tiennent = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0, hauteur = 0, echelle = 0;
        std::cin >> nom >> largeur >> hauteur >> echelle;
        const long long pixels = Pixels(largeur, hauteur, echelle);
        const long long temps = TempsGpu(fixe, pente, pixels);
        const bool tient = temps <= budget;
        if (tient) ++tiennent;

        // la plus grande echelle qui tient : multiples de 5 de 200 a 2000, memes dimensions recommandees
        long long meilleure = -1;
        for (long long e = 200; e <= 2000; e += 5) {
            if (TempsGpu(fixe, pente, Pixels(largeur, hauteur, e)) <= budget) meilleure = e;
        }
        std::cout << nom << ' ' << pixels << ' ' << temps << ' ' << (tient ? "TIENT" : "DEPASSE") << ' ';
        if (meilleure < 0) std::cout << "AUCUNE";
        else std::cout << meilleure;
        std::cout << '\n';
    }
    std::cout << "TIENNENT " << tiennent << '\n';
    return 0;
}
