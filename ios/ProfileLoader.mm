#include "ProfileLoader.hpp"
#include <charconv>
#include <cmath>
#include <stdexcept>
namespace bezwrite {
namespace {
Address number(id value) {
    if([value isKindOfClass:NSString.class]) {
        std::string text=[(NSString*)value UTF8String];
        if(text.empty())throw std::runtime_error("Числовая строка пустая");
        int radix=10;if(text.starts_with("0x")){text.erase(0,2);radix=16;}
        Address result{};auto parsed=std::from_chars(text.data(),text.data()+text.size(),result,radix);
        if(parsed.ec!=std::errc{}||parsed.ptr!=text.data()+text.size())throw std::runtime_error("Неверная запись числа");
        return result;
    }
    if([value isKindOfClass:NSNumber.class]) {
        if(CFGetTypeID((__bridge CFTypeRef)value)==CFBooleanGetTypeID())throw std::runtime_error("Вместо адреса передано логическое значение");
        double v=[value doubleValue];
        if(!std::isfinite(v)||v<0||v>4294967295.0||std::floor(v)!=v)throw std::runtime_error("Для 64-разрядного адреса используйте строку hex");
        return Address(v);
    }
    throw std::runtime_error("Ожидается число или строка hex");
}
std::string text(id value) {
    if(!value||value==NSNull.null)return {};
    if(![value isKindOfClass:NSString.class]||[(NSString*)value length]>1024)throw std::runtime_error("Недопустимый текст в профиле");
    const char* utf8=[(NSString*)value UTF8String];if(!utf8)throw std::runtime_error("Не удалось получить текст UTF-8");return utf8;
}
NSDictionary* object(id value) {
    if(!value||value==NSNull.null)return @{};
    if(![value isKindOfClass:NSDictionary.class])throw std::runtime_error("Ожидается объект JSON с профилем");
    return value;
}
Path path(id value) {
    if(!value||value==NSNull.null)return {};
    if(![value isKindOfClass:NSArray.class]||[(NSArray*)value count]>16)throw std::runtime_error("В цепочке адресов больше 16 элементов");
    Path result;for(id item in (NSArray*)value)result.push_back(number(item));return result;
}
std::optional<Address> optionalNumber(id value) {
    return !value||value==NSNull.null?std::nullopt:std::optional<Address>(number(value));
}
ArrayLayout array(id value) {
    auto d=object(value);ArrayLayout result;
    result.pointer=path(d[@"pointer"]);result.count=path(d[@"count"]);
    result.dataOffset=optionalNumber(d[@"dataOffset"]);result.stride=optionalNumber(d[@"stride"]);
    if(d[@"indirect"]) {
        if(![d[@"indirect"] isKindOfClass:NSNumber.class])throw std::runtime_error("Поле indirect должно быть логическим");
        result.indirect=[d[@"indirect"] boolValue];
    }
    return result;
}
TextLayout stringLayout(id value) {
    auto d=object(value);TextLayout result;
    result.pointer=path(d[@"pointer"]);result.lengthOffset=optionalNumber(d[@"lengthOffset"]);result.dataOffset=optionalNumber(d[@"dataOffset"]);
    if(d[@"utf16"]) {
        if(![d[@"utf16"] isKindOfClass:NSNumber.class])throw std::runtime_error("Поле utf16 должно быть логическим");
        result.utf16=[d[@"utf16"] boolValue];
    }
    return result;
}
}
std::optional<Profile> loadProfile(NSData* data,std::string& reason) {
    if(!data||data.length>1024*1024){reason="Профиль отсутствует или превышает 1 МиБ";return {};}
    NSError* error=nil;
    id json=[NSJSONSerialization JSONObjectWithData:data options:0 error:&error];
    if(error){reason=error.localizedDescription.UTF8String;return {};}
    try {
        NSDictionary* d=object(json);
        if(number(d[@"schema"])!=1)throw std::runtime_error("Неподдерживаемая версия формата профиля");
        if(text(d[@"coordinates"])!="column-major-y-up-world-float32")throw std::runtime_error("Неподдерживаемая система координат");
        Profile p;
        auto decoder=text(d[@"decoder"]);
        if(decoder=="modemovsky-remaster-recovered")p.decoder=Decoder::RecoveredModemovsky;
        else if(!decoder.empty()&&decoder!="generic")throw std::runtime_error("Неизвестный декодер игры");
        if(d[@"moduleName"])p.moduleName=text(d[@"moduleName"]);
        if(p.moduleName.empty()||p.moduleName.size()>128||p.moduleName.find('/')!=std::string::npos)throw std::runtime_error("Неверное имя модуля");
        p.name=text(d[@"name"]);p.sourceBuild=text(d[@"sourceBuild"]);p.provenance=text(d[@"provenance"]);
        auto uuidString=text(d[@"moduleUuid"]);
        if(!uuidString.empty()) {
            NSUUID* uuid=[[NSUUID alloc]initWithUUIDString:[NSString stringWithUTF8String:uuidString.c_str()]];
            if(!uuid)throw std::runtime_error("Неверная запись UUID модуля");
            std::array<std::uint8_t,16> bytes;[uuid getUUIDBytes:bytes.data()];p.moduleUuid=bytes;
        }
        auto paths=object(d[@"paths"]);
        p.world=path(paths[@"world"]);p.camera=path(paths[@"camera"]);p.eye=path(paths[@"eye"]);p.yaw=path(paths[@"yaw"]);p.localEntity=path(paths[@"localEntity"]);
        auto fields=object(d[@"fields"]);
        p.feet=path(fields[@"feet"]);p.head=path(fields[@"head"]);p.team=path(fields[@"team"]);p.health=path(fields[@"health"]);
        p.maxHealth=path(fields[@"maxHealth"]);p.armor=path(fields[@"armor"]);p.ammo=path(fields[@"ammo"]);p.maxAmmo=path(fields[@"maxAmmo"]);p.visible=path(fields[@"visible"]);
        p.objectPosition=path(fields[@"objectPosition"]);p.objectKind=path(fields[@"objectKind"]);
        auto lists=object(d[@"arrays"]);
        p.entities=array(lists[@"entities"]);p.objects=array(lists[@"objects"]);p.bones=array(lists[@"bones"]);p.vertices=array(lists[@"vertices"]);p.indices=array(lists[@"indices"]);
        auto strings=object(d[@"strings"]);
        p.entityName=stringLayout(strings[@"name"]);p.weaponName=stringLayout(strings[@"weapon"]);p.objectName=stringLayout(strings[@"object"]);
        auto widths=object(d[@"fieldWidths"]);NSArray* keys=@[@"team",@"health",@"maxHealth",@"armor",@"ammo",@"maxAmmo"];
        for(NSUInteger i=0;i<keys.count;++i)if(widths[keys[i]]) {
            auto width=number(widths[keys[i]]);if(width!=1&&width!=2&&width!=4)throw std::runtime_error("Размер поля должен быть равен 1, 2 или 4 байтам");
            p.fieldWidths[i]=std::uint8_t(width);
        }
        id edges=d[@"skeletonEdges"];
        if(edges&&edges!=NSNull.null) {
            if(![edges isKindOfClass:NSArray.class]||[(NSArray*)edges count]>256)throw std::runtime_error("Неверный список связей скелета");
            for(id edge in (NSArray*)edges) {
                if(![edge isKindOfClass:NSArray.class]||[(NSArray*)edge count]!=2)throw std::runtime_error("Связь скелета должна содержать два индекса");
                auto a=number(edge[0]),b=number(edge[1]);if(a>=256||b>=256)throw std::runtime_error("Индекс кости выходит за допустимые пределы");
                p.skeletonEdges.push_back({std::uint16_t(a),std::uint16_t(b)});
            }
        }
        id grenadeKinds=d[@"grenadeKinds"];
        if(grenadeKinds&&grenadeKinds!=NSNull.null) {
            if(![grenadeKinds isKindOfClass:NSArray.class]||[(NSArray*)grenadeKinds count]>64)throw std::runtime_error("Неверное соответствие типов гранат");
            for(id kind in (NSArray*)grenadeKinds){auto n=number(kind);if(n>2147483647)throw std::runtime_error("Тип объекта выходит за допустимые пределы");p.grenadeKinds.push_back(int(n));}
        }
        reason=p.moduleUuid?"Профиль загружен; перед чтением будет проверен UUID модуля":"Профиль загружен без UUID модуля. Сначала прочитайте и подтвердите UUID";
        return p;
    } catch(const std::exception& e){reason=e.what();return {};}
}
}
