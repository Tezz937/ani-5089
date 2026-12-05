// Exo 3 : lire deux compteurs et une cadence, et dire ou chercher.
// Temps en microsecondes, cadence en centiemes d'images par seconde.
#include <iostream>
#include <string>

int main() {
    long long seuil = 0, cadenceMin = 0;
    int n = 0;
    std::cin >> seuil >> cadenceMin >> n;
    int attentes = 0, saines = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long gpu = 0, cpu = 0, cadence = 0;
        std::cin >> nom >> gpu >> cpu >> cadence;
        const bool gpuGrand = gpu >= seuil;  // comparaison large pour le seuil
        const bool cpuGrand = cpu >= seuil;
        const char *verdict;
        if (gpuGrand && cpuGrand) {
            verdict = gpu >= cpu ? "LES DEUX GPU" : "LES DEUX CPU";  // on commence par le plus grand
        } else if (gpuGrand) {
            verdict = "CARTE";
        } else if (cpuGrand) {
            verdict = "PROCESSEUR";
        } else if (cadence < cadenceMin) {  // comparaison stricte pour la cadence
            verdict = "ATTENTE";
            ++attentes;
        } else {
            verdict = "RIEN A FAIRE";
            ++saines;
        }
        std::cout << nom << ' ' << verdict << '\n';
    }
    std::cout << "ATTENTES " << attentes << '\n';
    std::cout << "SAINES " << saines << '\n';
    return 0;
}
