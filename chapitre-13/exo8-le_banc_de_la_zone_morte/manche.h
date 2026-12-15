#pragma once
// Deux traitements de la zone morte d'un manche. Valeurs en unites reelles :
// manche dans [-1, 1], vitesse en metres par seconde.

#include <cmath>

// 1) Seuillage : on ignore les petites valeurs, sans rien retirer.
//    La vitesse saute de 0 a (zone * vitesseMax) des que le seuil est franchi.
inline float vitesseSeuillee(float manche, float zone, float vitesseMax) {
    const float absolue = std::fabs(manche);
    if (absolue < zone) {
        return 0.f;
    }
    return (manche < 0.f ? -1.f : 1.f) * vitesseMax * absolue;
}

// 2) Retrait : on enleve la zone morte puis on remet le reste a l'echelle.
//    La vitesse repart de zero au seuil et rejoint vitesseMax a fond.
inline float vitesseRetiree(float manche, float zone, float vitesseMax) {
    const float absolue = std::fabs(manche);
    if (absolue < zone) {
        return 0.f;
    }
    if (zone >= 1.f) {
        return (manche < 0.f ? -1.f : 1.f) * vitesseMax;
    }
    const float reste = (absolue - zone) / (1.f - zone);
    return (manche < 0.f ? -1.f : 1.f) * vitesseMax * reste;
}
