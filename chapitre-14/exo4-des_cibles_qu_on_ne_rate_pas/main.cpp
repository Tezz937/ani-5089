#include <iostream>
#include <string>

int main() {
    long long facteur = 0, reference = 0;
    int n = 0;
    std::cin >> facteur >> reference >> n;
    const long long angleMinimal = facteur * reference;
    int tropPetites = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0, distance = 0;
        std::cin >> nom >> largeur >> distance;
        const long long angle = distance == 0 ? 0 : largeur * 5700 / distance;
        const long long largeurMinimale = angleMinimal * distance / 5700;
        const bool assez = angle >= angleMinimal;
        if (!assez) ++tropPetites;
        std::cout << nom << ' ' << angle << ' ' << largeurMinimale << ' ' << (assez ? "ASSEZ GRANDE" : "TROP PETITE")
                  << '\n';
    }
    std::cout << "TROP PETITES " << tropPetites << '\n';
    std::cout << "MINIMUM ANGLE " << angleMinimal << '\n';
    return 0;
}
