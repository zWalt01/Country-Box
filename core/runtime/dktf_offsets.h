// Country-Box: the main+ offsets Tropical Freeze's hooks use, per game version (1.0.0 and 1.0.2). Both tables come from the
// two mains: every named function was matched by its mangled name, and a mid-function address keeps its distance from the
// function's start (the 1.0.2 functions hooked here are byte-identical to 1.0.0's or differ only in branch targets,
// ADRP and the add/load that pair with it). Two cases have no symbol and were read from the code: ret_visibility (the
// unnamed function after GetCameraFrustumForVisibility, same position) and superguide_got (the GOT slot that
// setup_primary_gamemode loads gAutoSuperGuide's address from). Nothing here is game data: addresses only.
#pragma once
#include <stdint.h>

#include "host.h"

typedef struct {
    uint64_t user_input;   // CScaleformFlashMovieInstance::UserInput(IFlashInputProvider const&)
    uint64_t get_variable;   // Scaleform::GFx::Movie::GetVariable
    uint64_t set_variable;   // Scaleform::GFx::Movie::SetVariable
    uint64_t invoke_fmt;   // Scaleform::GFx::Movie::Invoke
    uint64_t screen_w;   // COsContext::GetScreenWidth
    uint64_t screen_h;   // COsContext::GetScreenHeight
    uint64_t hh_full_w;   // COsContext::GetHandheldFullWidth
    uint64_t hh_full_h;   // COsContext::GetHandheldFullHeight
    uint64_t hh_content_w;   // COsContext::GetHandheldContentWidth
    uint64_t hh_content_h;   // COsContext::GetHandheldContentHeight
    uint64_t build_perspective;   // SProjectionState::BuildPerspective
    uint64_t get_aspect;   // CDisplayManager::GetAspectRatio
    uint64_t ret_update_camera;   // return address in CDisplayManager::UpdateCameraNodes
    uint64_t ret_visibility;   // return address in the unnamed function after GetCameraFrustumForVisibility
    uint64_t setup_primary_gamemode;   // NGameModeSetup::setup_primary_gamemode
    uint64_t superguide_got;   // GOT slot of RProductionFlags::gAutoSuperGuide
    uint64_t movie_continue;   // CMoviePlayer::ContinuePlaying
    uint64_t is_invulnerable;   // CPlayer::IsInvulnerable
    uint64_t remove_hp;   // CPlayer::RemovePlayerHitPoints
    uint64_t apply_kill;   // CPlayer::ApplyKillDamage
    uint64_t prethink;   // CPlayer::PreThink
    uint64_t universe_info;   // CUniverseInfo::GetAreaInfo
    uint64_t desired_world;   // CGameState::SetDesiredWorldId
    uint64_t eol_results;   // CHUDIOWin::ShowEOLResults
    uint64_t script_msg;   // CStateManagerObject::HandleScriptMsg
    uint64_t timer_think;   // CTimerGOC::Think
    uint64_t timer_seq_think;   // CTimerSequenceGOC::Think
    uint64_t cine_cam;   // CCinematicCamera::CCinematicCameraBehavior::Update
    uint64_t anim_cam;   // CAnimatedCameraBehavior::Update
} DktfOff;

static const DktfOff dktf_off_100 = {
    .user_input = 0x659e00ull,
    .get_variable = 0x8b6bc8ull,
    .set_variable = 0x8b6bd8ull,
    .invoke_fmt = 0x8b6c38ull,
    .screen_w = 0x1f62cull,
    .screen_h = 0x1f634ull,
    .hh_full_w = 0x1f63cull,
    .hh_full_h = 0x1f644ull,
    .hh_content_w = 0x1f64cull,
    .hh_content_h = 0x1f654ull,
    .build_perspective = 0x85788ull,
    .get_aspect = 0x2c9bdcull,
    .ret_update_camera = 0x2c9900ull,
    .ret_visibility = 0x2c9f04ull,
    .setup_primary_gamemode = 0x1e6d48ull,
    .superguide_got = 0x1a23708ull,
    .movie_continue = 0x5e86fcull,
    .is_invulnerable = 0x2055e0ull,
    .remove_hp = 0x1fa714ull,
    .apply_kill = 0x1fe3e8ull,
    .prethink = 0x1f88a8ull,
    .universe_info = 0x280d40ull,
    .desired_world = 0x335f4cull,
    .eol_results = 0x33d66cull,
    .script_msg = 0x2cfcd4ull,
    .timer_think = 0x463474ull,
    .timer_seq_think = 0x464628ull,
    .cine_cam = 0x323bf8ull,
    .anim_cam = 0x5c32fcull,
};

static const DktfOff dktf_off_102 = {
    .user_input = 0x659fe8ull,
    .get_variable = 0x8b6db0ull,
    .set_variable = 0x8b6dc0ull,
    .invoke_fmt = 0x8b6e20ull,
    .screen_w = 0x1f62cull,
    .screen_h = 0x1f634ull,
    .hh_full_w = 0x1f63cull,
    .hh_full_h = 0x1f644ull,
    .hh_content_w = 0x1f64cull,
    .hh_content_h = 0x1f654ull,
    .build_perspective = 0x85788ull,
    .get_aspect = 0x2c9bb0ull,
    .ret_update_camera = 0x2c98d4ull,
    .ret_visibility = 0x2c9ed8ull,
    .setup_primary_gamemode = 0x1e6cf0ull,
    .superguide_got = 0x19f3cf0ull,
    .movie_continue = 0x5e88e4ull,
    .is_invulnerable = 0x205588ull,
    .remove_hp = 0x1fa6bcull,
    .apply_kill = 0x1fe390ull,
    .prethink = 0x1f8850ull,
    .universe_info = 0x280d14ull,
    .desired_world = 0x335f20ull,
    .eol_results = 0x33d640ull,
    .script_msg = 0x2cfca8ull,
    .timer_think = 0x46365cull,
    .timer_seq_think = 0x464810ull,
    .cine_cam = 0x323bccull,
    .anim_cam = 0x5c34e4ull,
};

// The offsets of the running build, NULL for a version we have none for (ov_dktf.c refuses those before any hook).
static inline const DktfOff *dktf_off_or_null(void) {
    return rt_game_version == 100 ? &dktf_off_100 : rt_game_version == 102 ? &dktf_off_102 : (const DktfOff *)0;
}
static inline const DktfOff *dktf_off(void) {
    return dktf_off_or_null();   // callers run after dktf_tools_init's version check
}
