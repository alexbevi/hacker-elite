// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <array>
#include <functional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite::ViewArguments {
template<class Items, class Order, class Seen, class Name>
void readOrder(const std::string &sequence, const Items &items, std::string_view description, Name nameOf,
               Order &order, Seen &seen) {
    std::istringstream names(sequence);
    std::size_t count = 0;
    for (std::string name; names >> name;) {
        const auto item = std::ranges::find(items, name, nameOf);
        const auto index = static_cast<std::size_t>(item - items.begin());
        if (item == items.end() || seen[index])
            throw std::runtime_error("Unknown or repeated " + std::string(description) + " entry: " + name);
        seen[index] = true;
        order[count++] = index;
    }
    if (count != order.size()) throw std::runtime_error("Incomplete " + std::string(description));
}

template<class Item, std::size_t Count, class Name = std::identity>
std::array<std::size_t, Count> orderedIndices(const std::string &sequence, const std::array<Item, Count> &items,
                                              std::string_view description, Name nameOf = {}) {
    std::array<std::size_t, Count> order{};
    std::array<bool, Count> seen{};
    readOrder(sequence, items, description, nameOf, order, seen);
    return order;
}

template<class Item, class Name = std::identity>
std::vector<std::size_t> orderedIndices(const std::string &sequence, const std::vector<Item> &items,
                                       std::string_view description, Name nameOf = {}) {
    std::vector<std::size_t> order(items.size());
    std::vector<bool> seen(items.size());
    readOrder(sequence, items, description, nameOf, order, seen);
    return order;
}
} // namespace HackerElite::ViewArguments
