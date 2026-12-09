#pragma once

#include "clang-tidy/ClangTidyCheck.h"

namespace clang::tidy::misc {

class ProjectIncludePathCheck : public ClangTidyCheck {
public:
    using ClangTidyCheck::ClangTidyCheck;

    void registerPPCallbacks(SourceManager const& source_manager, Preprocessor* pp,
                             Preprocessor* module_expander_pp) override;
};

}  // namespace clang::tidy::misc
