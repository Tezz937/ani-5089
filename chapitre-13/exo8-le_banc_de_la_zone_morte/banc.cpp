// Banc de la zone morte : zone 0,15 ; vitesse maximale 2,5 m/s ; six valeurs de manche.
// Colonnes : manche, vitesse seuillee, vitesse retiree (en metres par seconde).
#include <cstdio>
#include "manche.h"

int main() {
    const float zone = 0.15f;
    const float vitesseMax = 2.5f;
    const float valeurs[6] = {0.00f, 0.08f, 0.15f, 0.30f, 0.60f, 1.00f};
    for (float v : valeurs) {
        std::printf("%.2f %.3f %.3f\n", v, vitesseSeuillee(v, zone, vitesseMax),
                    vitesseRetiree(v, zone, vitesseMax));
    }
    return 0;
}
