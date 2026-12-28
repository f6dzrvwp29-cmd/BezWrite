#include "MachReader.hpp"
#include <mach/vm_map.h>
#include <mach/mach_error.h>
#include <mach/task_info.h>
#include <array>
namespace bezwrite {
bool MachReader::attachSelf(std::string& reason) {
    detach();
    auto port=mach_task_self();
    auto result=mach_port_mod_refs(port,port,MACH_PORT_RIGHT_SEND,1);
    if(result!=KERN_SUCCESS){reason="Не удалось удержать task-port собственного процесса";return false;}
    {std::lock_guard lock(mutex_);task_=port;}
    reason="Чтение собственного процесса";return true;
}
bool MachReader::attach(int pid,std::string& reason) {
    detach();
    if(pid<=0){reason="PID должен быть больше нуля";return false;}
    mach_port_t port=MACH_PORT_NULL;
    auto result=task_for_pid(mach_task_self(),pid,&port);
    if(result!=KERN_SUCCESS||port==MACH_PORT_NULL){
        reason="Ошибка доступа к процессу (task_for_pid): "+std::string(mach_error_string(result));return false;
    }
    {std::lock_guard lock(mutex_);task_=port;}
    reason="iOS разрешила доступ к процессу";return true;
}
void MachReader::detach() {
    std::lock_guard lock(mutex_);
    if(task_!=MACH_PORT_NULL)mach_port_deallocate(mach_task_self(),task_);
    task_=MACH_PORT_NULL;
}
bool MachReader::read(Address address,std::span<std::byte> destination)const {
    if(destination.empty()||destination.size()>1024*1024||!checkedAdd(address,destination.size()))return false;
    std::lock_guard lock(mutex_);
    if(task_==MACH_PORT_NULL)return false;
    vm_size_t actual=0;
    auto result=vm_read_overwrite(task_,static_cast<vm_address_t>(address),static_cast<vm_size_t>(destination.size()),reinterpret_cast<vm_address_t>(destination.data()),&actual);
    return result==KERN_SUCCESS&&actual==destination.size();
}
}

namespace bezwrite {
std::optional<Address> MachReader::imageBase(std::string_view basename,std::string& reason)const {
    task_dyld_info_data_t info{};mach_msg_type_number_t count=TASK_DYLD_INFO_COUNT;
    {
        std::lock_guard lock(mutex_);
        if(task_==MACH_PORT_NULL){reason="Нет подключения к процессу";return {};}
        auto result=task_info(task_,TASK_DYLD_INFO,reinterpret_cast<task_info_t>(&info),&count);
        if(result!=KERN_SUCCESS){reason="Не удалось получить список модулей (TASK_DYLD_INFO): "+std::string(mach_error_string(result));return {};}
    }
    struct ImageArray {std::uint32_t version,count;Address array;};
    ImageArray array{};
    if(!read(info.all_image_info_addr,std::as_writable_bytes(std::span(&array,1)))||array.count==0||array.count>1024||array.array<0x10000) {
        reason="Список модулей dyld повреждён или недоступен";return {};
    }
    struct Image {Address base,path,date;};
    static_assert(sizeof(Image)==24);
    std::vector<Image> images(array.count);
    if(!read(array.array,std::as_writable_bytes(std::span(images)))){reason="Не удалось прочитать список модулей dyld";return {};}
    for(auto image:images) {
        if(image.path<0x10000||image.base<0x10000)continue;
        std::string path;bool terminated=false;
        for(Address offset=0;offset<1024&&!terminated;offset+=32) {
            auto address=checkedAdd(image.path,offset);if(!address)break;
            std::array<char,32> bytes{};
            if(read(*address,std::as_writable_bytes(std::span(bytes)))) {
                for(char c:bytes){if(c==0){terminated=true;break;}path.push_back(c);}
            } else {
                // A valid C string may end at a page boundary. Retry only this chunk bytewise.
                for(Address j=0;j<32;++j) {
                    auto byteAddress=checkedAdd(*address,j);char c=0;
                    if(!byteAddress||!read(*byteAddress,std::as_writable_bytes(std::span(&c,1))))break;
                    if(c==0){terminated=true;break;}path.push_back(c);
                }
                if(!terminated)break;
            }
        }
        auto slash=path.find_last_of('/');std::string_view name=slash==std::string::npos?std::string_view(path):std::string_view(path).substr(slash+1);
        if(terminated&&name==basename){reason="Модуль найден по имени в списке dyld";return image.base;}
    }
    reason="Указанный модуль не найден в доступном списке dyld";return {};
}
}
