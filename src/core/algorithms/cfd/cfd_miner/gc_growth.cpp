#include "gc_growth.h"

#include <algorithm>
#include <iterator>
#include <utility>

#include "core/algorithms/cfd/model/cfd_relation_data.h"

namespace algos::cfd {

GCGrowth::GCGrowth(CFDRelationData const& relation, std::size_t min_support, std::size_t max_lhs)
    : relation_(relation), min_support_(min_support), max_lhs_(max_lhs) {}

GCGrowth::ClosedToFree GCGrowth::Mine() {
    BuildTree();
    return MineGenerators();
}

void GCGrowth::BuildTree() {
    for (std::size_t index = 0; index < relation_.GetNumItems(); ++index) {
        Item item = static_cast<Item>(index + 1);
        if (relation_.Frequency(item) >= min_support_) {
            items_.push_back(item);
        }
    }
    root_ = std::make_unique<Node>(0, nullptr);
    for (auto row : relation_.GetDataRows()) {
        std::sort(row.begin(), row.end());
        row.erase(std::unique(row.begin(), row.end()), row.end());
        Node* current = root_.get();
        ++current->support;
        for (Item item : row) {
            if (relation_.Frequency(item) < min_support_) {
                continue;
            }

            auto [child, inserted] = current->children.try_emplace(item);
            if (inserted) {
                child->second = std::make_unique<Node>(item, current);
                headers_[item].push_back(child->second.get());
            }
            current = child->second.get();
            ++current->support;
        }
        ++current->terminal_count;
    }
}

Itemset GCGrowth::GetPath(Node const* node) const {
    Itemset path;
    while (node != root_.get()) {
        path.push_back(node->item);
        node = node->parent;
    }
    std::reverse(path.begin(), path.end());

    return path;
}

GCGrowth::Extensions GCGrowth::FindExtensions(MatchingNodes const& matching_nodes,
                                              Item extension_item) const {
    Extensions extensions;
    for (Node const* matching_node : matching_nodes) {
        for (Node const* ancestor = matching_node->parent; ancestor != root_.get();
             ancestor = ancestor->parent) {
            if (ancestor->item < extension_item) {
                extensions[ancestor->item].push_back(matching_node);
            }
        }
    }

    return extensions;
}

Itemset GCGrowth::ComputeClosure(MatchingNodes const& tree_nodes) const {
    Itemset closure;
    bool initialized = false;
    auto nodes = tree_nodes;
    while (!nodes.empty()) {
        auto node = nodes.back();
        nodes.pop_back();
        if (node->terminal_count != 0) {
            auto path = GetPath(node);
            if (!initialized) {
                closure = std::move(path);
                initialized = true;
            } else {
                Itemset common;
                std::set_intersection(closure.begin(), closure.end(), path.begin(), path.end(),
                                      std::back_inserter(common));
                closure = std::move(common);
            }
            if (closure.empty()) {
                return closure;
            }
        }

        for (auto const& [item, child] : node->children) {
            nodes.push_back(child.get());
        }
    }

    return closure;
}

bool GCGrowth::IsGenerator(Itemset const& candidate, std::size_t support) const {
    if (support < min_support_) {
        return false;
    }

    Itemset subset(candidate.begin() + 1, candidate.end());
    for (std::size_t index = 0; index < candidate.size(); ++index) {
        if (index != 0) {
            subset[index - 1] = candidate[index - 1];
        }
        auto parent = gen_to_supp_.find(subset);
        if (parent == gen_to_supp_.end() || parent->second <= support) {
            return false;
        }
    }

    return true;
}

GCGrowth::ClosedToFree GCGrowth::MineGenerators() {
    struct GrowthTask {
        Itemset prefix;
        Item extension_item;
        MatchingNodes matching_nodes;
    };

    gen_to_supp_.emplace(Itemset{}, relation_.GetNumRows());
    ClosedToFree closed_to_free;
    closed_to_free[ComputeClosure({root_.get()})].push_back({{}, relation_.GetNumRows()});

    std::vector<GrowthTask> tasks;
    tasks.reserve(items_.size());
    for (auto item = items_.rbegin(); item != items_.rend(); ++item) {
        tasks.push_back({{}, *item, std::move(headers_.at(*item))});
    }

    while (!tasks.empty()) {
        GrowthTask task = std::move(tasks.back());
        tasks.pop_back();

        Itemset candidate = std::move(task.prefix);
        candidate.insert(candidate.begin(), task.extension_item);

        std::size_t support = 0;
        for (Node const* node : task.matching_nodes) {
            support += node->support;
        }
        if (!IsGenerator(candidate, support)) {
            continue;
        }

        gen_to_supp_.emplace(candidate, support);
        closed_to_free[ComputeClosure(task.matching_nodes)].push_back({candidate, support});

        if (candidate.size() >= max_lhs_) {
            continue;
        }

        auto extensions = FindExtensions(task.matching_nodes, task.extension_item);
        for (auto extension = extensions.rbegin(); extension != extensions.rend(); ++extension) {
            tasks.push_back({candidate, extension->first, std::move(extension->second)});
        }
    }

    return closed_to_free;
}

}  // namespace algos::cfd
