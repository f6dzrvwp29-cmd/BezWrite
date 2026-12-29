#include "StartupFlow.hpp"
#include "HUDLaunchFlow.hpp"
#include "AppStorage.hpp"
#include "DiagnosticLog.hpp"
#include "Appearance.hpp"
#include "HUDReadiness.hpp"
#include "LaunchRetryGate.hpp"
#include <chrono>
#include <cmath>
#include <fstream>
#include <limits>
#include <fcntl.h>
#include <unistd.h>
#include <stdexcept>
#include <thread>
namespace {void require(bool ok,const char* text){if(!ok)throw std::runtime_error(text);}}
void startupChecks(){
    using namespace bezwrite;
    {
        LaunchRetryGate gate;
        const auto start=LaunchRetryGate::Clock::time_point{};
        require(gate.remaining(start).count()==0,"initial HUD launch is not delayed");
        gate.recordResult(EPERM,start);
        require(gate.remaining(start).count()==5,"permission denial delays retries for five seconds");
        require(gate.remaining(start+std::chrono::milliseconds(4999)).count()==1,"retry delay rounds up until expiry");
        require(gate.remaining(start+std::chrono::seconds(5)).count()==0,"retry delay expires at its deadline");
        gate.recordResult(EACCES,start);
        require(gate.remaining(start).count()==5,"access denial also delays retries");
        gate.recordResult(EINVAL,start);
        require(gate.remaining(start).count()==0,"unrelated spawn errors do not impose a permission delay");
        gate.recordResult(EPERM,start);gate.recordResult(0,start);
        require(gate.remaining(start).count()==0,"successful launch clears previous delay");
    }
    {
        struct Pipe {
            int fd[2];
            Pipe(){require(pipe(fd)==0,"readiness test pipe opens");}
            ~Pipe(){close(fd[0]);if(fd[1]>=0)close(fd[1]);}
            void finish(){close(fd[1]);fd[1]=-1;}
        };
        std::atomic<std::uint64_t> generation=7;
        {
            Pipe pipe;
            require(write(pipe.fd[1],"READY\n",6)==6,"readiness test writes acknowledgement");pipe.finish();
            require(readHUDReply(pipe.fd[0],std::chrono::seconds(1),generation,7)=="READY\n","ready acknowledgement is preserved");
        }
        {
            Pipe pipe;
            std::jthread writer([&]{
                write(pipe.fd[1],"REA",3);std::this_thread::sleep_for(std::chrono::milliseconds(20));write(pipe.fd[1],"DY\n",3);
            });
            require(readHUDReply(pipe.fd[0],std::chrono::seconds(1),generation,7)=="READY\n","partial pipe reads assemble one acknowledgement");
        }
        {
            Pipe pipe;
            require(write(pipe.fd[1],"ERROR:host failed\n",18)==18,"readiness test writes host error");pipe.finish();
            require(readHUDReply(pipe.fd[0],std::chrono::seconds(1),generation,7)=="ERROR:host failed\n","child error survives the readiness channel");
        }
        {
            Pipe pipe;
            std::jthread cancel([&]{std::this_thread::sleep_for(std::chrono::milliseconds(30));++generation;});
            const auto began=std::chrono::steady_clock::now();
            require(readHUDReply(pipe.fd[0],std::chrono::milliseconds(1200),generation,7).empty(),"cancelled readiness is never accepted");
            require(std::chrono::steady_clock::now()-began<std::chrono::milliseconds(600),"cancelled readiness wait must stop promptly instead of waiting for timeout");
        }
        {
            Pipe pipe;pipe.finish();
            require(readHUDReply(pipe.fd[0],std::chrono::seconds(1),generation,generation.load()).empty(),"closed readiness pipe cannot report success");
        }
        {
            Pipe pipe;const auto began=std::chrono::steady_clock::now();
            require(readHUDReply(pipe.fd[0],std::chrono::milliseconds(180),generation,generation.load()).empty(),"silent readiness channel times out without success");
            require(std::chrono::steady_clock::now()-began>=std::chrono::milliseconds(120),"one empty poll must not terminate the full readiness deadline");
        }
    }
    Appearance appearance;appearance.palette=2;appearance.mode=1;
    auto restored=parseAppearance(serializeAppearance(appearance));
    require(restored&&restored->palette==2&&restored->mode==1,"accent and explicit mode persist independently of game profiles");
    auto expressive=parseAppearance("bezwrite-appearance-3 3 2 1 0");
    require(expressive&&expressive->palette==3&&expressive->mode==0&&expressive->motion==2&&!expressive->ambient,"expressive appearance restores OLED theme and ambient option");
    auto expressiveRoundTrip=parseAppearance(serializeAppearance(*expressive));
    require(expressiveRoundTrip&&expressiveRoundTrip->mode==0&&expressiveRoundTrip->motion==2&&!expressiveRoundTrip->ambient,"expressive settings survive serialization");
    Appearance english=appearance;english.language=1;
    auto englishRoundTrip=parseAppearance(serializeAppearance(english));
    require(englishRoundTrip&&englishRoundTrip->language==1&&englishRoundTrip->palette==2&&englishRoundTrip->mode==1,"language and accent survive appearance serialization");
    auto explicitEnglish=parseAppearance("bezwrite-appearance-4 2 1 2 1 1");
    require(explicitEnglish&&explicitEnglish->language==1,"appearance v4 accepts English");
    require(parseAppearance("bezwrite-appearance-3 2 1 2 1")&&parseAppearance("bezwrite-appearance-3 2 1 2 1")->language==0,"legacy appearance defaults to Russian");
    require(!parseAppearance("bezwrite-appearance-4 1 0 2 1 3"),"invalid language is rejected");
    require(!parseAppearance("bezwrite-appearance-3 1 2 9 1"),"invalid animation intensity is rejected");
    require(!parseAppearance("bezwrite-appearance-3 1 2 2 8"),"ambient toggle must be boolean");
    auto previousAppearance=parseAppearance("bezwrite-appearance-2 2 0");
    require(previousAppearance&&previousAppearance->mode==0&&previousAppearance->motion==2&&previousAppearance->ambient,"previous appearance preserves OLED and gains effect defaults");
    require(!appearanceMotionEnabled(*expressive,true),"system Reduce Motion overrides expressive animation preferences");
    require(appearanceMotionEnabled(*expressive,false)&&!appearanceAmbientEnabled(*expressive,false),"ambient effects can be disabled independently of transitions");
    require(!parseAppearance("bezwrite-appearance-9 2 1"),"future appearance format is rejected");
    require(!parseAppearance("bezwrite-appearance-2 99 0"),"unknown palette is rejected");
    auto removedDark=parseAppearance("bezwrite-appearance-2 1 2");
    require(removedDark&&removedDark->mode==0,"removed material dark mode migrates to OLED");
    require(!parseAppearance("bezwrite-appearance-2 1 0 trailing"),"trailing appearance fields are rejected");
    auto migrated=parseAppearance("bezwrite-appearance-1 2 2 .8 1 1");
    require(migrated&&migrated->palette==2&&migrated->mode==0,"legacy system mode migrates to OLED and removed options are ignored");
    Appearance oled;oled.mode=0;
    require(appearancePalette(oled,false).background==0&&appearancePalette(oled,false).surface==0,"OLED uses true black for the canvas and panels");
    Appearance materialDark;materialDark.mode=2;
    require(appearancePalette(materialDark,false).background==0&&!appearancePalette(materialDark,true).light,"removed material dark migrates to OLED");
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
    require(appendDiagnosticLog(logFD,std::string(300*1024,'x'),storageError),"extended diagnostics accept records beyond the old 256KiB cap");
    struct stat diagnosticStatus{};
    require(fstat(logFD,&diagnosticStatus)==0,"diagnostic file size available");
    const auto remaining=diagnosticLogLimit-static_cast<std::size_t>(diagnosticStatus.st_size);
    require(appendDiagnosticLog(logFD,std::string(remaining,'y'),storageError),"diagnostics accept exactly the configured file limit");
    require(!appendDiagnosticLog(logFD,"overflow",storageError)&&storageError==std::errc::file_too_large,"full diagnostic file rejects further records");
    require(ftruncate(logFD,13)==0,"restore short diagnostic fixture");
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

