// TrifoolPercent Sacred Realm chain scaffold.
//
// Phase B of docs/cutscene-plan.md -- the Temple-of-Time -> Chamber-of-Sages ->
// Triforce-Room flow. The scenes and cutscenes are not vendored yet; this file lands
// the dormant scaffold so the hooks are ready to wire the moment Fast64 produces
// scenes/ChamberOfSages/ChamberOfSages_scene.c and the WSRCutscene actor is registered.
//
// Shape (mirrors Ending.cpp):
//   * CVAR_TRIFOOL_SACRED_REALM_CHAIN gates every hook; default off so this file is
//     effectively dead code until the assets land.
//   * OnSceneSpawnActors in SCENE_TEMPLE_OF_TIME: a stub that will spawn the
//     WSRCutscene actor once the song-of-sages trigger fires (today it only reads
//     TrifoolBeat_HasLearnedLongOfTime so the reroute key is in place).
//   * OnPlayerUpdate in the Chamber-of-Sages scene: when the cutscene has ended, grant
//     TrifoolBeat_GrantVisitedChamberOfSages and reroute to the Triforce Room entrance
//     (replaces vanilla terminator 82's fade-to-black). Same shape as
//     LeaveTriforceRoomAtCutsceneEnd / LeaveEndingAtCutsceneEnd.
//
// Scene / entrance id notes:
//   * Chamber of the Sages (kenjyanoma): vanilla scene id 0x43. Not referenced by any
//     SCENE_* constant currently in the TrifoolPercent sources, so this file uses the
//     numeric id with a sanity comment -- same tactic Setup.cpp's dev warps use for
//     entrance ids (0x006B etc.). When SoH-side SCENE_CHAMBER_OF_THE_SAGES becomes
//     available in the codebase, swap the numeric for the symbol.
//   * Triforce Room entrance: TrifoolPercent.cpp already uses ENTR_BESITU_0 via
//     SCENE_BESITU; the entrance id used by the dev warp is 0x060C (see Setup.cpp's
//     warp list where Besitu is reached by ENTR_SYOTES_0 and the sub-slot off that).
//     Here we reuse ENTR_BESITU_0 by name so the chain lands at the Triforce Room's
//     canonical entry (header00 cutscene fires), not a secondary spawn.

#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/SohGui/SohMenu.h"
#include "soh/SohGui/SohGui.hpp"
#include "soh/SohGui/UIWidgets.hpp"

extern "C" {
#include "TrifoolPercent.h"
#include "macros.h"
#include "functions.h"
#include "variables.h"
#include "z64save.h"
extern PlayState* gPlayState;
extern SaveContext gSaveContext;
}

#define CVAR_SACRED_REALM_CHAIN_VALUE CVarGetInteger(CVAR_TRIFOOL_SACRED_REALM_CHAIN, 0)

// Frame at which the stripped CS_TERMINATOR(82, 225, 226) in gTrifoolWarpToSacredRealmCS
// would have transitioned to Chamber of the Sages. We fire the C-side warp at the same
// frame (same shape as TriforceRoomCs.c dropping its terminator 81 in favour of
// LeaveTriforceRoomAtCutsceneEnd at TRIFOOL_TRIFORCE_ROOM_CS_EXIT_FRAME).
#define TRIFOOL_WSR_CS_EXIT_FRAME 225

// Rough frame budget before the Chamber-of-Sages cutscene would hand off to the next
// scene. Pulled from the plan's §3.3 note that the cutscene is the chamber's main
// payload; actual value gets re-tuned once the Fast64 export of ChamberOfSages.blend
// is in the repo and we can read CS_END from the generated cutscene data.
#define SACRED_REALM_CS_EXIT_FRAME 300

// One-shot latch for the WSR trigger. Cleared whenever Link leaves Temple of Time so a
// subsequent re-entry can re-fire (e.g. after dev-warping out and back in).
static bool sWSRFiredThisVisit = false;

static bool IsChamberOfSages() {
    return gPlayState != nullptr && gPlayState->sceneNum == SCENE_CHAMBER_OF_THE_SAGES;
}

static bool IsTempleOfTime() {
    return gPlayState != nullptr && gPlayState->sceneNum == SCENE_TEMPLE_OF_TIME;
}

// Phase B §B.3: Warp-to-Sacred-Realm trigger. Upstream Triforce% wired this through a
// WSRCutscene actor spawned at Temple of Time's Master Sword pedestal, whose init fires
// cutsceneTrigger when Link is standing on the pedestal with the sword pulled. Rather
// than porting the actor we watch for the same conditions here and set csCtx.segment
// directly -- the vendored gTrifoolWarpToSacredRealmCS is self-contained now that its
// vanilla-destination terminator has been stripped.
//
// Trigger conditions (all must be true):
//   * scene is Temple of Time
//   * Master Sword has been pulled (EVENTCHKINF_PULLED_MASTER_SWORD_FROM_PEDESTAL)
//   * no cutscene is currently running
//   * no transition is in flight
//   * we haven't already fired this scene visit
static void TriggerWarpToSacredRealm() {
    if (!IsTempleOfTime() || sWSRFiredThisVisit) {
        return;
    }
    if (!GET_EVENTCHKINF(EVENTCHKINF_PULLED_MASTER_SWORD_FROM_PEDESTAL)) {
        return;
    }
    CutsceneContext* csCtx = &gPlayState->csCtx;
    if (csCtx->state != CS_STATE_IDLE || gSaveContext.cutsceneTrigger != 0 ||
        gPlayState->transitionTrigger != TRANS_TRIGGER_OFF) {
        return;
    }
    csCtx->segment = gTrifoolWarpToSacredRealmCS;
    gSaveContext.cutsceneTrigger = 1;
    sWSRFiredThisVisit = true;
}

// Replaces the stripped CS_TERMINATOR(82). Fires at TRIFOOL_WSR_CS_EXIT_FRAME to warp Link
// from Temple of Time to Chamber of the Sages (same scene handoff Triforce% baked in).
// Shape mirrors LeaveTriforceRoomAtCutsceneEnd.
static void LeaveTempleOfTimeAtWSRCutsceneEnd() {
    if (!IsTempleOfTime()) {
        return;
    }
    CutsceneContext* csCtx = &gPlayState->csCtx;
    if (csCtx->state == CS_STATE_IDLE || csCtx->segment != gTrifoolWarpToSacredRealmCS ||
        csCtx->frames < TRIFOOL_WSR_CS_EXIT_FRAME ||
        gPlayState->transitionTrigger != TRANS_TRIGGER_OFF) {
        return;
    }
    gPlayState->nextEntranceIndex = ENTR_CHAMBER_OF_THE_SAGES_0;
    gPlayState->transitionTrigger = TRANS_TRIGGER_START;
    gPlayState->transitionType = TRANS_TYPE_FADE_WHITE;
}

// Phase B §B.6: Chamber-of-Sages exit reroute. When the chamber's cutscene has run its
// course we warp Link to the Triforce Room entrance -- the vanilla terminator case 82
// would have faded to kokiri at this point, which Triforce% replaced wholesale.
static void LeaveChamberOfSagesAtCutsceneEnd() {
    if (!IsChamberOfSages()) {
        return;
    }
    CutsceneContext* csCtx = &gPlayState->csCtx;
    if (csCtx->state == CS_STATE_IDLE || csCtx->frames < SACRED_REALM_CS_EXIT_FRAME ||
        gPlayState->transitionTrigger != TRANS_TRIGGER_OFF) {
        return;
    }
    TrifoolBeat_GrantVisitedChamberOfSages();
    gPlayState->nextEntranceIndex = ENTR_BESITU_0;
    gPlayState->transitionTrigger = TRANS_TRIGGER_START;
    gPlayState->transitionType = TRANS_TYPE_FADE_WHITE;
}

// Suppress vanilla kenjyanoma's sage-medallion handoff cutscene. kenjyanoma has no neutral
// scene layer -- every alt-header plays a specific sage's handoff (0xFFF0 = Saria/Forest,
// 0xFFF1 = Darunia/Fire, etc.) and the main header plays Rauru's awakening. Until the
// Phase B TrifoolPercent Chamber-of-Sages cutscene is vendored (docs/cutscene-plan.md §4),
// entering the chamber would otherwise play whichever vanilla medallion CS the scene
// layer selected. Clear csCtx.segment and the trigger on scene init so the chamber loads
// quietly. Also clears the WSR per-visit latch when Link leaves Temple of Time.
static void SacredRealmChainOnSceneInit(int16_t sceneNum) {
    if (gPlayState == nullptr) {
        return;
    }
    if (sceneNum != SCENE_TEMPLE_OF_TIME) {
        sWSRFiredThisVisit = false;
    }
    if (sceneNum == SCENE_CHAMBER_OF_THE_SAGES) {
        gPlayState->csCtx.segment = nullptr;
        gPlayState->csCtx.state = CS_STATE_IDLE;
        gSaveContext.cutsceneTrigger = 0;
    }
}

static void RegisterTrifoolSacredRealmChain() {
    GameInteractor::Instance->RegisterGameHook<GameInteractor::OnSceneInit>(
        SacredRealmChainOnSceneInit);
    COND_HOOK(OnPlayerUpdate, CVAR_SACRED_REALM_CHAIN_VALUE, TriggerWarpToSacredRealm);
    COND_HOOK(OnPlayerUpdate, CVAR_SACRED_REALM_CHAIN_VALUE, LeaveTempleOfTimeAtWSRCutsceneEnd);
    COND_HOOK(OnPlayerUpdate, CVAR_SACRED_REALM_CHAIN_VALUE, LeaveChamberOfSagesAtCutsceneEnd);
}

static RegisterShipInitFunc sacredRealmChainInitFunc(RegisterTrifoolSacredRealmChain,
                                                    { CVAR_TRIFOOL_SACRED_REALM_CHAIN });

namespace SohGui {
extern std::shared_ptr<SohMenu> mSohMenu;
}

#include "menu/TrifoolMenu.h"

void TrifoolMenu::RegisterSacredRealmChainWidget() {
    WidgetPath path = { "TrifoolPercent", "Cutscenes", SECTION_COLUMN_1 };
    SohGui::mSohMenu->AddWidget(path, "Sacred Realm chain", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_TRIFOOL_SACRED_REALM_CHAIN)
        .Options(UIWidgets::CheckboxOptions().DefaultValue(false).Tooltip(
            "Phase B: Temple-of-Time -> Chamber-of-Sages -> Triforce-Room reroute. "
            "When on: entering Temple of Time with the Master Sword pulled plays the "
            "TrifoolPercent Warp-to-Sacred-Realm cutscene and warps to kenjyanoma; the "
            "chamber (silent today, no cutscene vendored yet) then fades to the Triforce "
            "Room after ~300 frames. Default off because the chamber geometry is still a "
            "vanilla placeholder."));
}

