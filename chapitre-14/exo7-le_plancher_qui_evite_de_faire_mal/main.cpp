#include <iostream>
#include <string>

int main() {
    long long minimale = 0;
    int n = 0;
    std::cin >> minimale >> n;
    int planchers = 0;
    int dangereux = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long distance = 0;
        std::cin >> nom >> distance;
        const long long retenue = distance > minimale ? distance : minimale;
        const long long avec = retenue > 0 ? minimale * 1000 / retenue : 0;
        const bool plancher = distance < minimale;
        if (plancher) ++planchers;
        std::string sans;
        if (distance == 0) {
            sans = "INFINI";
            ++dangereux;
        } else {
            const long long g = minimale * 1000 / distance;
            sans = std::to_string(g);
            if (g >= 10000) ++dangereux;
        }
        std::cout << nom << ' ' << avec << ' ' << sans << ' ' << (plancher ? "PLANCHER" : "OK") << '\n';
    }
    std::cout << "PLANCHERS " << planchers << '\n';
    std::cout << "DANGEREUX " << dangereux << '\n';
    return 0;
}
