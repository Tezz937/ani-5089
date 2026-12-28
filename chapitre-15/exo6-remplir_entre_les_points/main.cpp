// Interpole une position entre les paquets recus : on recoit rarement, on affiche souvent.
#include <iostream>
#include <vector>

int main() {
    long long images = 0;
    int n = 0;
    std::cin >> images >> n;
    std::vector<long long> positions(n);
    for (long long &p : positions) std::cin >> p;

    long long numero = 0, saut = 0;
    for (int k = 0; k + 1 < n; ++k) {
        const long long depart = positions[k], arrivee = positions[k + 1];
        const long long ecart = arrivee > depart ? arrivee - depart : depart - arrivee;
        if (ecart > saut) saut = ecart;
        for (long long i = 0; i < images; ++i) {
            const long long fraction = i * 1000 / images;
            const long long position = depart + (arrivee - depart) * i / images;  // on multiplie avant de diviser
            std::cout << numero++ << ' ' << fraction << ' ' << position << '\n';
        }
    }
    if (n >= 1) std::cout << numero++ << " 1000 " << positions[n - 1] << '\n';  // la ligne finale, une seule fois
    std::cout << "IMAGES " << numero << '\n';
    std::cout << "SAUT " << saut << '\n';
    return 0;
}
