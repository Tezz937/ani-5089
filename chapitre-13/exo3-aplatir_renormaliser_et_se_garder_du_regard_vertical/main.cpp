#include <iostream>
#include <string>

// Plus grand entier r tel que r * r <= v.
static long long racineEntiere(long long v) {
    if (v <= 0) return 0;
    long long r = 0;
    while ((r + 1) * (r + 1) <= v) {
        ++r;
    }
    return r;
}

int main() {
    int n = 0;
    std::cin >> n;
    int verticaux = 0;
    int utilisables = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long x = 0, y = 0, z = 0;
        std::cin >> nom >> x >> y >> z;
        (void)y; // aplatissement : la composante verticale est mise a zero
        const long long longueur = racineEntiere(x * x + z * z);
        if (longueur <= 100) {
            ++verticaux;
            std::cout << nom << " REGARD VERTICAL\n";
            continue;
        }
        ++utilisables;
        const long long ax = x * 1000 / longueur;
        const long long az = z * 1000 / longueur;
        const long long dx = -az;
        const long long dz = ax;
        std::cout << nom << ' ' << ax << ' ' << az << ' ' << dx << ' ' << dz << '\n';
    }
    std::cout << "VERTICAUX " << verticaux << '\n';
    std::cout << "UTILISABLES " << utilisables << '\n';
    return 0;
}
