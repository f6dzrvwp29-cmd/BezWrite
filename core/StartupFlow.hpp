#pragma once
#include <string>
#include <utility>
namespace bezwrite {
enum class StartupStage {Idle,CheckingResources,PreparingMenu,Ready,Failed};
class StartupFlow {
public:
    StartupStage stage()const{return stage_;}
    bool busy()const{return stage_==StartupStage::CheckingResources||stage_==StartupStage::PreparingMenu;}
    const std::string& error()const{return error_;}
    bool begin(){if(busy()||stage_==StartupStage::Ready)return false;error_.clear();stage_=StartupStage::CheckingResources;return true;}
    bool resourcesReady(){if(stage_!=StartupStage::CheckingResources)return false;stage_=StartupStage::PreparingMenu;return true;}
    bool menuReady(){if(stage_!=StartupStage::PreparingMenu)return false;stage_=StartupStage::Ready;return true;}
    bool fail(std::string error){if(!busy())return false;error_=error.empty()?"Не удалось подготовить приложение":std::move(error);stage_=StartupStage::Failed;return true;}
    void reset(){stage_=StartupStage::Idle;error_.clear();}
private:
    StartupStage stage_=StartupStage::Idle;
    std::string error_;
};
}
