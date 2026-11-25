//------------------------------------------------------------------------------
//  navdemomanager.cc
//  (C) 2026 Individual contributors, see AUTHORS file
//------------------------------------------------------------------------------
#include "application/stdneb.h"
#include "navdemomanager.h"
#include "basegamefeature/components/position.h"
#include "basegamefeature/components/orientation.h"
#include "basegamefeature/components/velocity.h"
#include "basegamefeature/managers/timemanager.h"
#include "game/timesource.h"
#include "graphicsfeature/components/model.h"
#include "physicsfeature/components/physicsfeature.h"
#include "physicsfeature/physicsfeatureunit.h"
#include "physics/charactercontext.h"
#include "physicsinterface.h"
#include "navigationfeature/components/navigation.h"
#include "navigationfeature/managers/navigationmanager.h"
#include "navigationfeature/managers/agentmanager.h"
#include "navigationfeature/navquery.h"
#include "navigationfeature/navigationfeatureunit.h"
#include "math/scalar.h"
#include "characters/charactercontext.h"
#include "graphics/graphicsentity.h"

namespace Demo
{
__ImplementClass(Demo::NavDemoManager, 'DNav', Game::Manager);
__ImplementSingleton(NavDemoManager)

static constexpr int SpawnCount = 1024;
/// the model of the spawned characters, skinned, with its skeleton and animation next to it
static const char* FootmanModel = "building:Unit_Footman:mdl";
/// the clip of the footman which walks
static const char* WalkClip = "walk";
/// how fast the walk clip walks at its normal rate, in units per second. The clip plays faster or slower to match
static constexpr float WalkClipSpeed = 3.5f;

//------------------------------------------------------------------------------
/**
*/
NavDemoManager::NavDemoManager()
{
    __ConstructSingleton
}

//------------------------------------------------------------------------------
/**
*/
NavDemoManager::~NavDemoManager()
{
    __DestructSingleton
}

//------------------------------------------------------------------------------
/**
*/
void
NavDemoManager::OnActivate()
{
    Game::Manager::OnActivate();
    this->agentFilter = Game::FilterBuilder()
        .Including<const Game::Entity, const NavigationFeature::NavAgent>()
        .Build();
    this->useCharacterController = Core::CVarCreate(Core::CVar_Int, "demo_nav_character_controller", "0",
        "Navigation demo characters: (0) kinematic capsule moved with setKinematicTarget, (1) PhysX character controller. Read when play starts");
}

//------------------------------------------------------------------------------
/**
*/
void
NavDemoManager::OnDeactivate()
{
    Game::DestroyFilter(this->agentFilter);
    Game::Manager::OnDeactivate();
}

//------------------------------------------------------------------------------
/**
    Characters with a capsule the size of the agent kind, at random points of the first loaded navmesh
*/
void
NavDemoManager::Spawn(Game::World* world)
{
    Navigation::NavMeshId navMesh = Navigation::InvalidNavMeshId;
    for (const NavigationFeature::ActiveNavMesh& active : NavigationFeature::GetActiveNavMeshes())
    {
        if (active.world == world && NavigationFeature::IsNavMeshLoaded(active))
        {
            navMesh = active.resource;
            break;
        }
    }
    if (navMesh == Navigation::InvalidNavMeshId)
    {
        return;
    }

    Navigation::StreamNavMeshCache* cache = NavigationFeature::GetNavMeshCache();
    const Navigation::AgentT& kind = cache->GetAgent(navMesh);
    Physics::CharacterCreateInfo info;
    info.type = Physics::ColliderType_Capsule;
    info.capsule.radius = Math::max(kind.agent_radius * 0.9f, 0.1f);
    info.capsule.height = Math::max(kind.agent_height - 2.0f * info.capsule.radius, 0.1f);
    info.capsule.constrainClimbing = false;
    info.stepOffset = Math::min(Math::max(kind.agent_max_climb, 0.05f), info.capsule.height);
    const float centerHeight = info.capsule.radius + info.capsule.height * 0.5f + info.contactOffset;
    const IndexT scene = PhysicsFeature::PhysicsFeatureUnit::Instance()->SceneForWorld(world);
    const bool characterController = Core::CVarReadInt(this->useCharacterController) != 0;

    // a capsule of the same size for the kinematic body. PhysX capsules lie along x, a quarter turn
    // around z stands it up, and it is lifted so its bottom is at the foot of the entity
    PhysicsFeature::Rigidbody body;
    body.actorType = PhysicsFeature::ActorType::Kinematic;
    PhysicsFeature::CapsuleCollider capsule;
    capsule.radius = info.capsule.radius;
    capsule.halfHeight = info.capsule.height * 0.5f;
    capsule.localPosition = Math::vec3(0.0f, capsule.radius + capsule.halfHeight, 0.0f);
    capsule.localOrientation = Math::rotationquataxis(Math::vec3(0.0f, 0.0f, 1.0f), N_PI * 0.5f);

    for (int i = 0; i < SpawnCount; i++)
    {
        Math::point point;
        if (!NavigationFeature::RandomPoint(navMesh, point))
        {
            break;
        }
        const Math::vec3 foot(point.x, point.y, point.z);

        Game::Entity const entity = world->CreateEntity();
        world->SetComponent<Game::Position>(entity, Game::Position(foot.x, foot.y, foot.z));
        world->SetComponent<Game::Orientation>(entity, Game::Orientation(Math::quat()));
        if (characterController)
        {
            // the agent sets the velocity, the character manager moves the controller by it
            world->AddComponent<Game::Velocity>(entity);
            PhysicsFeature::Character character;
            character.characterId = Physics::CharacterContext::CreateCharacter(foot + Math::vec3(0.0f, centerHeight, 0.0f), info, scene);
            world->AddComponent(entity, Game::GetComponentId<PhysicsFeature::Character>(), &character);
        }
        else
        {
            // without a velocity the agent sets the position, the physics manager hands it to the body as its kinematic target
            world->AddComponent(entity, Game::GetComponentId<PhysicsFeature::Rigidbody>(), &body);
            world->AddComponent(entity, Game::GetComponentId<PhysicsFeature::CapsuleCollider>(), &capsule);
        }

        NavigationFeature::NavAgent agent;
        agent.agentKind = kind.name.c_str();
        agent.maxSpeed = Math::rand(2.5f, 4.5f);
        world->AddComponent(entity, Game::GetComponentId<NavigationFeature::NavAgent>(), &agent);

        // without an animation and skeleton set, the model uses the ones exported with it
        GraphicsFeature::Model model;
        model.resource = FootmanModel;
        world->AddComponent(entity, Game::GetComponentId<GraphicsFeature::Model>(), &model);
        this->spawned.Append(entity);
    }
    if (!this->spawned.IsEmpty())
    {
        n_printf("NavDemoManager: spawned %d characters with %s on navmesh '%s' for agent kind '%s'\n",
            this->spawned.Size(), characterController ? "character controllers" : "kinematic capsules", cache->GetName(navMesh).Value(), kind.name.c_str());
    }
}

//------------------------------------------------------------------------------
/**
    The character of a model is set up when the model has loaded, a few frames after the entity
    is made. Until then the footman has no clips to play
*/
void
NavDemoManager::Animate(Game::World* world)
{
    for (Game::Entity entity : this->spawned)
    {
        if (!world->IsValid(entity) || !world->HasComponent<GraphicsFeature::Model>(entity))
        {
            continue;
        }
        const Graphics::GraphicsEntityId gid = world->GetComponent<GraphicsFeature::Model>(entity).graphicsEntityId;
        if (gid == Graphics::InvalidGraphicsEntityId || !Characters::CharacterContext::IsEntityRegistered(gid))
        {
            continue;
        }

        if (this->walking.FindIndex(entity) == InvalidIndex)
        {
            // looked up by name, a name the animation doesn't have is not found rather than asserted on
            Util::FixedArray<CoreAnimation::AnimClip> clips;
            Characters::CharacterContext::QueryClips(gid, clips);
            IndexT walk = InvalidIndex;
            for (IndexT i = 0; i < clips.Size(); i++)
            {
                if (clips[i].GetName() == Util::StringAtom(WalkClip))
                {
                    walk = i;
                    break;
                }
            }
            if (walk == InvalidIndex)
            {
                n_warning("NavDemoManager: '%s' has no clip '%s'\n", FootmanModel, WalkClip);
                this->walking.Append(entity);
                continue;
            }
            // a loop count of 0 loops for ever, the clip replaces the one the model started with
            Characters::CharacterContext::PlayClip(gid, nullptr, walk, 0, Characters::EnqueueMode::Replace, 1.0f, 0, 0.0f, 0.2f);
            this->walking.Append(entity);
        }

        // the feet keep up with how fast the agent really walks. A rate of 0 would sample the first frame of the
        // clip, and the track couldn't keep its time going back from it, standing still crawls along instead.
        // The rate goes in steps, every change rescales the time of the track
        const Math::vec3 velocity = NavigationFeature::GetAgentVelocity(world, entity);
        const float speed = Math::length(Math::vec3(velocity.x, 0.0f, velocity.z));
        const float rate = Math::max(Math::round(speed / WalkClipSpeed * 20.0f) / 20.0f, 0.05f);
        Characters::CharacterContext::SetTrackTimeFactor(gid, 0, rate);
    }
}

//------------------------------------------------------------------------------
/**
*/
void
NavDemoManager::OnFrame()
{
    Game::World* world = Game::GetWorld(WORLD_DEFAULT);
    Game::TimeSource* time = Game::Time::GetTimeSource(TIMESOURCE_GAMEPLAY);
    if (world == nullptr || time == nullptr)
    {
        return;
    }

    // in the editor the world only plays between play and stop, and stop resets it
    if (world->mode != Game::PlayMode)
    {
        this->playing = false;
        this->spawned.Clear();
        this->walking.Clear();
        return;
    }
    const float dt = (float)time->frameTime;
    // until a navmesh is loaded, a level without one spawns nothing
    this->playing = true;
    if (this->spawned.IsEmpty())
    {
        this->Spawn(world);
    }
    this->Animate(world);
    if (dt <= 0.0f)
    {
        return;
    }

    // gravity is the game's, the controller only finds the ground when something moves it into it
    for (Game::Entity entity : this->spawned)
    {
        if (!world->IsValid(entity) || !world->HasComponent<Game::Velocity>(entity) || !world->HasComponent<PhysicsFeature::Character>(entity))
        {
            continue;
        }
        Game::Velocity velocity = world->GetComponent<Game::Velocity>(entity);
        if (world->GetComponent<PhysicsFeature::Character>(entity).isGrounded)
        {
            velocity.y = Math::min(velocity.y, -0.5f);
        }
        else
        {
            velocity.y = Math::max(velocity.y - 9.81f * dt, -30.0f);
        }
        world->SetComponent<Game::Velocity>(entity, velocity);
    }

    // every agent which isn't walking anywhere gets a new spot to walk to
    Game::Dataset data = world->Query(this->agentFilter);
    for (int v = 0; v < data.numViews; v++)
    {
        const Game::Dataset::View& view = data.views[v];
        const Game::Entity* entities = (const Game::Entity*)view.buffers[0];
        for (IndexT i = 0; i < view.numInstances; i++)
        {
            const Game::Entity entity = entities[i];
            if (NavigationFeature::GetMoveState(world, entity) == NavigationFeature::MoveState::Moving)
            {
                continue;
            }
            const NavigationFeature::NavAgent& agent = world->GetComponent<NavigationFeature::NavAgent>(entity);
            const Navigation::NavMeshId navMesh = NavigationFeature::FindNavMesh(world, agent.agentKind);
            Math::point target;
            if (navMesh != Navigation::InvalidNavMeshId && NavigationFeature::RandomPoint(navMesh, target))
            {
                NavigationFeature::SetMoveTarget(world, entity, target);
            }
        }
    }
}

} // namespace Demo
