// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog_set.h"
#include "game/mission_generation_version.h"
#include "game/pack_compatibility.h"
#include "game/pack_contract.h"
#include "game/plot_scene_version.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>

namespace HackerElite {
namespace {

// Keep the feature names in version order so the index identifies the version.
constexpr auto plotSceneFeatures = std::to_array<std::string_view>({
    "plot-scene-v1",
    "plot-scene-v2",
    "plot-scene-v3",
    "plot-scene-v4",
    "plot-scene-v5",
    "plot-scene-v6",
    "plot-scene-v7",
    "plot-scene-v8",
    "plot-scene-v9",
    "plot-scene-v10",
    "plot-scene-v11",
    "plot-scene-v12",
    "plot-scene-v13",
    "plot-scene-v14",
    "plot-scene-v15",
    "plot-scene-v16",
    "plot-scene-v17",
    "plot-scene-v18",
    "plot-scene-v19",
    "plot-scene-v20",
    "plot-scene-v21",
    "plot-scene-v22",
    "plot-scene-v23",
    "plot-scene-v24",
    "plot-scene-v25",
    "plot-scene-v26",
    "plot-scene-v27",
    "plot-scene-v28",
    "plot-scene-v29",
    "plot-scene-v30",
    "plot-scene-v31",
    "plot-scene-v32",
    "plot-scene-v33",
    "plot-scene-v34",
    "plot-scene-v35",
    "plot-scene-v36",
    "plot-scene-v37",
    "plot-scene-v38",
    "plot-scene-v39",
    "plot-scene-v40",
    "plot-scene-v41",
});

constexpr auto featuresWithoutPrerequisites = std::to_array<std::string_view>({
    "pack-actor-account-effects-v1",
    "pack-company-stock-effects-v1",
    "session-clock-v2",
    "pack-board-housekeeping-v1",
    "pack-mission-offer-effects-v1",
    "world-mail-v13",
    "world-event-handlers-v1",
    "campaign-delivery-bank-v1",
    "campaign-infection-effects-v1",
    "campaign-state-v1",
    "plot-reply-v13",
    "plot-reply-v14",
    "plot-reply-v15",
    "plot-reply-v16",
    "plot-reply-v17",
    "plot-reply-v18",
    "plot-scene-admission-v1",
    "plot-site-visit-v1",
    "plot-site-visit-v2",
    "gateway-device-identity-v1",
    "agent-directory-launch-v1",
});

#include "pack_feature_prerequisites.inc"

bool supportsFeature(std::string_view feature) {
    static const auto prerequisites = nlohmann::json::parse(defaultFeaturePrerequisites);
    return prerequisites.contains(feature) ||
           std::ranges::find(featuresWithoutPrerequisites, feature) != featuresWithoutPrerequisites.end() ||
           std::ranges::find(plotSceneFeatures, feature) != plotSceneFeatures.end() ||
           std::ranges::find(missionGenerationFeatures, feature) != missionGenerationFeatures.end();
}

constexpr std::string_view scriptRuntimeContract = "org.hackerelite.lua-5.5.1.v1516";
constexpr PackLoadContract gamePackContract{
    supportsFeature,
    scriptRuntimeContract,
    "hacker-elite.pack-gameplay.v1",
    "hacker-elite.gameplay-selection.v1",
    PackLoadContract::Rename{legacyBasePackId, basePackId},
    PackLoadContract::FeaturePrerequisites{basePackId, defaultFeaturePrerequisites},
    PackLoadContract::BehaviorRegistrationSchema{"missions", "mission-contributions-v1", "mission"},
};

} // namespace

std::size_t plotSceneVersion(const std::set<std::string> &features) {
    for (std::size_t version = plotSceneFeatures.size(); version > 0; --version) {
        if (features.contains(std::string(plotSceneFeatures[version - 1])))
            return version;
    }
    return 0;
}

const PackLoadContract &hackerElitePackContract() {
    return gamePackContract;
}

ContentPack ContentPack::load(const std::filesystem::path &directory, const IcuData *data) {
    return load(directory, gamePackContract, data);
}

CatalogSet CatalogSet::load(const std::vector<std::filesystem::path> &directories, const IcuData *data) {
    return load(directories, gamePackContract, data);
}

} // namespace HackerElite
