#include "couches.h"

#include <array>
#include <iostream>

int main() {
    constexpr int nombreImages = 3;
    constexpr int nombreTrames = 6;
    const std::array<bool, nombreTrames> doitRendre = {
        true, true, false, false, true, true
    };

    int indexImage = 0;
    int rendues = 0;
    int finsDeTrame = 0;

    std::cout << "IMAGE REND COUCHES INDEX\n";
    for (int numeroTrame = 1; numeroTrame <= nombreTrames; ++numeroTrame) {
        const double angleTete = static_cast<double>(numeroTrame);
        int couchesSoumises = 0;
        int imageUtilisee = -1;

        // La tête tourne d'un degré à chaque trame. Les vues de la couche
        // sont renseignées uniquement lorsque cette trame produit une image.
        if (doitRendre[static_cast<std::size_t>(numeroTrame - 1)]) {
            const CoucheProjection couche = {
                CoucheProjection::Espace::Stage,
                {angleTete},
                {angleTete}
            };
            (void)couche;
            imageUtilisee = indexImage;
            couchesSoumises = 1;
            indexImage = (indexImage + 1) % nombreImages;
            ++rendues;
        }

        std::cout << numeroTrame << ' '
                  << (doitRendre[static_cast<std::size_t>(numeroTrame - 1)] ? 1 : 0)
                  << ' ' << couchesSoumises << ' ';
        if (imageUtilisee >= 0) {
            std::cout << imageUtilisee;
        } else {
            std::cout << '-';
        }
        std::cout << '\n';

        // La fin de trame est toujours appelée, même lorsque rien n'est rendu.
        ++finsDeTrame;
    }

    std::cout << "RENDUES " << rendues << '\n';
    std::cout << "FINS " << finsDeTrame << '\n';
    return 0;
}
