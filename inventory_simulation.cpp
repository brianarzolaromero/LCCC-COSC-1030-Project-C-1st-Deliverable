#include <iostream>
#include <random>
#include <vector>

const int DAYS = 50;
const int BATCH_SIZE = 50;
const int LEAD_TIME = 3;
const double HOLDING_COST = 0.50;
const double STOCKOUT_COST = 5.00;
const double ORDER_COST = 25.00;

struct Day {
    int start;
    int demand;
    int order;
    int deliveryDays;
    int end;
};

struct Result {
    std::vector<Day> days;
    int stockoutDays;
    int endingInventory;
    double averageInventory;
    double orderCosts;
    double totalCost;
};

Result simulate(int threshold, unsigned int seed) {
    Result result = {};
    std::mt19937 generator(seed);
    std::uniform_int_distribution<int> demandDistribution(0, 20);
    int inventory = 50;
    int incomingOrder = 0;
    int deliveryDays = 0;

    for (int day = 0; day < DAYS; ++day) {
        if (deliveryDays > 0 && --deliveryDays == 0) {
            inventory += incomingOrder;
            incomingOrder = 0;
        }

        int start = inventory;
        int demand = demandDistribution(generator);
        if (demand > inventory) {
            ++result.stockoutDays;
            result.totalCost += (demand - inventory) * STOCKOUT_COST;
            inventory = 0;
        } else {
            inventory -= demand;
        }

        result.totalCost += inventory * HOLDING_COST;
        result.averageInventory += inventory;

        int order = 0;
        if (inventory <= threshold && deliveryDays == 0) {
            order = BATCH_SIZE;
            incomingOrder = BATCH_SIZE;
            deliveryDays = LEAD_TIME;
            result.orderCosts += ORDER_COST;
            result.totalCost += ORDER_COST;
        }

        result.days.push_back({start, demand, order, deliveryDays, inventory});
    }

    result.endingInventory = inventory;
    result.averageInventory /= DAYS;
    return result;
}

void printDailyDetails(const Result& result, int threshold) {
    std::cout << "\nDay | Start | Demand | Threshold | Order (reason) | Days to delivery\n";
    for (std::size_t i = 0; i < result.days.size(); ++i) {
        const Day& day = result.days[i];
        std::cout << i + 1 << " | " << day.start << " | " << day.demand
                  << " | " << threshold << " | ";
        if (day.order > 0) {
            std::cout << day.order << " (stock at/below threshold)";
        } else {
            std::cout << "none";
        }
        std::cout << " | ";
        if (day.deliveryDays > 0) {
            std::cout << day.deliveryDays;
        } else {
            std::cout << "none";
        }
        std::cout << '\n';
    }
}

int main() {
    const unsigned int seed = 42;
    const std::vector<int> thresholds = {5, 15, 25, 35};
    std::vector<Result> results;
    std::size_t best = 0;

    for (std::size_t i = 0; i < thresholds.size(); ++i) {
        results.push_back(simulate(thresholds[i], seed));
        if (results[i].totalCost < results[best].totalCost) {
            best = i;
        }
    }

    std::cout << "Cost assumptions: $" << HOLDING_COST << "/unit/day holding, $"
              << STOCKOUT_COST << "/unmet unit, $" << ORDER_COST << "/order.\n";
    std::cout << "Threshold | Avg inventory | Stockout days | Ending inventory"
                 " | Order costs | Total cost\n";
    for (std::size_t i = 0; i < thresholds.size(); ++i) {
        const Result& result = results[i];
        std::cout << thresholds[i] << " | " << result.averageInventory << " | "
                  << result.stockoutDays << " | " << result.endingInventory
                  << " | $" << result.orderCosts << " | $"
                  << result.totalCost << '\n';
    }

    std::cout << "\nRecommended threshold: " << thresholds[best]
              << " (lowest total of holding, stockout, and order costs).\n";
    printDailyDetails(results[best], thresholds[best]);
}
