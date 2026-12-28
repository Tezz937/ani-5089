// Applique ou jette chaque pose recue selon son numero de trame : un dernier numero applique par expediteur.
#include <iostream>
#include <map>
#include <string>

int main() {
    int n = 0;
    std::cin >> n;
    std::map<std::string, long long> dernier;  // un compteur par expediteur, il part de 0
    int appliques = 0, jetes = 0;
    for (int i = 1; i <= n; ++i) {
        std::string expediteur;
        long long numero = 0;
        std::cin >> expediteur >> numero;
        long long &dernierApplique = dernier[expediteur];  // cree a 0 la premiere fois
        const bool applique = numero > dernierApplique;     // strictement superieur
        if (applique) {
            dernierApplique = numero;
            ++appliques;
        } else {
            ++jetes;  // un paquet jete ne change pas le dernier numero
        }
        std::cout << i << ' ' << expediteur << ' ' << numero << ' ' << (applique ? "APPLIQUE" : "JETE") << '\n';
    }
    std::cout << "APPLIQUES " << appliques << '\n';
    std::cout << "JETES " << jetes << '\n';
    return 0;
}
