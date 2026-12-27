// Ce que l'on voit de la salle pour l'instant : le sol, un cube de repere et la porte de sortie.
// Les dimensions viennent de constantes provisoires ; elles seront remplacees par les vraies mesures
// de la salle (docs/PIECE.md) une fois prises sur place.
#pragma once

#include "../interface/Vue.h"

namespace salle {

	// Porte de sortie, dans le plan z = -3 m : 0,90 m de large, 2 m de haut (valeurs provisoires).
	constexpr float32 kPorteX0 = 2.6f, kPorteX1 = 3.5f, kPorteHaut = 2.0f, kPorteZ = -3.0f;

	// Le centre de la porte, ou se trouve la source de l'alarme.
	inline NkVec3f CentrePorte() { return { (kPorteX0 + kPorteX1) * 0.5f, kPorteHaut * 0.5f, kPorteZ }; }

	inline void DessinerPiece(NkRender2D *r2d, const nkxr::NkXrView &vue, const Moitie &p) {
		r2d->FillRect({ p.x, p.y, p.l, p.h }, { 0.06f, 0.07f, 0.10f, 1.f });
		const NkVec4f grille = { 0.30f, 0.32f, 0.38f, 1.f };
		for (int32 i = -4; i <= 4; ++i) {
			const float32 k = (float32)i;
			Segment(r2d, vue, p, { k, 0.f, -8.f }, { k, 0.f, 0.f }, grille);
			Segment(r2d, vue, p, { -4.f, 0.f, k - 4.f }, { 4.f, 0.f, k - 4.f }, grille);
		}
		// Cube de repere d'un metre, a trois metres devant.
		const NkVec4f orange = { 0.95f, 0.60f, 0.20f, 1.f };
		const float32 x0 = -0.5f, x1 = 0.5f, y0 = 0.f, y1 = 1.f, z0 = -3.5f, z1 = -2.5f;
		const NkVec3f c[8] = { { x0, y0, z0 }, { x1, y0, z0 }, { x1, y1, z0 }, { x0, y1, z0 },
							   { x0, y0, z1 }, { x1, y0, z1 }, { x1, y1, z1 }, { x0, y1, z1 } };
		const int32 aretes[12][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 },
									  { 6, 7 }, { 7, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
		for (int32 a = 0; a < 12; ++a) Segment(r2d, vue, p, c[aretes[a][0]], c[aretes[a][1]], orange);
		// La porte de sortie, en vert : c'est la que l'alarme sonne.
		const NkVec4f vert = { 0.25f, 0.85f, 0.45f, 1.f };
		const NkVec3f p00 = { kPorteX0, 0.f, kPorteZ }, p10 = { kPorteX1, 0.f, kPorteZ };
		const NkVec3f p11 = { kPorteX1, kPorteHaut, kPorteZ }, p01 = { kPorteX0, kPorteHaut, kPorteZ };
		Segment(r2d, vue, p, p00, p10, vert, 3.f);
		Segment(r2d, vue, p, p10, p11, vert, 3.f);
		Segment(r2d, vue, p, p11, p01, vert, 3.f);
		Segment(r2d, vue, p, p01, p00, vert, 3.f);
		r2d->DrawRect({ p.x, p.y, p.l, p.h }, { 0.5f, 0.5f, 0.55f, 1.f }, 1.f);
	}

	// Meme dessin que DessinerPiece(), version optimisee (voir OeilPrepare dans Vue.h) : memes lignes, memes
	// couleurs ; seuls changent les calculs faits pour les obtenir.
	inline void DessinerPieceOpt(NkRender2D *r2d, const OeilPrepare &o, const Moitie &p) {
		r2d->FillRect({ p.x, p.y, p.l, p.h }, { 0.06f, 0.07f, 0.10f, 1.f });
		const NkVec4f grille = { 0.30f, 0.32f, 0.38f, 1.f };
		for (int32 i = -4; i <= 4; ++i) {
			const float32 k = (float32)i;
			SegmentLocal(r2d, o, p, VersOeilP(o, { k, 0.f, -8.f }), VersOeilP(o, { k, 0.f, 0.f }), grille);
			SegmentLocal(r2d, o, p, VersOeilP(o, { -4.f, 0.f, k - 4.f }), VersOeilP(o, { 4.f, 0.f, k - 4.f }), grille);
		}
		const NkVec4f orange = { 0.95f, 0.60f, 0.20f, 1.f };
		const float32 x0 = -0.5f, x1 = 0.5f, y0 = 0.f, y1 = 1.f, z0 = -3.5f, z1 = -2.5f;
		const NkVec3f cm[8] = { { x0, y0, z0 }, { x1, y0, z0 }, { x1, y1, z0 }, { x0, y1, z0 },
								{ x0, y0, z1 }, { x1, y0, z1 }, { x1, y1, z1 }, { x0, y1, z1 } };
		NkVec3f c[8];
		for (int32 i = 0; i < 8; ++i) c[i] = VersOeilP(o, cm[i]);  // 8 sommets, pas 24
		const int32 aretes[12][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 },
									  { 6, 7 }, { 7, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
		for (int32 a = 0; a < 12; ++a) SegmentLocal(r2d, o, p, c[aretes[a][0]], c[aretes[a][1]], orange);
		const NkVec4f vert = { 0.25f, 0.85f, 0.45f, 1.f };
		const NkVec3f d[4] = { VersOeilP(o, { kPorteX0, 0.f, kPorteZ }), VersOeilP(o, { kPorteX1, 0.f, kPorteZ }),
							   VersOeilP(o, { kPorteX1, kPorteHaut, kPorteZ }), VersOeilP(o, { kPorteX0, kPorteHaut, kPorteZ }) };
		SegmentLocal(r2d, o, p, d[0], d[1], vert, 3.f);
		SegmentLocal(r2d, o, p, d[1], d[2], vert, 3.f);
		SegmentLocal(r2d, o, p, d[2], d[3], vert, 3.f);
		SegmentLocal(r2d, o, p, d[3], d[0], vert, 3.f);
		r2d->DrawRect({ p.x, p.y, p.l, p.h }, { 0.5f, 0.5f, 0.55f, 1.f }, 1.f);
	}

} // namespace salle
