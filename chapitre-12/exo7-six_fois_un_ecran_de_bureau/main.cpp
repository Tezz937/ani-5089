// Exo 7 : debit de pixels d'un affichage, compare a une reference.
#include <iostream>
#include <string>

int main() {
    long long refL = 0, refH = 0, refYeux = 0, refHz = 0;
    int n = 0;
    std::cin >> refL >> refH >> refYeux >> refHz >> n;
    const long long reference = refL * refH * refYeux * refHz;
    int plusLourds = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long l = 0, h = 0, yeux = 0, hz = 0;
        std::cin >> nom >> l >> h >> yeux >> hz;
        const long long debit = l * h * yeux * hz;  // les quatre facteurs d'abord : on depasse le milliard
        const long long rapport = reference == 0 ? 0 : debit * 100 / reference;
        if (rapport >= 200) ++plusLourds;
        std::cout << nom << ' ' << debit << ' ' << rapport << '\n';
    }
    std::cout << "REFERENCE " << reference << '\n';
    std::cout << "PLUS LOURDS " << plusLourds << '\n';
    return 0;
}
