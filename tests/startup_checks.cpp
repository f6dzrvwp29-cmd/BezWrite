#include "StartupFlow.hpp"
#include "HUDLaunchFlow.hpp"
#include "AppStorage.hpp"
#include <chrono>
#include <fstream>
#include <stdexcept>
namespace {void require(bool ok,const char* text){if(!ok)throw std::runtime_error(text);}}
void startupChecks(){
    using namespace bezwrite;
    namespace fs=std::filesystem;
    const auto root=fs::temp_directory_path()/("bezwrite-storage-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    require(fs::create_directory(root),"storage fixture has its own directory");
    struct Cleanup {fs::path path;~Cleanup(){std::error_code ignored;fs::remove_all(path,ignored);}} cleanup{root};
    std::error_code storageError;
    const auto documents=root/"container"/"Documents";
    require(prepareDataDirectory(documents,storageError)&&!storageError,"first launch creates missing Documents and parents");
    {std::ofstream lock(documents/".BezWrite.hud.lock");require(bool(lock),"prepared Documents permits creation of HUD lock");}
    {std::ofstream profile(documents/"BezWrite.profiles");profile<<"saved profile";}
    storageError=std::make_error_code(std::errc::permission_denied);
    require(prepareDataDirectory(documents,storageError)&&!storageError,"repeat launch accepts existing directory and clears old error");
    {std::ifstream profile(documents/"BezWrite.profiles");std::string value;std::getline(profile,value);require(value=="saved profile","directory preparation preserves saved profiles");}
    const auto blocked=root/"file";
    {std::ofstream file(blocked);file<<"keep";}
    require(!prepareDataDirectory(blocked,storageError)&&bool(storageError),"file in place of Documents is reported");
    require(!prepareDataDirectory(blocked/"Documents",storageError)&&bool(storageError),"non-directory parent is reported");
    require(!prepareDataDirectory({},storageError)&&storageError==std::errc::invalid_argument,"missing data path is rejected");
    require(!prepareDataDirectory("relative/Documents",storageError)&&storageError==std::errc::invalid_argument,"relative data path cannot write into working directory");
    HUDLaunchFlow hud;
    require(!hud.mayOpenGame(),"URL launch requires HUD readiness");
    require(hud.begin()&&!hud.begin(),"HUD launch rejects repeated Start");
    require(!hud.mayOpenGame(),"spawning a process is not HUD readiness");
    hud.fail("HUD denied");require(!hud.mayOpenGame()&&!hud.busy(),"HUD failure blocks game launch");
    require(hud.begin()&&hud.hostReady()&&hud.mayOpenGame(),"acknowledged HUD permits game launch");
    require(hud.gameOpened(true)&&hud.awaitingGame()&&!hud.busy(),"openURL acceptance waits for game data");
    hud.reset();require(!hud.hostReady()&&!hud.gameOpened(true),"stale acknowledgements cannot finish an idle launch");
    require(hud.begin()&&hud.hostReady()&&hud.gameOpened(false)&&!hud.awaitingGame(),"URL rejection is a failed launch");
    StartupFlow flow;
    require(!flow.busy()&&flow.stage()==StartupStage::Idle,"loader starts idle");
    require(!flow.menuReady()&&!flow.resourcesReady(),"loader cannot skip validation");
    require(flow.begin()&&flow.busy(),"loader begins validation");
    require(!flow.begin()&&!flow.menuReady(),"loader rejects duplicate starts and early success");
    require(flow.fail("profile error")&&!flow.busy()&&flow.error()=="profile error","loader surfaces resource failure");
    require(!flow.menuReady()&&!flow.resourcesReady(),"loader failure cannot become success");
    require(flow.begin()&&flow.error().empty()&&flow.resourcesReady(),"loader retries and prepares menu");
    require(!flow.resourcesReady()&&flow.busy(),"loader cannot complete resources twice");
    require(flow.fail("graphics error")&&flow.stage()==StartupStage::Failed,"loader surfaces renderer failure");
    require(flow.begin()&&flow.resourcesReady()&&flow.menuReady()&&!flow.busy(),"loader reaches ready only after both phases");
    require(!flow.begin(),"ready loader rejects another startup before returning");
    flow.reset();require(flow.stage()==StartupStage::Idle&&flow.error().empty(),"loader return resets state");
    require(flow.begin(),"loader starts after return");flow.reset();
    require(!flow.resourcesReady()&&!flow.menuReady(),"cancelled startup cannot advance");
}

