#pragma once
#include <string>
#include <utility>
namespace bezwrite {
class HUDLaunchFlow {
    enum class Stage {Idle,Starting,Ready,Waiting,Failed};
    Stage stage_=Stage::Idle;
    std::string error_;
public:
    bool busy()const{return stage_==Stage::Starting||stage_==Stage::Ready;}
    bool begin(){if(busy())return false;stage_=Stage::Starting;error_.clear();return true;}
    bool hostReady(){if(stage_!=Stage::Starting)return false;stage_=Stage::Ready;return true;}
    bool mayOpenGame()const{return stage_==Stage::Ready;}
    bool gameOpened(bool accepted){if(!mayOpenGame())return false;stage_=accepted?Stage::Waiting:Stage::Failed;if(!accepted)error_="iOS отклонила открытие игры";return true;}
    bool awaitingGame()const{return stage_==Stage::Waiting;}
    void fail(std::string reason){stage_=Stage::Failed;error_=std::move(reason);}
    const std::string& error()const{return error_;}
    void reset(){stage_=Stage::Idle;error_.clear();}
};
}
