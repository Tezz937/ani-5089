// Debit reseau d'une salle partagee : on envoie des poses, pas des images.
#include <iostream>
#include <string>

int main() {
    long long octetsPose = 0, poses = 0, entete = 0;
    std::cin >> octetsPose >> poses >> entete;
    const long long poids = octetsPose * poses + entete;  // calcule une seule fois
    int n = 0;
    std::cin >> n;
    long long maximum = 0, minimum = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long personnes = 0, cadence = 0;
        std::cin >> nom >> personnes >> cadence;
        const long long debit = poids * personnes * cadence;  // octets par seconde
        const long long centiemes = debit * 100 / 1024;       // on multiplie avant de diviser
        std::cout << nom << ' ' << poids << ' ' << debit << ' ' << centiemes << '\n';
        if (i == 0 || debit > maximum) maximum = debit;
        if (i == 0 || debit < minimum) minimum = debit;
    }
    const long long rapport = (n == 0 || minimum == 0) ? 0 : maximum * 100 / minimum;
    std::cout << "MAXIMUM " << (n == 0 ? 0 : maximum) << '\n';
    std::cout << "RAPPORT " << rapport << '\n';
    return 0;
}
