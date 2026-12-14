#include "macro_v2.hpp"

int main() {
    using namespace mp;

    Design design = demoDesign();
    auto cost = defaultCost();

    std::vector<std::shared_ptr<const CostFunction>> metrics = {
        std::make_shared<HpwlCost>(),
        std::make_shared<OverlapCost>(),
        std::make_shared<OutOfBoundsCost>(),
        std::make_shared<BlockageCost>(),
        cost,
    };
    Reporter reporter(std::cout, metrics);

    std::vector<std::unique_ptr<Placer>> placers;
    placers.push_back(std::make_unique<RandomPlacer>(7));
    placers.push_back(std::make_unique<ShelfPlacer>());
    placers.push_back(std::make_unique<ClusteredShelfPlacer>());
    placers.push_back(std::make_unique<AnnealingPlacer>(
        std::make_unique<RandomPlacer>(7), cost, defaultMoves(40), AnnealingParams{}));
    placers.push_back(std::make_unique<AnnealingPlacer>(
        std::make_unique<ClusteredShelfPlacer>(), cost, defaultMoves(40), AnnealingParams{}));

    std::cout << "cost = hpwl + 10 * (overlap + outside + blockage)\n\n";
    reporter.printHeader();

    Placement last;
    for (auto& placer : placers) {
        Placement p = design.initialPlacement();
        placer->place(design, p);
        reporter.printRow(placer->name(), design, p);
        last = p;
    }

    std::cout << "\nfinal placement of " << placers.back()->name() << ":\n";
    reporter.printPositions(design, last);

    return 0;
}
