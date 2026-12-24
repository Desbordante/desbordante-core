#pragma once

#include <boost/dynamic_bitset.hpp>
#include <boost/lexical_cast.hpp>

#include "core/model/table/column_index.h"

class PartialFD {
public:
    double error_;
    boost::dynamic_bitset<> lhs_;
    model::ColumnIndex rhs_;
    double score_;

    PartialFD(boost::dynamic_bitset<> lhs, model::ColumnIndex rhs, double error, double score)
        : error_(error), lhs_(std::move(lhs)), rhs_(std::move(rhs)), score_(score) {}

    double GetError() const {
        return error_;
    }

    int GetArity() const {
        return lhs_.count();
    }
};
