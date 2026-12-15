#include "gameplay/environment.h"
#include "gameplay/polish_kit.h"
#include "gameplay/scenes/market_scene.h"
#include "gameplay/visuals.h"
#include <array>
#include <bit>
#include <iostream>
#include <set>

// Reconstruct the hall compositions passed to GpuScene::hall and ::cached.
// Compare every packed attribute bit, including UV, normal and material.
void measure(const char* name, const ramen::Model& model) {
    using Key = std::array<unsigned char, sizeof(ramen::LitVertex)>;
    std::set<Key> unique;
    size_t count = 0;
    for (const auto& part : model.parts) {
        for (const auto& vertex : part.mesh.vertices) {
            unique.insert(std::bit_cast<Key>(ramen::litVertex(vertex, part)));
            ++count;
        }
    }
    const size_t indexSize = unique.size() <= 65536 ? 2 : 4;
    std::cout << name << ',' << model.parts.size() << ',' << count << ',' << unique.size()
              << ',' << count * sizeof(ramen::LitVertex) << ','
              << unique.size() * sizeof(ramen::LitVertex) + count * indexSize << '\n';
}
int main() {
    using namespace ramen;
    static_assert(sizeof(LitVertex) == 60);
    auto fixed = mergeModels(buildMarketSceneModel(), buildMarketPolishModel());
    auto dress = marketDress();
    std::array<float, kMarketHallTiles.size()> tiles{};
    auto dry = mergeModels(mergeModels(buildMarketHallModel(0, tiles), dress), fixed);
    tiles.fill(.5f);
    auto wet = mergeModels(buildMarketHallModel(.5f, tiles), fixed);
    std::cout << "model,parts,vertices,distinct,expandedBytes,indexedBytes\n";
    measure("fixed scene and polish", fixed);
    measure("dry-only dress", dress);
    measure("dry hall", dry);
    measure("wet hall", wet);
}
