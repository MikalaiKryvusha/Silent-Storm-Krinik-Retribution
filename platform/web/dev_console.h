#pragma once
#include "terrain_view.h"

namespace kr::web {
std::string runDeveloperMethod(const std::vector<std::string>& words, TerrainView& terrain,
                               const std::shared_ptr<IntroCampaign>& campaign, bool worldReady, unsigned frames, void (*actorChanged)());
}
