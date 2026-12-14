/****************************************************************
**raid.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2023-09-10.
*
* Description: Orchestrates the process of a brave raiding
*              a colony.
*
*****************************************************************/
#include "raid.hpp"

// Revolution Now
#include "agents.hpp"
#include "anim-builders.hpp"
#include "co-wait.hpp" // IWYU pragma: keep
#include "colony-mgr.hpp"
#include "combat-effects.hpp"
#include "damaged.rds.hpp"
#include "iagent.hpp"
#include "icombat.hpp"
#include "inative-agent.hpp"
#include "land-view.hpp"
#include "map-search.hpp"
#include "plane-stack.hpp"
#include "raid-effects.hpp"
#include "roles.hpp"
#include "show-anim.hpp"
#include "ts.hpp"
#include "unit-mgr.hpp"
#include "unit-ownership.hpp"
#include "unit-stack.hpp"
#include "visibility.hpp"
#include "woodcut.hpp"

// config
#include "config/natives.rds.hpp"
#include "ss/config-colony.rds.hpp"
#include "ss/config-unit-type.rds.hpp"

// ss
#include "ss/natives.hpp"
#include "ss/players.hpp"
#include "ss/ref.hpp"
#include "ss/tribe.rds.hpp"
#include "ss/units.hpp"

// base
#include "base/logger.hpp"

using namespace std;

namespace rn {

namespace {

wait<> surprise_raid_msg( SSConst const& ss, IAgent& agent,
                          Coord defender_loc,
                          e_tribe tribe_type ) {
  e_player const friendly_player = agent.player_type();
  string where;
  maybe<Colony const&> closest = find_close_explored_colony(
      ss, friendly_player, defender_loc,
      /*max_distance=*/
      config_colony.search_dist_for_nearby_colony );
  if( closest.has_value() ) {
    std::string const conjunction =
        ( closest->location == defender_loc ) ? "of" : "near";
    where =
        fmt::format( " {} [{}]", conjunction, closest->name );
  }
  co_await agent.message_box(
      "[{}] make surprise raid{}! Terror descends upon "
      "colonists! {} chief unavailable for comment.",
      config_natives.tribes[tribe_type].name_plural, where,
      config_natives.tribes[tribe_type].name_possessive );
}

} // namespace

/****************************************************************
** Public API.
*****************************************************************/
wait<> raid_unit( SS& ss, TS& ts, IRand&, NativeUnit& attacker,
                  Coord dst ) {
  UnitId const defender_id =
      select_euro_unit_defender( ss, dst );
  unique_ptr<IVisibility const> const viz =
      create_visibility_for(
          ss, player_for_role( ss, e_player_role::viewer ) );
  e_tribe const tribe_type = tribe_type_for_unit( ss, attacker );
  INativeAgent& native_agent = ts.native_agents()[tribe_type];
  Unit& defender             = ss.units.unit_for( defender_id );
  Player& player             = player_for_player_or_die(
      ss.players, defender.player_type() );
  CombatBraveAttackEuro const combat =
      ts.combat.brave_attack_euro( as_const( attacker ),
                                   as_const( defender ) );
  Coord const src = ss.units.coord_for( attacker.id );
  IAgent& agent   = ts.agents()[defender.player_type()];

  AnimationSequence const seq =
      anim_seq_for_brave_attack_euro( ss, combat );

  // We need to do this because otherwise the sight of the raid
  // won't always be visible on the map when the raid message
  // pops up.
  if( should_animate_seq( ss, seq ) ) {
    // NOTE: the viewing player will be changed further up the
    // call stack if needed (i.e. when there are multiple human
    // players).
    co_await ts.planes.get()
        .get_bottom<ILandViewPlane>()
        .ensure_visible( src );
    co_await ts.planes.get()
        .get_bottom<ILandViewPlane>()
        .ensure_visible( dst );
  }

  co_await show_woodcut_if_needed( player, agent,
                                   e_woodcut::indian_raid );

  co_await surprise_raid_msg( ss, agent, dst, tribe_type );

  co_await ts.planes.get()
      .get_bottom<ILandViewPlane>()
      .animate_if_visible( seq );

  CombatEffectsMessages const effects_msg =
      combat_effects_msg( ss, combat );
  perform_euro_unit_combat_effects( ss, ts, defender,
                                    combat.defender.outcome );
  perform_native_unit_combat_effects( ss, attacker,
                                      combat.attacker.outcome );
  co_await show_combat_effects_msg(
      filter_combat_effects_msgs(
          mix_combat_effects_msgs( effects_msg ) ),
      native_agent, agent );
  native_agent.on_attack_unit_finished( combat );
}

// This is when there is a military unit defending the colony and
// so it ends up as just a normal battle. We still need a special
// handler for it because there can still be side effects (e.g.
// money stolen) which wouldn't be handled if we were to delegate
// to the normal brave attack handler.
static wait<> raid_colony_battle(
    SS& ss, TS& ts, IRand& rand, NativeUnit& attacker,
    Colony& colony, Tribe& tribe,
    CombatBraveAttackColony const& combat ) {
  CHECK( !combat.colony_destroyed );
  IAgent& agent  = ts.agents()[colony.player];
  Unit& defender = ss.units.unit_for( combat.defender.id );
  // Note: there are there still side effects if the brave
  // loses. We only suppress the side effect if the colony is
  // destroyed, because many of those effects don't really make
  // sense if the colony is gone.
  BraveAttackColonyEffect const side_effect =
      select_brave_attack_colony_effect( ss, rand, colony );
  CombatEffectsMessages const effects_msg =
      combat_effects_msg( ss, combat );

  // Perform all effects.
  perform_brave_attack_colony_effect( ss, ts, colony, tribe,
                                      side_effect );
  perform_native_unit_combat_effects( ss, attacker,
                                      combat.attacker.outcome );
  perform_euro_unit_combat_effects( ss, ts, defender,
                                    combat.defender.outcome );

  // !! NOTE: the attacker will no longer exist at this point.

  INativeAgent& native_agent = ts.native_agents()[tribe.type];
  co_await show_combat_effects_msg(
      filter_combat_effects_msgs(
          mix_combat_effects_msgs( effects_msg ) ),
      native_agent, agent );
  co_await display_brave_attack_colony_effect_msg(
      ss, agent, colony, side_effect, tribe.type );
  native_agent.on_attack_colony_finished( combat, side_effect );
}

static wait<> raid_colony_burn(
    SS& ss, TS& ts, NativeUnit& attacker, Colony& colony,
    e_tribe tribe_type, CombatBraveAttackColony const& combat ) {
  IAgent& agent = ts.agents()[colony.player];
  Player& player =
      player_for_player_or_die( ss.players, colony.player );
  Unit& defender = ss.units.unit_for( combat.defender.id );
  UnitId const defender_id = defender.id();
  CombatEffectsMessages const effects_msg =
      combat_effects_msg( ss, combat );

  // Perform all effects.
  perform_native_unit_combat_effects( ss, attacker,
                                      combat.attacker.outcome );
  // This shouldn't be necessary because all it will do is to de-
  // stroy the (non-military) unit, which would happen anyway
  // further below. But we'll do it for consistency.
  perform_euro_unit_combat_effects( ss, ts, defender,
                                    combat.defender.outcome );
  CHECK( !ss.units.exists( defender_id ) );

  // All non-ship units at the gate (which should all be
  // non-military given that the colony is being burned) get de-
  // stroyed. Ships will be sent for repair by the colony de-
  // struction routine. We need to copy this because we can't it-
  // erate over it while destroying units.
  for( auto units_at_gate =
           ss.units.from_coord( colony.location );
       GenericUnitId const id : units_at_gate ) {
    Unit const& unit = ss.units.euro_unit_for( id );
    if( unit.desc().ship ) continue;
    lg.debug( "{} at gate lost in battle.", unit.desc().name );
    UnitOwnershipChanger( ss, unit.id() ).destroy();
  }

  agent.signal( signal::ColonyDestroyedByNatives{
    .colony_id = colony.id } );
  // One of the things this will do is it will move any remaining
  // ships to be repaired. Note that this does not do any anima-
  // tion, since it is assumed to have happened already.
  co_await run_colony_destruction( ss, ts, colony,
                                   e_ship_damaged_reason::battle,
                                   /*msg=*/nothing );

  // !! NOTE: the colony, attacker, and defender no longer exist
  // at this point.

  co_await show_woodcut_if_needed( player, agent,
                                   e_woodcut::colony_burning );

  INativeAgent& native_agent = ts.native_agents()[tribe_type];
  co_await show_combat_effects_msg(
      filter_combat_effects_msgs(
          mix_combat_effects_msgs( effects_msg ) ),
      native_agent, agent );
  native_agent.on_attack_colony_finished(
      combat, BraveAttackColonyEffect::none{} );
}

wait<> raid_colony( SS& ss, TS& ts, IRand& rand,
                    NativeUnit& attacker, Colony& colony ) {
  // This offboarding is done automatically when the colonist is
  // destroyed (because ships are marked as damaged), but we need
  // to do it first here so that the units therein can be consid-
  // ered when selecting the defender. This is to emulate the be-
  // havior of the OG which doesn't really have a concept of
  // units on ships technically; the units would just be sentried
  // and thus would participate in defending the colony.
  Player& player =
      player_for_player_or_die( ss.players, colony.player );
  vector<UnitId> const offboarded =
      offboard_units_on_ships( ss, ts, colony.location );
  Unit& defender = ss.units.unit_for(
      select_colony_defender( ss, rand, colony ) );
  CombatBraveAttackColony const combat =
      ts.combat.brave_attack_colony( attacker, defender,
                                     colony );
  IAgent& agent            = ts.agents()[colony.player];
  e_tribe const tribe_type = tribe_type_for_unit( ss, attacker );
  Tribe& tribe             = ss.natives.tribe_for( tribe_type );
  unique_ptr<IVisibility const> const viz =
      create_visibility_for(
          ss, player_for_role( ss, e_player_role::viewer ) );
  Coord const src = ss.units.coord_for( attacker.id );
  Coord const dst = colony.location;

  AnimationSequence const seq =
      anim_seq_for_brave_attack_colony( ss, *viz, combat );

  // We need to do this because otherwise the sight of the raid
  // won't always be visible on the map when the raid message
  // pops up.
  if( should_animate_seq( ss, seq ) ) {
    // NOTE: the viewing player will be changed further up the
    // call stack if needed (i.e. when there are multiple human
    // players).
    co_await ts.planes.get()
        .get_bottom<ILandViewPlane>()
        .ensure_visible( src );
    co_await ts.planes.get()
        .get_bottom<ILandViewPlane>()
        .ensure_visible( dst );
  }

  co_await show_woodcut_if_needed( player, agent,
                                   e_woodcut::indian_raid );

  co_await surprise_raid_msg( ss, agent, colony.location,
                              tribe_type );
  if( !offboarded.empty() )
    co_await agent.message_box(
        "Colonists on ships docked in [{}] have been offboarded "
        "to help defend the colony!",
        colony.name );

  co_await ts.planes.get()
      .get_bottom<ILandViewPlane>()
      .animate_if_visible( seq );

  if( combat.colony_destroyed )
    co_await raid_colony_burn( ss, ts, attacker, colony,
                               tribe_type, combat );
  else
    co_await raid_colony_battle( ss, ts, rand, attacker, colony,
                                 tribe, combat );
}

} // namespace rn
