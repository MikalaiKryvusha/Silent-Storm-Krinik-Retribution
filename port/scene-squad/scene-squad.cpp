#include "scene-squad.h"

#include <cmath>
#include <utility>

namespace kr {
bool readSquad(std::istream& input,std::vector<SquadActor>& members)
{
    unsigned count;
    if (!(input>>count) || count>2) return false;
    std::vector<SquadActor> decoded;
    bool used[3]{};
    for (unsigned i=0;i<count;++i) {
        SquadActor actor{};
        unsigned partCount;
        if (!(input>>actor.name>>actor.persona>>actor.slot>>actor.selected>>actor.skeleton>>actor.bind>>actor.clip>>actor.progress
                  >>actor.position[0]>>actor.position[1]>>actor.position[2]>>actor.yaw>>partCount) ||
            actor.slot<1 || actor.slot>2 || used[actor.slot] || actor.skeleton<=0 || actor.bind<=0 || actor.clip<=0 ||
            partCount<1 || partCount>16 || !std::isfinite(actor.progress) || actor.progress<0 || actor.progress>1 ||
            !std::isfinite(actor.yaw)) return false;
        if (!((actor.name=="Rocco" && actor.persona==53) || (actor.name=="Klaus" && actor.persona==14))) return false;
        for (auto v:actor.position) if (!std::isfinite(v)) return false;
        used[actor.slot]=true;
        for (unsigned j=0;j<partCount;++j) {
            SquadPart part;
            if (!(input>>part.path>>part.diffuse>>part.rigid) || part.diffuse<=0 || part.path.find("..")!=std::string::npos) return false;
            const auto prefix=part.rigid ? "/"+actor.name+"/" : "/Geometries/";
            if (part.path.compare(0,prefix.size(),prefix)!=0) return false;
            actor.parts.push_back(std::move(part));
        }
        decoded.push_back(std::move(actor));
    }
    input>>std::ws;
    if (!input.eof()) return false;
    members=std::move(decoded);
    return true;
}
}
