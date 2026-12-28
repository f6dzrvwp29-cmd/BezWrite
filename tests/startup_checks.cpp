#include "StartupFlow.hpp"
#include "HUDLaunchFlow.hpp"
#include "AppStorage.hpp"
#include "DiagnosticLog.hpp"
#include "Appearance.hpp"
#include <chrono>
#include <cmath>
#include <fstream>
#include <limits>
#include <fcntl.h>
#include <unistd.h>
#include <stdexcept>
namespace {void require(bool ok,const char* text){if(!ok)throw std::runtime_error(text);}}
void startupChecks(){
    using namespace bezwrite;
    Appearance appearance;appearance.palette=2;appearance.mode=1;
    auto restored=parseAppearance(serializeAppearance(appearance));
    require(restored&&restored->palette==2&&restored->mode==1,"accent and explicit mode persist independently of game profiles");
    require(!parseAppearance("bezwrite-appearance-9 2 1"),"future appearance format is rejected");
    require(!parseAppearance("bezwrite-appearance-2 99 0"),"unknown palette is rejected");
    require(!parseAppearance("bezwrite-appearance-2 1 2"),"system mode is no longer accepted");
    require(!parseAppearance("bezwrite-appearance-2 1 0 trailing"),"trailing appearance fields are rejected");
    auto migrated=parseAppearance("bezwrite-appearance-1 2 2 .8 1 1");
    require(migrated&&migrated->palette==2&&migrated->mode==0,"legacy system mode migrates to AMOLED and removed options are ignored");
    require(appearancePalette(Appearance{},false).background==0&&appearancePalette(Appearance{},false).surface==0,"AMOLED uses true black for the canvas and panels");
    require(appearancePalette(appearance,false).background!=0,"light mode retains a light canvas");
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
    const auto logPath=documents/"diagnostics.log";
    int logFD=open(logPath.c_str(),O_CREAT|O_RDWR|O_APPEND,0600);
    require(logFD>=0,"diagnostic log opens in app-owned directory");
    require(appendDiagnosticLog(logFD,"first\n",storageError,16),"diagnostics persist first event");
    require(appendDiagnosticLog(logFD,"second\n",storageError,16),"diagnostics append without replacing earlier events");
    require(!appendDiagnosticLog(logFD,"oversized record\n",storageError,16)&&storageError==std::errc::file_too_large,"diagnostic size limit drops a complete record instead of splitting UTF8");
    close(logFD);
    {std::ifstream log(logPath);std::string value((std::istreambuf_iterator<char>(log)),{});require(value=="first\nsecond\n","log preserves events after reaching size limit");}
    require(!appendDiagnosticLog(-1,"error\n",storageError)&&storageError==std::errc::bad_file_descriptor,"unavailable diagnostic descriptor reports failure");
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

