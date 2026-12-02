//------------------------------------------------------------------------------
//  main.cc
//  (C) 2020 Individual contributors, see AUTHORS file
//------------------------------------------------------------------------------
#define NEBULA_EDITOR_ENABLED

#include "application/stdneb.h"
#include "system/appentry.h"
#include "basegamefeature/basegamefeatureunit.h"
#include "graphicsfeature/graphicsfeatureunit.h"
#include "physicsfeature/physicsfeatureunit.h"
#include "appgame/gameapplication.h"
#include "demogamefeatureunit.h"
#include "gamestatemanager.h"
#include "profiling/profiling.h"
#include "audiofeature/audiofeatureunit.h"
#include "navigationfeature/navigationfeatureunit.h"

#ifdef NEBULA_EDITOR_ENABLED
// The editor, picked with -neweditor. Its viewport comes from the graphics feature
#include "neweditor/core/editorfeatureunit.h"
#include "editorassets/assetsfeatureunit.h"
#endif

#include "nflatbuffer/nebula_flat.h"
#include "nflatbuffer/flatbufferinterface.h"
#include "flat/options/levelsettings.h"

ImplementNebulaApplication();

using namespace Core;


class NebulaDemoApplication : public App::GameApplication
{
private:
    /// setup game features
    void SetupGameFeatures()
    {
#if NEBULA_ENABLE_PROFILING
        Profiling::ProfilingRegisterThread();
#endif
        this->graphicsFeature = GraphicsFeature::GraphicsFeatureUnit::Create();
        this->graphicsFeature->SetCmdLineArgs(this->GetCmdLineArgs());
        this->gameServer->AttachGameFeature(this->graphicsFeature);

        this->physicsFeature = PhysicsFeature::PhysicsFeatureUnit::Create();
        this->gameServer->AttachGameFeature(this->physicsFeature);

        this->audioFeature = AudioFeature::AudioFeatureUnit::Create();
        this->audioFeature->SetCmdLineArgs(this->GetCmdLineArgs());
        this->gameServer->AttachGameFeature(this->audioFeature);

        this->navigationFeature = NavigationFeature::NavigationFeatureUnit::Create();
        this->gameServer->AttachGameFeature(this->navigationFeature);

        this->demoFeatureUnit = Demo::DemoGameFeatureUnit::Create();
        this->gameServer->AttachGameFeature(this->demoFeatureUnit);

#ifdef NEBULA_EDITOR_ENABLED
        if (this->GetCmdLineArgs().GetBoolFlag("-editor"))
        {
            // The asset side registers its panels before the editor opens, so it goes first
            this->assetsFeatureUnit = Editor::AssetsFeatureUnit::Create();
            this->gameServer->AttachGameFeature(this->assetsFeatureUnit);

            // Runs without -editor: the editor draws into the game's own UI pass
            this->editorFeatureUnit = Editor::EditorFeatureUnit::Create();
            this->gameServer->AttachGameFeature(this->editorFeatureUnit);
        }
#endif
        IO::URI tablePath = "proj:work/data/tables/base_level.json"_uri;
        CompileFlatbuffer(App::LevelSettings, tablePath, "tbl:app");
    }
    /// cleanup game features
    void CleanupGameFeatures()
    {
#ifdef NEBULA_EDITOR_ENABLED
        // The editor goes first, because it releases the panels the graphics feature gave it
        if (this->editorFeatureUnit != nullptr)
        {
            this->gameServer->RemoveGameFeature(this->editorFeatureUnit);
            this->editorFeatureUnit = nullptr;
        }
        if (this->assetsFeatureUnit != nullptr)
        {
            this->gameServer->RemoveGameFeature(this->assetsFeatureUnit);
            this->assetsFeatureUnit = nullptr;
        }
#endif
        this->gameServer->RemoveGameFeature(this->physicsFeature);
        this->gameServer->RemoveGameFeature(this->graphicsFeature);
        this->gameServer->RemoveGameFeature(this->demoFeatureUnit);
        this->gameServer->RemoveGameFeature(this->audioFeature);
        this->gameServer->RemoveGameFeature(this->navigationFeature);
        this->audioFeature = nullptr;
        this->navigationFeature = nullptr;
        this->physicsFeature = nullptr;
        this->graphicsFeature = nullptr;
        this->demoFeatureUnit = nullptr;

    }

    Ptr<GraphicsFeature::GraphicsFeatureUnit> graphicsFeature;
    Ptr<PhysicsFeature::PhysicsFeatureUnit> physicsFeature;
    Ptr<AudioFeature::AudioFeatureUnit> audioFeature;
    Ptr<NavigationFeature::NavigationFeatureUnit> navigationFeature;
    Ptr<Demo::DemoGameFeatureUnit> demoFeatureUnit;

#ifdef NEBULA_EDITOR_ENABLED
    Ptr<Editor::EditorFeatureUnit> editorFeatureUnit;
    Ptr<Editor::AssetsFeatureUnit> assetsFeatureUnit;
#endif
};

//------------------------------------------------------------------------------
/**
*/
void
NebulaMain(const Util::CommandLineArgs& args)
{
    NebulaDemoApplication gameApp;
    gameApp.SetCompanyName("Gscept");
    gameApp.SetAppTitle("Nebula demo");
    gameApp.SetCmdLineArgs(args);

    if (!gameApp.Open())
    {
        return;
    }

    gameApp.Run();
    gameApp.Close();
    Core::SysFunc::Exit(0);
}
