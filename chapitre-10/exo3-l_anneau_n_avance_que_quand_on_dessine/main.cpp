#include <iostream>

int main() {
    int nombreImages = 0;
    int nombreTrames = 0;
    if (!(std::cin >> nombreImages >> nombreTrames)) {
        return 0;
    }

    int indexImage = 0;
    int rendues = 0;

    for (int trame = 1; trame <= nombreTrames; ++trame) {
        int fautDessiner = 0;
        std::cin >> fautDessiner;

        if (fautDessiner != 0) {
            std::cout << trame << " OUI 1 " << indexImage << '\n';
            if (nombreImages > 0) {
                indexImage = (indexImage + 1) % nombreImages;
            }
            ++rendues;
        } else {
            std::cout << trame << " NON 0 -\n";
        }
    }

    std::cout << "RENDUES " << rendues << '\n';
    std::cout << "FINS " << nombreTrames << '\n';
    return 0;
}
