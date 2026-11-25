#ifndef COUCHES_H
#define COUCHES_H

struct VueProjection {
    double angleTeteDegres;
};

struct CoucheProjection {
    enum class Espace {
        Stage,
        Local
    } espace;
    VueProjection vueGauche;
    VueProjection vueDroite;
};

#endif
