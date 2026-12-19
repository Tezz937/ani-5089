// Un panneau qu'on lit vraiment : un panneau de texte ancre au monde, dont la hauteur de lettre est
// CALCULEE par la regle « distance / 57 » (une lettre lisible occupe environ un degre), pas posee en dur.
//
// Programme complet pour le simulateur du kit R3D 1.1.0 (il remplace src/main.cpp de l'exemple
// MonProjetVR ; la boucle XR et la projection viennent de cet exemple, voir CREDITS.md).
//
// Mode capture : la variable NK_UN_OEIL=1 dessine l'oeil GAUCHE seul sur toute la fenetre, pour que la capture
// montre ce que voit un oeil, et non les deux yeux cote a cote.
//   NK_XR_SIM_FOV="-23,23,23,-23"   champ de l'oeil gauche : 960 pixels sur 46 degres, soit environ la
//                                   densite d'un Quest 2 (21 pixels par degre) ; sans lui, la densite du
//                                   simulateur est bien plus faible et tout parait illisible.
//   NK_XR_SIM_POSE="0,0,0,1.7,D"    tete fixe a D metres du panneau (le panneau est a l'origine).
// Le programme ecrit dans le journal la densite mesuree et la hauteur de lettre en pixels.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"
#include "NKXR/NKXR.h"

#ifdef DrawText
#undef DrawText
#endif

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "Panneau"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	struct Moitie {
		float32 x, y, l, h;
	};
	constexpr float32 kProche = 0.05f;

	NkVec3f VersOeil(const nkxr::NkXrView &vue, const NkVec3f &monde) {
		return vue.orientation.Conjugate() * (monde - vue.position);
	}

	NkVec2f Projeter(const nkxr::NkXrView &vue, const Moitie &p, const NkVec3f &local) {
		const float32 tx = local.x / -local.z;
		const float32 ty = local.y / -local.z;
		const float32 gauche = math::NkTan(vue.fov.angleLeft), droite = math::NkTan(vue.fov.angleRight);
		const float32 haut = math::NkTan(vue.fov.angleUp), bas = math::NkTan(vue.fov.angleDown);
		return { p.x + (tx - gauche) / (droite - gauche) * p.l, p.y + (haut - ty) / (haut - bas) * p.h };
	}

	// Pixels dans un metre perpendiculaire a l'axe de l'oeil, a la profondeur donnee.
	float32 PixelsParMetre(const nkxr::NkXrView &vue, const Moitie &p, float32 profondeur) {
		const float32 largeurTan = math::NkTan(vue.fov.angleRight) - math::NkTan(vue.fov.angleLeft);
		return p.l / (largeurTan * profondeur);
	}

	// Densite angulaire mesuree : pixels par degre au centre de l'image.
	float32 DensiteAngulaire(const nkxr::NkXrView &vue, const Moitie &p) {
		const float32 rad = std::atan(math::NkTan(vue.fov.angleRight)) - std::atan(math::NkTan(vue.fov.angleLeft));
		return p.l / (rad * 57.29578f);
	}

	const char *Verdict(float32 pixels) {
		if (pixels >= 20.f) return "LISIBLE";
		if (pixels >= 10.f) return "PENIBLE";
		return "ILLISIBLE";
	}

} // namespace

int nkmain(const NkEntryState &) {
	const bool unOeil = std::getenv("NK_UN_OEIL") != nullptr;

	NkWindowConfig cfg;
	cfg.title = "Panneau (oeil gauche)";
	cfg.width = unOeil ? 960 : 1920;
	cfg.height = 960;
	cfg.centered = true;
	cfg.vsync = true;
	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) return 1;

	nkxr::NkXrSessionDesc xd;
	xd.window = &fenetre;
	nkxr::NkXrApplyEnvOverrides(xd);
	nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xd);
	if (session == nullptr) return 2;

	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;
	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
	if (device == nullptr) {
		nkxr::NkXrSession::Destroy(session);
		return 3;
	}
	NkRenderer *rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
	if (rEcran == nullptr || !rEcran->Initialize()) {
		nkxr::NkXrSession::Destroy(session);
		NkDeviceFactory::Destroy(device);
		return 4;
	}

	// ---- Le panneau --------------------------------------------------------------------------
	// La hauteur de lettre vient de la regle du chapitre, appliquee a la distance de conception
	// (1,5 m, le bon defaut) : hauteur = distance / 57. Elle est ensuite GARDEE pour les trois
	// distances de la capture (0,75 m, 1,5 m, 3 m).
	const float32 distanceConception = 1.5f;                       // en metres
	const float32 hauteurLettre = distanceConception / 57.f;       // en metres : environ 26 mm
	const char *lignes[3] = { "SORTIE", "PORTE VERTE A DROITE", "ECOUTE L'ALARME" };
	int32 nCaracteres = 0, plusLongue = 0;
	for (const char *l : lignes) {
		const int32 n = (int32)std::string(l).size();
		nCaracteres += n;
		if (n > plusLongue) plusLongue = n;
	}
	// Le panneau tient en 100 caracteres ou moins (cible : une quarantaine).
	const float32 largeurM = (float32)plusLongue * hauteurLettre * 0.65f + 4.f * hauteurLettre;
	const float32 hauteurM = 3.f * hauteurLettre * 1.4f + 2.f * hauteurLettre;
	const NkVec3f centre = { 0.f, 1.7f, 0.f };  // ancre au monde, a hauteur des yeux

	logger.Infof("[panneau] %d caracteres (max 100), hauteur de lettre calculee : %.1f mm (= %.2f m / 57)\n",
				 nCaracteres, hauteurLettre * 1000.f, distanceConception);

	Moitie moitie = { 0.f, 0.f, (float32)devInit.width * (unOeil ? 1.f : 0.5f), (float32)devInit.height };
	nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
	bool tourne = true, rapporte = false;
	uint64 image = 0;
	while (tourne && fenetre.IsOpen()) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
		}
		nkxr::NkXrEvent xe;
		while (session->PollEvent(xe)) {
			if (xe.type == nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
				xe.state == nkxr::NkXrSessionState::NK_XR_STATE_READY)
				session->Begin();
		}
		if (!tourne) break;

		bool vuesOk = false;
		nkxr::NkXrFrameState fs;
		const bool xrImage = session->WaitFrame(fs);
		if (xrImage) {
			session->BeginFrame();
			const nkxr::NkXrSpace scene(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
			vuesOk = session->LocateViews(scene, fs.predictedDisplayTime, vues);
		}

		if (rEcran->BeginFrame()) {
			if (auto *r2d = rEcran->GetRender2D()) {
				r2d->FillRect({ 0.f, 0.f, (float32)devInit.width, (float32)devInit.height }, { 0.06f, 0.07f, 0.10f, 1.f });
				if (vuesOk) {
					const nkxr::NkXrView &v = vues[0];
					const NkVec3f local = VersOeil(v, centre);
					if (local.z <= -kProche) {
						const float32 profondeur = -local.z;
						const float32 ppm = PixelsParMetre(v, moitie, profondeur);
						const float32 pixels = hauteurLettre * ppm;
						if (!rapporte && image > 5) {
							const float32 dens = DensiteAngulaire(v, moitie);
							logger.Infof("[panneau] densite mesuree : %.1f pixels par degre\n", dens);
							logger.Infof("[panneau] distance %.2f m : lettre de %.0f mm = %.1f pixels -> %s\n", profondeur,
										 hauteurLettre * 1000.f, pixels, Verdict(pixels));
							const float32 trois[3] = { 0.75f, 1.5f, 3.f };
							for (float32 d : trois) {
								const float32 px = hauteurLettre * PixelsParMetre(v, moitie, d);
								logger.Infof("[panneau] prevu a %.2f m : %.1f pixels -> %s\n", d, px, Verdict(px));
							}
							rapporte = true;
						}
						const NkVec2f c = Projeter(v, moitie, local);
						const float32 L = largeurM * ppm, H = hauteurM * ppm;
						const NkRectF r = { c.x - L * 0.5f, c.y - H * 0.5f, L, H };
						r2d->FillRoundRect(r, { 0.04f, 0.05f, 0.08f, 0.95f }, 4.f);
						r2d->DrawRect(r, { 0.95f, 0.80f, 0.30f, 1.f }, 1.f);
						if (auto *texte = rEcran->GetTextRenderer()) {
							const NkFontHandle police = texte->GetDefaultFont();
							const float32 pas = hauteurLettre * 1.4f * ppm;  // interligne
							for (int32 i = 0; i < 3; ++i) {
								texte->DrawText({ r.x + 2.f * hauteurLettre * ppm, r.y + hauteurLettre * ppm + (float32)i * pas },
												lignes[i], police, pixels, 0xFFFFFFFF);
							}
						}
					}
				}
			}
			rEcran->Present();
			rEcran->EndFrame();
		}
		if (xrImage) {
			nkxr::NkXrFrameEndInfo fe;
			fe.displayTime = fs.predictedDisplayTime;
			session->EndFrame(fe);
		}
		++image;
	}
	nkxr::NkXrSession::Destroy(session);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
