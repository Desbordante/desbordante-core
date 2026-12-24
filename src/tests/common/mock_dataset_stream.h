#pragma once

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "core/model/table/idataset_stream.h"

namespace tests {

class MockDatasetStream : public model::IDatasetStream {
    using Row = model::IDatasetStream::Row;

    std::string name_;
    std::vector<std::string> columns_;
    std::vector<Row> rows_;
    size_t pos_ = 0;

public:
    MockDatasetStream(std::string name, std::vector<std::string> columns, std::vector<Row> rows)
        : name_(std::move(name)), columns_(std::move(columns)), rows_(std::move(rows)) {}

    Row GetNextRow() override {
        return rows_[pos_++];
    }

    [[nodiscard]] bool HasNextRow() const override {
        return pos_ < rows_.size();
    }

    [[nodiscard]] size_t GetNumberOfColumns() const override {
        return columns_.size();
    }

    [[nodiscard]] std::string GetColumnName(size_t index) const override {
        return columns_[index];
    }

    [[nodiscard]] std::string GetRelationName() const override {
        return name_;
    }

    void Reset() override {
        pos_ = 0;
    }
};

}  // namespace tests