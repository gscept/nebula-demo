#pragma once
//------------------------------------------------------------------------------
/**
    @class  Demo::NavDemoManager

    Shows navigation agents while the game plays.

    Once a level with a loaded navmesh plays, a few physics characters are spawned on
    it, each with a NavAgent and a capsule character controller. Every entity with a
    NavAgent, the spawned ones and the ones of the level, walks to random points on its
    navmesh.

    How the characters collide is picked with the console variable
    demo_nav_character_controller, read when they are spawned:
    - 0, the default: a kinematic capsule. The agent puts the entity on the navmesh and
      the physics manager moves the capsule there with setKinematicTarget. Cheap, others
      bump into it, but the navmesh alone keeps it out of walls
    - 1: a PhysX character controller. The agent sets the velocity, gravity is applied
      here, and the character manager moves the controller, which sweeps against the
      level every physics step. Collides with everything, and costs a lot more

    The characters are footmen. Their walk clip loops once their model is loaded, played
    as fast as they actually move, so their feet keep up and they stand still when they stop.

    The spawned entities go with the play session, stopping resets the world.

    @copyright
    (C) 2026 Individual contributors, see AUTHORS file
*/
//------------------------------------------------------------------------------
#include "core/refcounted.h"
#include "core/singleton.h"
#include "game/manager.h"
#include "game/world.h"
#include "game/filter.h"
#include "core/cvar.h"

namespace Demo
{

class NavDemoManager : public Game::Manager
{
    __DeclareClass(NavDemoManager)
    __DeclareSingleton(NavDemoManager)
public:
    NavDemoManager();
    virtual ~NavDemoManager();

    void OnActivate() override;
    void OnDeactivate() override;
    void OnFrame() override;

private:
    void Spawn(Game::World* world);
    /// loop the walk clip of the footmen whose characters are set up, and keep its rate at their speed
    void Animate(Game::World* world);

    Game::Filter agentFilter;
    /// 1 spawns characters with a PhysX character controller, 0 with a kinematic capsule
    Core::CVar* useCharacterController = nullptr;
    Util::Array<Game::Entity> spawned;
    /// the spawned entities whose walk clip plays
    Util::Array<Game::Entity> walking;
    bool playing = false;
};

} // namespace Demo
