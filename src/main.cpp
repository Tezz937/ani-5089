// SalleEvacuation (VR-31, « La salle de classe a evacuer »), etat du jalon 3 :
//   - un panneau de texte ancre dans la salle, lisible, qui grossit quand on s'approche ;
//   - une alarme spatialisee (HRTF) placee sur la porte de sortie, que l'on entend glisser quand on
//     tourne la tete.
// Squelette de boucle repris de l'exemple MonProjetVR du kit R3D 1.1.0 (voir CREDITS.md).
//
// Arguments : --images N   s'arrete seul apres N images ; --sans-son   coupe l'alarme.
//   Jalon 4 : --mesure ecrit une ligne dans mesures-s4.txt (chrono du dessin) ; --mono ne dessine que l'oeil
//   gauche (reference sans stereo) ; --optimise emploie la version optimisee du dessin de la salle.
// Variables : NK_XR_SIM_POSE="lacet,tangage,x,y,z" fige la tete ; NK_GFX_BACKEND choisit l'API.

#include <cstdio>

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKXR/NKXR.h"

#include "interaction/SonPlace.h"
#include "interface/Mesure.h"
#include "interface/PanneauTexte.h"
#include "piece/Piece.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "SalleEvacuation"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	uint64 LireImages(const NkEntryState &state) {
		for (usize i = 0; i + 1 < state.args.Size(); ++i) {
			uint64 n = 0;
			if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n)) return n;
		}
		return 0;
	}

	bool OptionPresente(const NkEntryState &state, const char *nom) {
		for (usize i = 0; i < state.args.Size(); ++i) {
			if (state.args[i] == nom) return true;
		}
		return false;
	}

} // namespace

int nkmain(const NkEntryState &state) {
	const uint64 imagesMax = LireImages(state);
	const bool mesure = OptionPresente(state, "--mesure");
	const bool mono = OptionPresente(state, "--mono");
	const bool optimise = OptionPresente(state, "--optimise");
	constexpr uint64 kChauffe = 60;  // images ignorees au debut de la mesure
	salle::Releve releveDessin, releveImage;
	salle::Chrono chronoDessin, chronoImage;
	const char *apiNom = "?";

	NkWindowConfig cfg;
	cfg.title = "SalleEvacuation";
	cfg.width = 960;
	cfg.height = 480;
	cfg.centered = true;
	cfg.vsync = true;
	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) {
		logger.Errorf("[SalleEvacuation] la fenetre n'a pas pu s'ouvrir\n");
		return 1;
	}

	nkxr::NkXrSessionDesc xd;
	xd.window = &fenetre;
	nkxr::NkXrApplyEnvOverrides(xd);
	nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xd);
	if (session == nullptr) {
		logger.Errorf("[SalleEvacuation] la session XR a ete refusee\n");
		return 2;
	}

	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;
	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
	if (device == nullptr) {
		logger.Errorf("[SalleEvacuation] aucune API graphique disponible\n");
		nkxr::NkXrSession::Destroy(session);
		return 3;
	}
	NkRenderer *rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
	if (rEcran == nullptr || !rEcran->Initialize()) {
		logger.Errorf("[SalleEvacuation] le renderer n'a pas pu s'initialiser\n");
		nkxr::NkXrSession::Destroy(session);
		NkDeviceFactory::Destroy(device);
		return 4;
	}
	apiNom = NkGraphicsApiName(devInit.api);
	logger.Infof("[SalleEvacuation] API graphique : %s ; systeme XR : %s\n", NkGraphicsApiName(devInit.api),
				 session->GetSystemInfo().systemName);

	salle::SonPlace alarme;
	if (!OptionPresente(state, "--sans-son")) alarme.Demarrer(salle::CentrePorte());

	const float32 demi = (float32)devInit.width * 0.5f;
	const salle::Moitie moities[nkxr::NK_XR_EYE_COUNT] = { { 0.f, 0.f, demi, (float32)devInit.height },
														   { demi, 0.f, demi, (float32)devInit.height } };
	// Le panneau : 1,0 m de large, a la distance de lecture (1,5 m) devant l'origine, a hauteur d'yeux ;
	// sa hauteur et la taille de ses lettres sont deduites de la distance de lecture (PanneauTexte.h).
	const salle::PanneauTexte panneau = salle::PanneauPourLignes({ 0.f, 1.7f, -salle::kDistanceLecture }, 1.0f, 4);
	logger.Infof("[SalleEvacuation] panneau : lettres de %.1f mm (distance de lecture %.2f m, 1 degre), cadre %.2f x %.2f m\n",
				 salle::HauteurLettreM(salle::kDistanceLecture) * 1000.f, salle::kDistanceLecture, panneau.largeurM,
				 panneau.hauteurM);

	nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
	uint64 image = 0, vuesLocalisees = 0;
	bool tourne = true;
	while (tourne && fenetre.IsOpen()) {
		chronoImage.Debut();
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
			if (vuesOk) {
				++vuesLocalisees;
				alarme.MettreAJourAuditeur(vues);  // les oreilles suivent la tete
			}
		}

		if (rEcran->BeginFrame()) {
			if (auto *r2d = rEcran->GetRender2D()) {
				// Les lignes du panneau, mises a jour chaque image.
				char l0[64], l1[64], l2[64], l3[64];
				std::snprintf(l0, sizeof l0, "SALLE A EVACUER");
				std::snprintf(l1, sizeof l1, "Sortie : porte verte (a droite)");
				std::snprintf(l2, sizeof l2, "Ecoute l'alarme pour la trouver");
				if (vuesOk) {
					const nkxr::NkXrView &v = vues[0];
					std::snprintf(l3, sizeof l3, "Tete x=%.2f z=%.2f  image %llu", v.position.x, v.position.z,
								  (unsigned long long)image);
				} else {
					std::snprintf(l3, sizeof l3, "Tete : pas de pose");
				}
				const char *lignes[4] = { l0, l1, l2, l3 };

				chronoDessin.Debut();
				const uint32 nbOeils = mono ? 1u : (uint32)nkxr::NK_XR_EYE_COUNT;
				for (uint32 oeil = 0; oeil < nbOeils; ++oeil) {
					if (vuesOk) {
						if (optimise) salle::DessinerPieceOpt(r2d, salle::PreparerOeil(vues[oeil]), moities[oeil]);
						else salle::DessinerPiece(r2d, vues[oeil], moities[oeil]);
						salle::DessinerPanneau(r2d, rEcran->GetTextRenderer(), vues[oeil], moities[oeil], panneau,
											   lignes, 4);
					} else {
						r2d->FillRect({ moities[oeil].x, moities[oeil].y, moities[oeil].l, moities[oeil].h },
									  { 0.2f, 0.05f, 0.05f, 1.f });
					}
				}
				if (mesure && image >= kChauffe && vuesOk) releveDessin.Ajouter(chronoDessin.Fin());
			}
			rEcran->Present(); // Present AVANT EndFrame : Present soumet l'image
			rEcran->EndFrame();
		}

		if (xrImage) {
			nkxr::NkXrFrameEndInfo fe;
			fe.displayTime = fs.predictedDisplayTime;
			session->EndFrame(fe);
		}

		if (mesure && image >= kChauffe) releveImage.Ajouter(chronoImage.Fin());
		++image;
		if (imagesMax != 0 && image >= imagesMax) tourne = false;
	}

	logger.Infof("[SalleEvacuation] %llu images, vues localisees : %llu\n", (unsigned long long)image,
				 (unsigned long long)vuesLocalisees);
	if (mesure) {
		const char *code = optimise ? "optimise" : "de base";
		const bool ecrit = salle::EcrireLigne("mesures-s4.txt", mono ? "mono (oeil gauche)" : "stereo (deux yeux)",
											  code, apiNom, releveDessin, releveImage, (size_t)kChauffe);
		logger.Infof("[SalleEvacuation] mesure : %zu images dessinees, ligne %s dans mesures-s4.txt\n",
					 releveDessin.Taille(), ecrit ? "ecrite" : "NON ECRITE");
	}
	alarme.Arreter();
	nkxr::NkXrSession::Destroy(session);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return vuesLocalisees > 0 ? 0 : 5;
}
