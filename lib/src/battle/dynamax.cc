/*
 * Copyright (C) 2026  David Darras
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "battle/patch/dynamax.h"
#include "core/module.h"

#include "battle/address.h"
#include "battle/constant/listener_source.h"
#include "battle/constant/moment_kind.h"
#include "battle/constant/priority_tier.h"
#include "battle/native/broadcaster.h"
#include "battle/native/controller.h"
#include "battle/native/base_model.h"
#include "battle/native/manager.h"
#include "battle/native/mutation.h"
#include "battle/patch/battle.h"
#include "battle/patch/battle_evolution.h"
#include "battle/patch/terastallize.h"
#include "core/game_function.h"
#include "core/hook.h"
#include "core/memory.h"
#include "pokemon/address.h"
#include "pokemon/patch/species_packs.h"
#include "savedata/native/pokemon_team.h"
#include "core/native/process_manager.h"
#include "renderer/patch/lighting.h"
#include "renderer/native/h3d_model.h"
#include "renderer/patch/skeleton_editor.h"
#include "system/native/controller.h"
#include "system/native/touch_screen.h"
#include "system/native/graphics.h"

namespace battle {

namespace {
/// The numbers of the panes of the three skins of the Dynamax button in the
/// layout (see the Layout module of Gen6 Studio, `FIRST_NEW_PANE` and
/// `NAMES_PER_BUTTON`): ready, bright and off.
constexpr u32 kPaneReady = 138;
constexpr u32 kPaneBright = 142;
constexpr u32 kPaneOff = 146;
/// The same three skins of the Tera button, after the Dynamax ones.
constexpr u32 kTeraPanes = 12;
/// The button blinks between ready and bright: the frames of one skin. After
/// a touch it stays bright until a second touch or the start of Dynamax.
constexpr u32 kBlinkFrames = 10;
/// The area of the button on the touch screen, in pixels: it is the place of
/// the Mega Evolution button of the game. The buttons of the plugin are at the
/// same place, one at a time: L and R choose the one that shows.
constexpr s32 kAreaLeft = 85;
constexpr s32 kAreaWidth = 150;
constexpr s32 kAreaTop = 150;
/// The panes of the Mega Evolution button of the game: the button, its glow,
/// its ring, its sparks, and its touch area.
constexpr u32 kMegaPanes[] = {83, 92, 102, 94, 124, 125};
/// The byte of a pane whose first bit shows it.
constexpr uptr kPaneFlagsOffset = 0xB7;

/// The size of the Pokémon and the HP that Dynamax gives, in 1/1000.
constexpr u32 kGrowth = 10000;
constexpr u32 kHpBoost = 1500;
constexpr s32 kTurns = 3;
constexpr u32 kGrowFrames = 30;
/// The distance of the camera to the middle of the two Pokémon, as a part of the distance between them (in 1/1000), and 60 more.
constexpr u32 kCameraBack = 3200;
/// How far the Pokémon goes back, away from the opponent (a part of the distance between the two, in 1/1000).
constexpr u32 kPushBack = 800;
/// The bones stay inside the skin: the size that they give gets this part more (in 1/1000).
constexpr u32 kSkin = 1250;
/// The farthest place of the camera: farther, the game does not draw the arena. A wider view shows the rest.
constexpr f32 kFarthestCamera = 2600.0f;
/// The half of the picture that the big Pokémon needs, as a part of its height and of the width of the scene (in 1/1000).
constexpr u32 kFrameHeight = 500;
constexpr u32 kFrameWidth = 460;
/// The width of the top screen divided by its height.
constexpr f32 kScreenShape = 400.0f / 240.0f;
/// The place of the camera of the game in the view of the battle.
constexpr uptr kViewCameraOffset = 0x1F4;

/// A bone farther than this from the ground or from the body is not a part of the body.
constexpr f32 kFarthestBone = 4000.0f;

// Offsets in the view of the battle, and in the model of a Pokémon (a
// BaseModel: its scale is at +52 and its "update" byte at +76).
// The sequence of the move choice: 0 while it waits for the player.
constexpr uptr kSequenceOffset = 0x104;
constexpr uptr kModelTableOffset = 0x100;
constexpr u32 kModelCount = 6;
constexpr uptr kModelScaleOffset = 52;
constexpr uptr kModelOffsetOffset = 4; // position (the same numbers as the camera)
constexpr uptr kModelUpdateOffset = 76;
constexpr uptr kModelSpeciesOffset = GAME_CONSTANT(0x138, 0x170);

core::Hook<void(uptr)> select_update_hook;
/// The frames for which the L and R marks still show on the touch screen.
u32 marks_frames = 0;

bool is_requested = false; ///< The player touched the button: the next turn starts Dynamax.
bool is_used = false;
bool is_active = false;    ///< The Pokémon is big now.
bool is_ending = false;    ///< The Pokémon shrinks: Dynamax is over, the animation runs back.
u32 ending_frames = 0;
bool is_hp_normal = true;  ///< The HP are the ones of the game again.
u8 active_uid = 0;         ///< The Pokémon that is big.
s32 turns_left = 0;
bool is_turn_counted = false; ///< This turn already took one turn of Dynamax.
u16 normal_max_hp = 0;
bool is_gigantamax = false; ///< The Pokémon has its Gigantamax form.
bool keeps_size = false;    ///< The model of that form is big already.
u16 normal_form = 0;        ///< The form that it takes again.
u32 frames = 0;            ///< The frames since the start.
f32 normal_scale[3] = {1.0f, 1.0f, 1.0f};
uptr scaled_model = 0;
f32 normal_offset[3] = {0.0f, 0.0f, 0.0f};
f32 push_dir[3] = {0.0f, 0.0f, 0.0f}; ///< The way back of the Pokémon (flat).
f32 push_length = 0.0f;
renderer::H3dModel* big_h3d = nullptr; ///< The 3D model of the big Pokémon.
bool has_camera = false; ///< The camera of the game that Dynamax keeps (frozen).
f32 big_height = 0.0f;   ///< The highest point that the big Pokémon had.
f32 big_reach = 0.0f;    ///< The farthest that it went to the side of its root.
f32 big_root[2] = {0.0f, 0.0f}; ///< The place of its root bone (x, z).
f32 foe_place[2] = {0.0f, 0.0f}; ///< The place of the foe (x, z).
f32 wanted_slope = 0.0f; ///< The tangent of the half of the view that shows the big Pokémon.
uptr wide_camera = 0;    ///< The camera whose view is wider now (0: none).
f32 wide_angle = 0.0f;   ///< Its wider angle of view.
core::Hook<void(uptr, f32)> set_angle_hook;

// The game sets its own angle again at some moments (the choice of a move): one
// frame would be drawn closer. The wider angle stays.
void SetAngleHook(uptr camera, f32 angle) {
  if (camera == wide_camera && wide_camera != 0) {
    angle = wide_angle;
  } else {
    // The free camera and the fixed camera keep their angle in the same way.
    Battle::HoldViewAngle(camera, &angle);
  }
  set_angle_hook(camera, angle);
}
f32 normal_angle = 0.0f; ///< Its angle of view from the game.
uptr last_view = 0;
f32 middle[3] = {0.0f, 0.0f, 0.0f}; ///< The middle of the two Pokémon.
f32 line[3] = {0.0f, 0.0f, 1.0f};   ///< From the Pokémon of the player to the opponent (flat).
f32 gap = 0.0f;                     ///< The distance between the two Pokémon (flat).
Vec3 base_position;
Vec3 base_target;
/// The state of one button of the move choice.
struct Button {
  u32 frames = 0;
  bool was_down = false;
  bool press_inside = false;
  s32 last_x = 0;
  s32 last_y = 0;
};
Button dynamax_button;
Button tera_button;
f32 ToFloat(u32 bits) {
  f32 value;
  __builtin_memcpy(&value, &bits, sizeof(value));
  return value;
}

u32 ToBits(f32 value) {
  u32 bits;
  __builtin_memcpy(&bits, &value, sizeof(bits));
  return bits;
}

/// A Pokémon of the team of the player, by its number (the server or the client
/// copy), or null.
Pokemon* FindPokemon(bool is_server, u8 uid) {
  const Team& team = Manager::GetTeam(is_server, 0);
  for (u32 i = 0; i < team.count; i++) {
    if (team.pokemon[i] != nullptr && team.pokemon[i]->uid == uid) {
      return team.pokemon[i];
    }
  }
  return nullptr;
}

bool IsPlayerPokemon(const Pokemon* pokemon) {
  // The game can give the copy of the server or the copy of the client: both
  // are in the team of the player, and a number is the same in both.
  for (u32 side = 0; side < 2; side++) {
    const Team& team = Manager::GetTeam(side == 0, 0);
    for (u32 i = 0; i < team.count; i++) {
      if (team.pokemon[i] == pokemon) return true;
    }
  }
  return false;
}

/// The model of a Pokémon: the first model that has its species.
uptr FindModel(uptr view, const Pokemon& pokemon) {
  for (u32 i = 0; i < kModelCount; i++) {
    const uptr model = READ32(view + kModelTableOffset + 4 * i);
    if (model != 0 &&
        READ16(model + kModelSpeciesOffset) == static_cast<u16>(pokemon.species)) {
      return model;
    }
  }
  return 0;
}

void ScaleHp(Pokemon& pokemon, u32 numerator, u32 denominator) {
  const u32 hp = pokemon.hp;
  pokemon.hp = static_cast<u16>(hp == 0 ? 0 : (hp * numerator + denominator - 1) / denominator);
  pokemon.max_hp = static_cast<u16>((pokemon.max_hp * numerator + denominator - 1) / denominator);
}

/// How far the animation is: 0 when the Pokémon has its size, 1 when it is
/// big. It goes up at the start and down at the end.
f32 Part() {
  u32 step = frames < kGrowFrames ? frames : kGrowFrames;
  if (is_ending) step = ending_frames < kGrowFrames ? kGrowFrames - ending_frames : 0;
  return static_cast<f32>(step) / static_cast<f32>(kGrowFrames);
}

/// Measures the big Pokémon with the places of its bones in the world. The sizes only grow: the camera does not shake.
void Measure(const renderer::H3dModel* model) {
  u32 count = 0;
  const renderer::BoneParent* parents = nullptr;
  const f32* worlds = renderer::SkeletonEditor::GetWorldMatrices(model, &count, &parents);
  if (worlds == nullptr) return;
  big_root[0] = worlds[3];
  big_root[1] = worlds[11];
  for (u32 i = 0; i < count; i++) {
    const f32 height = worlds[i * 12 + 7];
    const f32 x = worlds[i * 12 + 3] - big_root[0];
    const f32 z = worlds[i * 12 + 11] - big_root[1];
    const f32 reach = __builtin_sqrtf(x * x + z * z);
    if (height > big_height && height < kFarthestBone) big_height = height;
    if (reach > big_reach && reach < kFarthestBone) big_reach = reach;
  }
}

/// Dynamax starts for a Pokémon of the player: the game calls this when the
/// turn begins.
void Start(UID owner) {
  Pokemon* server = FindPokemon(true, owner.value);
  Pokemon* client = FindPokemon(false, owner.value);
  if (server == nullptr || client == nullptr || server->hp == 0) return;
  is_requested = false;
  is_used = true;
  is_active = true;
  is_gigantamax = false;
  keeps_size = false;
  is_hp_normal = false;
  is_ending = false;
  active_uid = owner.value;
  turns_left = kTurns;
  is_turn_counted = false;
  frames = 0;
  scaled_model = 0;
  normal_max_hp = server->max_hp;
  // The numbers of both copies change by the same ratio.
  ScaleHp(*server, kHpBoost, 1000);
  ScaleHp(*client, kHpBoost, 1000);
  has_camera = false;
  push_length = 0.0f;
  big_height = 0.0f;
  big_reach = 0.0f;
  wide_camera = 0;
  wanted_slope = 0.0f;
}

/// The HP and the maximum HP of the Pokémon go back to the numbers of the
/// game, in the same proportion. It is done once.
void RestoreHp() {
  if (is_hp_normal) return;
  is_hp_normal = true;
  Pokemon* server = FindPokemon(true, active_uid);
  Pokemon* client = FindPokemon(false, active_uid);
  if (server == nullptr || client == nullptr || normal_max_hp == 0) return;
  // A Pokémon that is alive keeps 1 HP at least.
  Pokemon* both[2] = {server, client};
  const u32 big_max = (normal_max_hp * kHpBoost + 999) / 1000;
  for (Pokemon* pokemon : both) {
    const u32 hp = pokemon->hp;
    u32 back = (hp * normal_max_hp) / big_max;
    if (hp != 0 && back == 0) back = 1;
    pokemon->hp = static_cast<u16>(back);
    pokemon->max_hp = normal_max_hp;
  }
}

/// The arc tangent, good enough from -1 to 1.
f32 ArcTangent(f32 x) {
  return x / (1.0f + 0.28f * x * x);
}

/// Gives its angle of view back to the camera of the game.
/// The place of the color in its object.
constexpr u32 kClearColorOffset = 424;

/// Makes the sky dark purple. The game writes its own color again at each
/// frame: nothing to give back at the end.
void DarkenSky(f32 r = 0.13f, f32 g = 0.01f, f32 b = 0.19f) {
  if (address::kClearColorOwner == 0) return;
  const uptr owner = READ32(address::kClearColorOwner);
  if (owner < 0x08000000 || owner >= 0x10000000) return;
  f32* color = reinterpret_cast<f32*>(owner + kClearColorOffset);
  // An opaque color: anything else is not the one that we look for.
  if (color[3] != 1.0f || color[0] > 1.0f || color[1] > 1.0f || color[2] > 1.0f) return;
  color[0] = r;
  color[1] = g;
  color[2] = b;
}

void RestoreView() {
  const uptr camera = wide_camera;
  wide_camera = 0; // Before the call: the hook must let the angle of the game pass.
  if (camera != 0) {
    core::GameFunction<void(uptr, f32)>::Call(renderer::address::kCameraSetFovY, camera, normal_angle);
  }
  wanted_slope = 0.0f;
}

/// Makes the view wider when the camera cannot go far enough.
void WidenView(uptr view) {
  const uptr camera = READ32(view + kViewCameraOffset);
  if (camera == 0 || wanted_slope <= 0.0f) return;
  if (wide_camera != camera) {
    wide_camera = camera;
    normal_angle = core::GameFunction<f32(uptr)>::Call(renderer::address::kCameraGetFovY, camera);
  }
  const f32 slope = wanted_slope < 1.0f ? wanted_slope : 1.0f;
  f32 angle = 2.0f * ArcTangent(slope);
  if (angle < normal_angle) angle = normal_angle;
  wide_angle = normal_angle + (angle - normal_angle) * Part();
  core::GameFunction<void(uptr, f32)>::Call(renderer::address::kCameraSetFovY, camera, wide_angle);
}

void Stop() {
  RestoreHp();
  RestoreView();
  if (scaled_model != 0) {
    for (u32 k = 0; k < 3; k++) {
      WRITE32(scaled_model + kModelScaleOffset + 4 * k, ToBits(normal_scale[k]));
      WRITE32(scaled_model + kModelOffsetOffset + 4 * k, ToBits(normal_offset[k]));
    }
    WRITE8(scaled_model + kModelUpdateOffset, 1);
  }
  big_h3d = nullptr;
  has_camera = false;
  is_active = false;
  is_ending = false;
  scaled_model = 0;
  normal_max_hp = 0;
  renderer::Lighting::GetInstance().Apply();
}

/// Changes the form of a Pokémon in battle, with its model.
void ChangeForm(Controller* controller, UID owner, u16 form) {
  auto* mutation = static_cast<ChangeFormMutation*>(
      controller->Create(MutationKind::kChangeForm, owner));
  mutation->target_id = owner;
  mutation->form = static_cast<pokemon::FormId>(form);
  mutation->message.id = MutationMessageId::kNone;
  controller->Apply(mutation);
}

/// Gives the Gigantamax form to the Pokémon that becomes big, when a pack has
/// one.
void Gigantamax(Controller* controller, UID owner) {
  const Pokemon* pokemon = FindPokemon(true, owner.value);
  if (pokemon == nullptr) return;
  const u16 form = static_cast<u16>(pokemon->form);
  const u16 big = pokemon::SpeciesPacks::GigantamaxForm(
      static_cast<u16>(pokemon->species), form);
  if (big == 0) return;
  normal_form = form;
  is_gigantamax = true;
  keeps_size = true;
  ChangeForm(controller, owner, big);
}

/// The reaction at the start of a turn: the Pokémon that is in front becomes
/// big when the player touched the button.
void StartReaction(Listener*, Controller* controller, UID owner, s32*) {
  // A new action: the end of the turn counts again. (An item or a swap gives
  // no move choice, so the move choice cannot tell when a turn starts.)
  is_turn_counted = false;
  BattleEvolution::React(controller, owner);
  Terastallize::React(controller, owner);
  if (!is_requested || is_active || !Battle::GetInstance().dynamax) return;
  if (controller->GetFrontPosition(owner) == Controller::kPositionCount) return;
  Start(owner);
  if (is_active) Gigantamax(controller, owner);
}

void TurnEndReaction(Listener*, Controller* controller, UID owner, s32*) {
  if (!is_active || is_ending || owner.value != active_uid) return;
  // The game calls this moment more than once in a turn: one turn counts once.
  if (is_turn_counted) return;
  is_turn_counted = true;
  turns_left--;
  if (turns_left <= 0) {
    // The Pokémon shrinks, and the camera comes back, as they came.
    RestoreHp();
    is_ending = true;
    ending_frames = 0;
    if (is_gigantamax) {
      is_gigantamax = false;
      ChangeForm(controller, owner, normal_form);
    }
  }
}

const ReactionTable kReactions[] = {
    {MomentKind::kBeforeFirstMoveOfTurn, StartReaction},
    {MomentKind::kActionStart, StartReaction},
    {MomentKind::kEndOfTurnChecksBegin, TurnEndReaction},
};

/// True when the player can ask for Dynamax, or take the request back.
bool CanChoose() {
  return Battle::GetInstance().dynamax && !is_used && !is_active;
}

/// The buttons that L and R choose, in their order.
enum class Gimmick : u8 { kMega, kDynamax, kTera, kCount };
Gimmick gimmick = Gimmick::kMega;
bool has_mega = false;     ///< The game shows its Mega Evolution button.
bool is_mega_hidden = false;
u32 mega_owner = 0;        ///< The species and the form that has_mega is about.

/// Returns a pane of the layout, or 0. The function of the game that shows a
/// pane calls the one that finds it: this is its first branch.
uptr FindPane(uptr layout, u32 pane) {
  const uptr call = address::kSetPaneVisibility + 0x10;
  const u32 code = READ32(call);
  if ((code >> 24) != 0xEB) return 0;
  const s32 offset = static_cast<s32>(code << 8) >> 6;
  return core::GameFunction<uptr(uptr, u32)>::Call(call + 8 + offset, layout, pane);
}

void ShowPane(uptr layout, u32 pane, bool is_shown) {
  const uptr found = FindPane(layout, pane);
  if (found == 0) return;
  const u8 flags = READ8(found + kPaneFlagsOffset);
  WRITE8(found + kPaneFlagsOffset, static_cast<u8>((flags & ~1) | (is_shown ? 1 : 0)));
}

/// Learns whether the Pokémon in front can Mega Evolve: the game shows its
/// button then. Call it before the plugin hides this button.
void ReadMega(uptr layout) {
  const Team& team = Manager::GetTeam(false, 0);
  const u32 owner = team.count != 0 && team.pokemon[0] != nullptr
                        ? static_cast<u32>(team.pokemon[0]->species) |
                              (static_cast<u32>(team.pokemon[0]->form) << 16)
                        : 0;
  if (owner != mega_owner) {
    mega_owner = owner;
    has_mega = false;
    is_mega_hidden = false;
  }
  const uptr button = FindPane(layout, kMegaPanes[0]);
  if (button == 0) return;
  if ((READ8(button + kPaneFlagsOffset) & 1) != 0) {
    has_mega = true;
  } else if (!is_mega_hidden) {
    has_mega = false;
  }
}

bool IsOffered(Gimmick value) {
  const auto& battle = Battle::GetInstance();
  switch (value) {
    case Gimmick::kMega: return has_mega;
    case Gimmick::kDynamax: return battle.dynamax;
    case Gimmick::kTera: return battle.terastallize;
    default: return false;
  }
}

/// The next offered button, forward or back. The current one stays offered
/// when it is the only one.
Gimmick NextGimmick(Gimmick from, s32 step) {
  constexpr s32 kCount = static_cast<s32>(Gimmick::kCount);
  s32 next = static_cast<s32>(from);
  for (s32 i = 0; i < kCount; i++) {
    next = (next + step + kCount) % kCount;
    if (IsOffered(static_cast<Gimmick>(next))) return static_cast<Gimmick>(next);
  }
  return from;
}

/// Shows one skin of a button (or none) and reads the touch on it. Returns
/// true when the player tapped it.
bool UpdateButton(uptr self, Button& button, u32 first_pane, bool is_on,
                  bool can_choose, bool is_asked) {
  // Ready: it blinks between the ready skin and the bright skin. Touched: the
  // bright skin. Used: the off skin, and no more animation.
  u32 shown = 2;
  if (is_asked) {
    shown = 1;
  } else if (can_choose) {
    button.frames++;
    shown = (button.frames / kBlinkFrames) % 2;
  }
  for (u32 skin = 0; skin < 3; skin++) {
    core::GameFunction<void(uptr, uptr, u32, bool)>::Call(
        address::kSetPaneVisibility, self + 4, READ32(self + 0xF4),
        first_pane + skin * (kPaneBright - kPaneReady), is_on && skin == shown);
  }
  // The move choice waits for the player (its sequence is 0).
  if (!is_on || !can_choose || READ8(self + kSequenceOffset) != 0) {
    button.was_down = false;
    return false;
  }
  auto& touch = sys::TouchScreen::GetInstance();
  const bool is_down = touch.IsDown();
  auto is_inside = [&button]() {
    return button.last_x >= kAreaLeft && button.last_x < kAreaLeft + kAreaWidth &&
           button.last_y >= kAreaTop;
  };
  if (is_down) {
    button.last_x = touch.GetX();
    button.last_y = touch.GetY();
    if (!button.was_down) button.press_inside = is_inside();
  }
  const bool is_tap = button.was_down && !is_down && button.press_inside && is_inside();
  button.was_down = is_down;
  if (is_tap) {
    button.press_inside = false;
    button.frames = 0;
  }
  return is_tap;
}

void SelectUpdateHook(uptr self) {
  select_update_hook(self);
  const auto& battle = Battle::GetInstance();
  if (!battle.dynamax && !battle.terastallize) return;
  // A new turn starts when the move choice waits for the player.
  const bool is_waiting = READ8(self + kSequenceOffset) == 0;
  if (is_active && is_waiting) is_turn_counted = false;
  const uptr layout = READ32(self + 0xF4);
  ReadMega(layout);
  if (!IsOffered(gimmick)) gimmick = NextGimmick(gimmick, 1);
  if (is_waiting) {
    auto& controller = sys::Controller::GetInstance();
    const s32 step = controller.IsKeyPressed(sys::Key::kR)
                         ? 1
                         : (controller.IsKeyPressed(sys::Key::kL) ? -1 : 0);
    if (step != 0) {
      gimmick = NextGimmick(gimmick, step);
      // A request stays only while its button shows.
      is_requested = false;
      Terastallize::SetRequested(false);
    }
  }
  // The button of the game shows only when it is the chosen one.
  if (has_mega) {
    const bool shows_mega = gimmick == Gimmick::kMega;
    for (u32 pane : kMegaPanes) ShowPane(layout, pane, shows_mega);
    is_mega_hidden = !shows_mega;
  }
  u32 offered = 0;
  for (u32 i = 0; i < static_cast<u32>(Gimmick::kCount); i++) {
    if (IsOffered(static_cast<Gimmick>(i))) offered++;
  }
  marks_frames = is_waiting && offered > 1 ? 4 : 0;
  if (UpdateButton(self, dynamax_button, kPaneReady, gimmick == Gimmick::kDynamax && battle.dynamax,
                   CanChoose() && !Terastallize::GetModel(), is_requested)) {
    is_requested = !is_requested;
  }
  if (UpdateButton(self, tera_button, kPaneReady + kTeraPanes,
                   gimmick == Gimmick::kTera && battle.terastallize,
                   Terastallize::CanChoose(), Terastallize::IsRequested())) {
    Terastallize::SetRequested(!Terastallize::IsRequested());
  }
}
/// A mark of a shoulder button: a dark box, then the letter in white.
void DrawMarkBox(s32 x, s32 y) {
  sys::Graphics::DrawRect(x + 2, y, 26, 24, Color{1.0f, 1.0f, 1.0f, 1.0f});
  sys::Graphics::DrawRect(x, y + 2, 30, 20, Color{1.0f, 1.0f, 1.0f, 1.0f});
  sys::Graphics::DrawRect(x + 2, y + 2, 26, 20, Color{0.12f, 0.12f, 0.18f, 1.0f});
}

void DrawL(s32 x, s32 y) {
  const Color white{1.0f, 1.0f, 1.0f, 1.0f};
  sys::Graphics::DrawRect(x, y, 3, 14, white);
  sys::Graphics::DrawRect(x, y + 11, 10, 3, white);
}

void DrawR(s32 x, s32 y) {
  const Color white{1.0f, 1.0f, 1.0f, 1.0f};
  sys::Graphics::DrawRect(x, y, 3, 14, white);
  sys::Graphics::DrawRect(x, y, 9, 3, white);
  sys::Graphics::DrawRect(x + 7, y + 2, 3, 4, white);
  sys::Graphics::DrawRect(x, y + 6, 9, 3, white);
  sys::Graphics::DrawRect(x + 4, y + 9, 4, 2, white);
  sys::Graphics::DrawRect(x + 6, y + 11, 4, 3, white);
}
} // namespace

void Dynamax::DrawBottom() {
  if (marks_frames == 0) return;
  marks_frames--;
  constexpr s32 kMarkTop = kAreaTop + 20;
  DrawMarkBox(kAreaLeft - 34, kMarkTop);
  DrawL(kAreaLeft - 24, kMarkTop + 5);
  DrawMarkBox(kAreaLeft + kAreaWidth + 4, kMarkTop);
  DrawR(kAreaLeft + kAreaWidth + 14, kMarkTop + 5);
}

void Dynamax::Initialize() {
  set_angle_hook.Install(renderer::address::kCameraSetFovY, SetAngleHook);
  select_update_hook.Install(address::kMoveSelectUpdate, SelectUpdateHook,
                             address::kVtable);
}

void Dynamax::RegisterFor(Pokemon* pokemon) {
  // The same listener serves the evolution in battle: the game keeps one.
  const auto& battle = Battle::GetInstance();
  if ((!battle.dynamax && !battle.evolve_in_battle && !battle.terastallize) ||
      pokemon == nullptr) {
    return;
  }
  const bool is_player = IsPlayerPokemon(pokemon);
  if (!is_player) return;
  Broadcaster::RegisterReactions(ListenerSource::kAbility, 0xFFFD,
                                 PriorityTier::kActiveMoveDefault, 1000,
                                 UID{pokemon->uid}, kReactions,
                                 sizeof(kReactions) / sizeof(kReactions[0]));
}

void Dynamax::OnBattleStart() {
  // A battle can end during Dynamax (a run, a capture, a defeat): everything
  // is forgotten now.
  big_h3d = nullptr;
  wide_camera = 0;
  is_ending = false;
  is_hp_normal = true;
  dynamax_button = Button();
  tera_button = Button();
  Terastallize::OnBattleStart();
  gimmick = Gimmick::kMega;
  has_mega = false;
  is_mega_hidden = false;
  mega_owner = 0;
  is_requested = false;
  is_gigantamax = false;
  keeps_size = false;
  is_used = false;
  is_active = false;
  scaled_model = 0;
  normal_max_hp = 0;
  has_camera = false;
}

void Dynamax::SetSkyColor(f32 r, f32 g, f32 b) {
  DarkenSky(r, g, b);
}

void Dynamax::RevertParty() {
  // A battle can end while a Pokémon still has its Gigantamax form.
  auto& team = savedata::PokemonTeam::GetInstance();
  for (u32 i = 0; i < team.count && i < savedata::PokemonTeam::kMaxSlots; i++) {
    savedata::PokemonParam* member = team.Get(i);
    if (member == nullptr) continue;
    const pokemon::CoreData data = pokemon::ReadPokemon(*member->core);
    u16 base = 0;
    if (pokemon::SpeciesPacks::IsGigantamax(static_cast<u16>(data.species),
                                            static_cast<u16>(data.form), &base)) {
      core::GameFunction<void(void*, u32)>::Call(pokemon::address::kCoreChangeForm,
                                                 member, base);
    }
  }
}

void Dynamax::Update(uptr view) {
  last_view = view;
  if (view == 0 || !is_active) return;
  Pokemon* server = FindPokemon(true, active_uid);
  if (server == nullptr) return;
  if (is_ending) {
    ending_frames++;
    if (ending_frames >= kGrowFrames) {
      Stop();
      return;
    }
  } else {
    frames++;
  }
  // The opponent has no Pokémon left: the battle ends soon, and the HP of the
  // team go back to the save.
  // Both copies of the foes must show 0 HP, and the first frames never stop.
  bool is_foe_out = frames > 10;
  for (u32 side = 0; side < 2; side++) {
    const Team& foes = Manager::GetTeam(side == 0, 1);
    if (foes.count == 0) is_foe_out = false;
    for (u32 i = 0; i < foes.count; i++) {
      if (foes.pokemon[i] == nullptr || foes.pokemon[i]->hp != 0) is_foe_out = false;
    }
  }
  // The opponent is out: the HP go back now (the save must not keep the big
  // numbers), but the Pokémon stays big until the battle is over.
  if (is_foe_out && !is_hp_normal) {
    RestoreHp();
  }
  if (server->hp == 0) {
    Stop();
    return;
  }
}

void Dynamax::OnLightChange() {
  // The game changes a light outside a battle: Dynamax is over (the player left
  // the battle).
  if (is_active &&
      !core::ProcessManager::GetInstance().IsCurrentProcess(core::Module::Battle().process_vtable())) {
    is_active = false;
    scaled_model = 0;
    big_h3d = nullptr;
    wide_camera = 0;
    is_ending = false;
    has_camera = false;
  }
}

uptr Dynamax::GetBigModel() {
  return is_active ? scaled_model : 0;
}

bool Dynamax::IsActive() {
  return is_active;
}

void Dynamax::ModifyCamera(Vec3* position, Vec3* up, Vec3* target) {
  if (!is_active || scaled_model == 0 || last_view == 0) return;
  if (!has_camera) {
    // The opponent is read one time only: its model can be away later (it
    // faints, or another Pokémon takes its place) and the camera must stay.
    const Team& foes = Manager::GetTeam(true, 1);
    if (foes.count == 0 || foes.pokemon[0] == nullptr) return;
    const uptr foe_model = FindModel(last_view, *foes.pokemon[0]);
    if (foe_model == 0 || foe_model == scaled_model) return;
    // The camera of the game is kept as it is now, and does not move again.
    // Its target is a point one step in front of it, not a real place.
    base_position = *position;
    base_target = *target;
    has_camera = true;
    // The middle of the two Pokémon, and the line between them (flat).
    f32 a[3];
    f32 b[3];
    for (u32 k = 0; k < 3; k++) {
      a[k] = ToFloat(READ32(scaled_model + 4 + 4 * k));
      b[k] = ToFloat(READ32(foe_model + 4 + 4 * k));
      middle[k] = (a[k] + b[k]) / 2.0f;
    }
    const f32 ux = b[0] - a[0];
    const f32 uz = b[2] - a[2];
    gap = __builtin_sqrtf(ux * ux + uz * uz);
    line[0] = gap > 0.0001f ? ux / gap : 0.0f;
    line[1] = 0.0f;
    line[2] = gap > 0.0001f ? uz / gap : 1.0f;
    // The Pokémon goes back along the line, away from the opponent.
    push_dir[0] = -line[0];
    push_dir[1] = 0.0f;
    push_dir[2] = -line[2];
    push_length = gap * static_cast<f32>(kPushBack) / 1000.0f;
    foe_place[0] = b[0];
    foe_place[1] = b[2];
    big_root[0] = a[0];
    big_root[1] = a[2];
  }
  const f32 part = Part();
  // The camera goes in front of the big Pokémon, on the side of the foe: a three-quarter view. Its distance shows the whole big
  // Pokémon and the foe: a Gigantamax Pokémon is much taller than the others.
  const f32 skin = static_cast<f32>(kSkin) / 1000.0f;
  const f32 height = big_height * skin;
  const f32 across_x = foe_place[0] - big_root[0];
  const f32 across_z = foe_place[1] - big_root[1];
  const f32 width = __builtin_sqrtf(across_x * across_x + across_z * across_z) + 2.0f * big_reach * skin;
  f32 radius = gap * static_cast<f32>(kCameraBack) / 1000.0f + 220.0f;
  if (radius < height * 1.5f) radius = height * 1.5f;
  if (radius > kFarthestCamera) radius = kFarthestCamera;
  // The view gets wider when this distance does not show all.
  // The arms come toward the camera: the nearest parts set the angle.
  f32 nearest = radius - big_reach * skin * 0.5f;
  if (nearest < radius * 0.5f) nearest = radius * 0.5f;
  const f32 for_height = height * static_cast<f32>(kFrameHeight) / 1000.0f / nearest;
  const f32 for_width = width * static_cast<f32>(kFrameWidth) / 1000.0f / (nearest * kScreenShape);
  wanted_slope = for_height > for_width ? for_height : for_width;
  // It looks at the middle of the scene, a bit under the half of the height of the big Pokémon.
  const f32 focus_x = (big_root[0] + foe_place[0]) / 2.0f;
  const f32 focus_y = middle[1] + height * 0.52f;
  const f32 focus_z = (big_root[1] + foe_place[1]) / 2.0f;
  // Low, to look up at it. Half toward the foe and half to the side.
  constexpr f32 kDiagonal = 0.7071f;
  const f32 end_x = focus_x + (line[0] - line[2]) * kDiagonal * radius;
  const f32 end_y = middle[1] + height * 0.12f;
  const f32 end_z = focus_z + (line[2] + line[0]) * kDiagonal * radius;
  position->x = base_position.x + (end_x - base_position.x) * part;
  position->y = base_position.y + (end_y - base_position.y) * part;
  position->z = base_position.z + (end_z - base_position.z) * part;
  // The game gives the target as a point one step in front of the camera: it
  // looks at the middle of the two Pokémon.
  const f32 length = __builtin_sqrtf((base_target.x - base_position.x) * (base_target.x - base_position.x) +
                                     (base_target.y - base_position.y) * (base_target.y - base_position.y) +
                                     (base_target.z - base_position.z) * (base_target.z - base_position.z));
  const f32 dx = focus_x - position->x;
  const f32 dy = focus_y - position->y;
  const f32 dz = focus_z - position->z;
  const f32 distance = __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
  // The game's up vector can lean: the horizon must stay level.
  *up = Vec3(0.0f, 1.0f, 0.0f);
  if (distance > 0.0001f) {
    const f32 factor = length / distance;
    target->x = position->x + dx * factor;
    target->y = position->y + dy * factor;
    target->z = position->z + dz * factor;
  }
}

void Dynamax::AfterUpdate(uptr view) {
  if (is_active) DarkenSky();
  if (!is_active || view == 0) return;
  Pokemon* server = FindPokemon(true, active_uid);
  if (server == nullptr) return;
  if (scaled_model == 0) {
    scaled_model = FindModel(view, *server);
    if (scaled_model == 0) {
      return;
    }
    for (u32 k = 0; k < 3; k++) {
      normal_scale[k] = ToFloat(READ32(scaled_model + kModelScaleOffset + 4 * k));
    }
    for (u32 k = 0; k < 3; k++) {
      normal_offset[k] = ToFloat(READ32(scaled_model + kModelOffsetOffset + 4 * k));
    }
  }
  // The game sets the scale of the model while it updates the view: the new
  // scale is written after it, with the byte that makes the model update.
  // The model comes in slowly.
  const f32 part = Part();
  // A Gigantamax model is made big: only the other Pokémon grow.
  const f32 grow = keeps_size
                       ? 1.0f
                       : 1.0f + (static_cast<f32>(kGrowth - 1000) / 1000.0f) * part;
  for (u32 k = 0; k < 3; k++) {
    WRITE32(scaled_model + kModelScaleOffset + 4 * k, ToBits(normal_scale[k] * grow));
  }
  // The 3D model can come later than the model of the battle, and a change of
  // form makes a new one. The red light around it is a filter of the models
  // (see renderer::ModelFilter).
  renderer::H3dModel* h3d = reinterpret_cast<BaseModel*>(scaled_model)->h3d_model;
  if (h3d != nullptr && h3d != big_h3d) {
    big_h3d = h3d;
    renderer::Lighting::GetInstance().Apply(); // The scene gets dark.
    // No culling: a Pokémon this big shows holes otherwise.
    const s32 count = h3d->GetMaterialCount();
    for (s32 i = 0; i < count; i++) {
      core::GameFunction<void(renderer::H3dModel*, s32, s32)>::Call(
          renderer::address::kH3dModelSetCullingMode, h3d, i, 0);
    }
  }
  // The game hides a Pokémon when the camera is inside its box, or when it is
  // less than 32 steps in front of the camera of the game (a big Pokémon, or
  // one that goes back, does both). It does it once, when the state changes:
  // the model is shown again at each frame.
  if (h3d != nullptr) {
    core::GameFunction<void(renderer::H3dModel*, bool)>::Call(
        renderer::address::kH3dModelSetVisible, h3d, true);
  }
  if (h3d != nullptr && !is_ending) {
    Measure(h3d);
  }
  WidenView(view);
  DarkenSky();
  // The Pokémon goes back, so that the foe stays in sight.
  const f32 back = push_length * part;
  for (u32 k = 0; k < 3; k++) {
    WRITE32(scaled_model + kModelOffsetOffset + 4 * k,
            ToBits(normal_offset[k] + push_dir[k] * back));
  }
  WRITE8(scaled_model + kModelUpdateOffset, 1);
}

} // namespace battle
