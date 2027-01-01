// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <string_view>
#include <vector>

namespace HackerElite {
// The retail name index visits a node before either child. Insertion order
// matters because random positions use that traversal, including skipped actors.
template <typename NameAt>
std::vector<std::size_t> namePreorder(std::size_t end, NameAt nameAt) {
    struct Node { std::string_view name; std::size_t left, right; };
    std::vector<Node> nodes;
    nodes.reserve(end);
    for (std::size_t i = 0; i < end; ++i) {
        const auto name = nameAt(i);
        if (!nodes.empty()) {
            auto *child = &nodes.front();
            while (true) {
                auto &next = name <= child->name ? child->left : child->right;
                if (next == end) { next = nodes.size(); break; }
                child = &nodes[next];
            }
        }
        nodes.push_back({name, end, end});
    }
    std::vector<std::size_t> order, pending;
    if (!nodes.empty()) pending.push_back(0);
    while (!pending.empty()) {
        const auto index = pending.back();
        pending.pop_back();
        order.push_back(index);
        const auto &node = nodes[index];
        if (node.right != end) pending.push_back(node.right);
        if (node.left != end) pending.push_back(node.left);
    }
    return order;
}
} // namespace HackerElite
