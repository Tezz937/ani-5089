#include <iostream>
#include <string>

int main() {
    long long densite = 0;
    int n = 0;
    std::cin >> densite >> n;
    int lisibles = 0;
    int illisibles = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long hauteur = 0, distance = 0;
        std::cin >> nom >> hauteur >> distance;
        long long angle = 0, pixels = 0, minimale = 0;
        std::string verdict = "ILLISIBLE";
        if (distance != 0) {
            angle = hauteur * 5700 / distance;
            pixels = densite * angle / 100;
            minimale = distance / 57;
            if (pixels >= 20) {
                verdict = "LISIBLE";
            } else if (pixels >= 10) {
                verdict = "PENIBLE";
            }
        }
        if (verdict == "LISIBLE") ++lisibles;
        if (verdict == "ILLISIBLE") ++illisibles;
        std::cout << nom << ' ' << angle << ' ' << pixels << ' ' << minimale << ' ' << verdict << '\n';
    }
    std::cout << "LISIBLES " << lisibles << '\n';
    std::cout << "ILLISIBLES " << illisibles << '\n';
    return 0;
}
