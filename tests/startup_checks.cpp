#include "StartupFlow.hpp"
#include "HUDLaunchFlow.hpp"
#include <stdexcept>
namespace {void require(bool ok,const char* text){if(!ok)throw std::runtime_error(text);}}
void startupChecks(){
    using namespace bezwrite;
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
