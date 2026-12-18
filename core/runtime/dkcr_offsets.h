// Country-Box: the main+ offsets and object layouts Returns HD's PC options screen and tools use, per game version (1.0.0 and 1.1.0).
// Both tables come from the two mains and their global-metadata.dat (tools/rhd110/): every function was matched by its IL2CPP
// type, name, parameter count and parameter names (the methods' code pointers come from the code-gen module tables, whose
// per-module counts agree with the metadata), and the field offsets come from the metadata registration's field-offset
// tables. The 1.0.0 column reproduces every constant this code had before (function starts, field and static offsets). The
// four class/barrier addresses were read from the code (get_IsInputEnabled, LevelInfoFindByNameHash, the GC write barrier
// inlined in UIPanelsController.GetAndInitializeChildPanels). The screen size and back buffer entries (fn_screen_size and the
// ones after it) were read from the code the same way; docs/games/DKCRHD.md says how and lists the sites not used.
// Nothing here is game data: addresses and offsets only.
#pragma once
#include <stdint.h>

#include "host.h"

typedef struct {
    uint64_t off_opt_initialize;
    uint64_t off_opt_act_options;   // OptionsUIController.ActivateOptionsPanel()
    uint64_t off_opt_act_options_forced;   // OptionsUIController.ActivateOptionsPanelForced()
    uint64_t off_adapter_act_options;   // IslandHUDOptionsScreenUnityAdapter.ActivateOptionsPanel() (map)
    uint64_t fn_instantiate_parent;   // Object.Instantiate(Object, Transform parent, bool worldSpace)
    uint64_t fn_set_name;   // Object.set_name(string)
    uint64_t fn_get_name;   // Object.get_name()
    uint64_t fn_get_transform;   // Component.get_transform()
    uint64_t fn_get_parent;   // Transform.get_parent()
    uint64_t fn_child_count;   // Transform.get_childCount()
    uint64_t fn_get_child;   // Transform.GetChild(int)
    uint64_t fn_get_gameobject;   // Component.get_gameObject()
    uint64_t fn_active_self;   // GameObject.get_activeSelf()
    uint64_t fn_local_pos;   // Transform.get_localPosition_Injected(out Vector3)
    uint64_t fn_local_scale;   // Transform.get_localScale_Injected(out Vector3)
    uint64_t fn_anchored_pos;   // RectTransform.get_anchoredPosition_Injected(out Vector2)
    uint64_t fn_set_anchored_pos;   // RectTransform.set_anchoredPosition_Injected(ref Vector2)
    uint64_t fn_in_children;   // Component.GetComponentInChildren(Type, bool includeInactive)
    uint64_t fn_type_from_handle;   // Type.GetTypeFromHandle(RuntimeTypeHandle)
    uint64_t fn_alloc_string;   // String.FastAllocateString(int)
    uint64_t fn_tmp_get_text;   // TMP_Text.get_text()
    uint64_t fn_lt_set_text;   // LocalizationTarget.SetNonTranslationText(string)
    uint64_t fn_nav_add_button;   // UINavPanel.AddButton(UIButton)
    uint64_t off_nav_activate_src;   // UINavPanel.Activate(UIInputSource)
    uint64_t off_nav_activate;   // UINavPanel.Activate()
    uint64_t fn_button_show;   // UIButton.AnimatedButtonShow()
    uint64_t fn_get_on_click;   // Button.get_onClick()
    uint64_t fn_set_on_click;   // Button.set_onClick(ButtonClickedEvent)
    uint64_t fn_button_reset;   // UIButton.ResetState(Action)
    uint64_t fn_get_component;   // Component.GetComponent(Type)
    uint64_t off_opt_audio_level;   // OptionsUIController.ChangeAudioLevel(float)
    uint64_t off_opt_audio_hold;   // OptionsUIController.ChangeAudioLevelHold(float)
    uint64_t off_opt_audio_music;   // OptionsUIController.SetAudioTypeMusic()
    uint64_t off_opt_audio_sfx;   // OptionsUIController.SetAudioTypeSFX()
    uint64_t off_opt_act_rumble;   // OptionsUIController.ActivateRumblePanel()
    uint64_t off_opt_act_audio;   // OptionsUIController.ActivateAudioPanel()
    uint64_t fn_find;   // Transform.Find(string path)
    uint64_t fn_set_active;   // GameObject.SetActive(bool)
    uint64_t fn_tmp_set_text;   // TMP_Text.set_text(string)
    uint64_t fn_nav_initialize;   // UINavPanel.Initialize()
    uint64_t fn_nav_current;   // UINavPanel.get_CurrentSelected()
    uint64_t off_opt_act_controls;   // OptionsUIController.ActivateControlsPanel()
    uint64_t off_opt_act_pairing;   // OptionsUIController.ActivatePairingPanel() (the Controls plank)
    uint64_t fn_array_new;   // Array.CreateInstance(Type, int)
    uint64_t fn_array_copy;   // Array.Copy(Array, Array, int)
    uint64_t gc_barrier_on;
    uint64_t gc_cards;
    uint64_t off_nav_deactivate_panel;   // UINavPanel.DeactivatePanel()
    uint64_t off_nav_deactivate;   // UINavPanel.Deactivate()
    uint64_t off_panels_deactivate;   // UIPanelsController.DeactivatePanel(bool, int)
    uint64_t off_load_scene_tie_wipe;   // SceneLoader.LoadSceneTieWipe(ETransitionType)
    uint64_t off_map_launch_level;   // CMapManager.LaunchLevel(IScriptObject areaNodeId, ERestartMode)
    uint64_t off_start_level_summary;
    uint64_t off_cant_be_killed;   // UnityToolbox.CheatsData.get_PlayerCantBeKilled()
    uint64_t off_globals_class;   // metadata slot: Il2CppClass* of dk3ds.Globals (CGameStateSetDesiredWorldId)
    uint64_t off_main_class;   // metadata slot: Il2CppClass* of dk3ds.Main (LevelInfoFindByNameHash)
    uint32_t ind_on_pressed;   // IndependentButtonController.OnPressed
    uint32_t ind_on_press_anim;   // IndependentButtonController.OnStartPressAnimation
    uint32_t class_cctor_done;   // Il2CppClass.cctor_finished
    uint32_t globals_game_state;   // Globals.gpGameState (static)
    uint32_t globals_world;   // Globals.g (static)
    uint32_t game_state_desired;   // GameStateProfileData.mDesiredWorldId
    uint32_t game_state_current;   // GameStateProfileData.mCurrentWorldId
    uint32_t game_state_play_time;   // GameStateProfileData.mTotalPlayTime
    uint32_t main_common_data;   // Main.m_CommonData
    uint64_t fn_screen_size;   // Unity Switch player: fills in the screen's width and height from the operation mode
    uint64_t fn_create_surface;   // GfxDevice::CreateRenderSurface (vtable +0x408 / +0x410): width in w2, height in w3
    uint64_t ret_create_surface;   // the return address of its call that makes the 1920x1080 back buffer surface
    uint64_t ret_window_size[3];   // the return addresses of the three nvnTextureBuilderSetSize2D(1920, 1080) calls for the window
    uint64_t fn_create_texture;   // UnityCWorldTransManagerAdapter.CreateTexture(int width, int height): the loading screen and tie wipe pictures
    uint64_t fn_rt_initialize;   // RenderTexture.Initialize(int width, int height, int depth, ...)
    uint64_t ret_death_texture;   // the return address of its call in TikiDeathTransitionTextureManager.CreateModelsAnimationTexture()
    uint32_t screen_size_arg;   // the argument index of its width pointer (the height pointer follows)
    int injected_native_self;   // the *_Injected icalls take the native pointer (UnityEngine.Object+0x10), not the managed object
} DkcrOff;

static const DkcrOff dkcr_off_100 = {
    .fn_screen_size = 0xf0daacull,
    .screen_size_arg = 0,
    .fn_create_texture = 0x28d61b0ull,
    .fn_rt_initialize = 0x40bb5f0ull,
    .ret_death_texture = 0x21ab860ull,
    .fn_create_surface = 0xcf1f70ull,
    .ret_create_surface = 0xf0bffcull,
    .ret_window_size = {0xf2dc00ull, 0xf2dc9cull, 0xf2de3cull},
    .off_opt_initialize = 0x294ff90ull,
    .off_opt_act_options = 0x2950190ull,
    .off_opt_act_options_forced = 0x29501b0ull,
    .off_adapter_act_options = 0x298c490ull,
    .fn_instantiate_parent = 0x40e1690ull,
    .fn_set_name = 0x40e0980ull,
    .fn_get_name = 0x40e0840ull,
    .fn_get_transform = 0x40d23d0ull,
    .fn_get_parent = 0x40ea780ull,
    .fn_child_count = 0x40ed590ull,
    .fn_get_child = 0x40edb20ull,
    .fn_get_gameobject = 0x40d2440ull,
    .fn_active_self = 0x40d8640ull,
    .fn_local_pos = 0x40eabe0ull,
    .fn_local_scale = 0x40ebad0ull,
    .fn_anchored_pos = 0x40e9740ull,
    .fn_set_anchored_pos = 0x40e9830ull,
    .fn_in_children = 0x40d2a80ull,
    .fn_type_from_handle = 0x3d1bf80ull,
    .fn_alloc_string = 0x3b79090ull,
    .fn_tmp_get_text = 0x40109b0ull,
    .fn_lt_set_text = 0x27b7750ull,
    .fn_nav_add_button = 0x1ded410ull,
    .off_nav_activate_src = 0x1defb80ull,
    .off_nav_activate = 0x1defcb0ull,
    .fn_button_show = 0x1dec4d0ull,
    .fn_get_on_click = 0x41db8b0ull,
    .fn_set_on_click = 0x41db8c0ull,
    .fn_button_reset = 0x1debb50ull,
    .fn_get_component = 0x40d24b0ull,
    .off_opt_audio_level = 0x2950bd0ull,
    .off_opt_audio_hold = 0x2950a80ull,
    .off_opt_audio_music = 0x2951240ull,
    .off_opt_audio_sfx = 0x2951250ull,
    .off_opt_act_rumble = 0x2950500ull,
    .off_opt_act_audio = 0x29501d0ull,
    .fn_find = 0x40ed750ull,
    .fn_set_active = 0x40d85c0ull,
    .fn_tmp_set_text = 0x4010b40ull,
    .fn_nav_initialize = 0x1ded720ull,
    .fn_nav_current = 0x1ded6f0ull,
    .off_opt_act_controls = 0x29504e0ull,
    .off_opt_act_pairing = 0x2950720ull,
    .fn_array_new = 0x3d33560ull,
    .fn_array_copy = 0x3d335f0ull,
    .gc_barrier_on = 0x570e4f0ull,
    .gc_cards = 0x55424e0ull,
    .off_nav_deactivate_panel = 0x1df2900ull,
    .off_nav_deactivate = 0x1df1400ull,
    .off_panels_deactivate = 0x1df7720ull,
    .off_load_scene_tie_wipe = 0x1f7fcc0ull,
    .off_map_launch_level = 0x26fd260ull,
    .off_start_level_summary = 0x1d4c220ull,
    .off_cant_be_killed = 0x1d887e0ull,
    .off_globals_class = 0x53878e8ull,
    .off_main_class = 0x5388c38ull,
    .ind_on_pressed = 0x68,
    .ind_on_press_anim = 0x70,
    .class_cctor_done = 0xe0,
    .globals_game_state = 0xa48,
    .globals_world = 0xfe8,
    .game_state_desired = 0x60,
    .game_state_current = 0x64,
    .game_state_play_time = 0x4c,
    .main_common_data = 0x50,
    .injected_native_self = 0,
};

static const DkcrOff dkcr_off_110 = {
    .fn_screen_size = 0x1184fa4ull,
    .screen_size_arg = 1,
    .fn_create_texture = 0x2d704e0ull,
    .fn_rt_initialize = 0x5015b60ull,
    .ret_death_texture = 0x25ebb10ull,
    .fn_create_surface = 0xf6d644ull,
    .ret_create_surface = 0x119d674ull,
    .ret_window_size = {0x11c2b8cull, 0x11c2c24ull, 0x11c2dc4ull},
    .off_opt_initialize = 0x2e1ca30ull,
    .off_opt_act_options = 0x2e1cc30ull,
    .off_opt_act_options_forced = 0x2e1cc50ull,
    .off_adapter_act_options = 0x2e4d420ull,
    .fn_instantiate_parent = 0x50465c0ull,
    .fn_set_name = 0x5045550ull,
    .fn_get_name = 0x5045360ull,
    .fn_get_transform = 0x5034570ull,
    .fn_get_parent = 0x50537e0ull,
    .fn_child_count = 0x50570d0ull,
    .fn_get_child = 0x5057d40ull,
    .fn_get_gameobject = 0x5034770ull,
    .fn_active_self = 0x503c840ull,
    .fn_local_pos = 0x5053db0ull,
    .fn_local_scale = 0x5054f20ull,
    .fn_anchored_pos = 0x5052370ull,
    .fn_set_anchored_pos = 0x5052490ull,
    .fn_in_children = 0x50353e0ull,
    .fn_type_from_handle = 0x4b9b440ull,
    .fn_alloc_string = 0x49ef080ull,
    .fn_tmp_get_text = 0x4f47d80ull,
    .fn_lt_set_text = 0x2d9afa0ull,
    .fn_nav_add_button = 0x2256b90ull,
    .off_nav_activate_src = 0x22592b0ull,
    .off_nav_activate = 0x22593e0ull,
    .fn_button_show = 0x22559f0ull,
    .fn_get_on_click = 0x51d5d30ull,
    .fn_set_on_click = 0x51d5d40ull,
    .fn_button_reset = 0x2254fe0ull,
    .fn_get_component = 0x5034970ull,
    .off_opt_audio_level = 0x2e1d670ull,
    .off_opt_audio_hold = 0x2e1d520ull,
    .off_opt_audio_music = 0x2e1dce0ull,
    .off_opt_audio_sfx = 0x2e1dcf0ull,
    .off_opt_act_rumble = 0x2e1cfa0ull,
    .off_opt_act_audio = 0x2e1cc70ull,
    .fn_find = 0x5057790ull,
    .fn_set_active = 0x503c700ull,
    .fn_tmp_set_text = 0x4f47f10ull,
    .fn_nav_initialize = 0x2256e80ull,
    .fn_nav_current = 0x2256e50ull,
    .off_opt_act_controls = 0x2e1cf80ull,
    .off_opt_act_pairing = 0x2e1d1c0ull,
    .fn_array_new = 0x4bb1d00ull,
    .fn_array_copy = 0x4bb1d90ull,
    .gc_barrier_on = 0x6d19d60ull,
    .gc_cards = 0x6b4dd50ull,
    .off_nav_deactivate_panel = 0x225caf0ull,
    .off_nav_deactivate = 0x225b380ull,
    .off_panels_deactivate = 0x22623a0ull,
    .off_load_scene_tie_wipe = 0x2385240ull,
    .off_map_launch_level = 0x2b81f10ull,
    .off_start_level_summary = 0x21b16b0ull,
    .off_cant_be_killed = 0x21f1360ull,
    .off_globals_class = 0x695b2c0ull,
    .off_main_class = 0x695c7e8ull,
    .ind_on_pressed = 0x60,
    .ind_on_press_anim = 0x68,
    .class_cctor_done = 0xe4,
    .globals_game_state = 0xa68,
    .globals_world = 0x1028,
    .game_state_desired = 0x64,
    .game_state_current = 0x68,
    .game_state_play_time = 0x50,
    .main_common_data = 0x60,
    .injected_native_self = 1,
};

// The offsets of the running build, NULL for a version we have none for (the hooks are not installed then).
static inline const DkcrOff *dkcr_off_or_null(void) {
    return rt_game_version == 100 ? &dkcr_off_100 : rt_game_version == 110 ? &dkcr_off_110 : (const DkcrOff *)0;
}
static inline const DkcrOff *dkcr_off(void) {
    return dkcr_off_or_null();   // callers run after the version check in dkcr_options_init / dkcr_tools_init
}
