#pragma once

#include "clang-tidy/ClangTidyCheck.h"

namespace clang::tidy::misc {

class NoHeaderNamespaceImportsCheck : public ClangTidyCheck {
public:
    NoHeaderNamespaceImportsCheck(StringRef name, ClangTidyContext* context)
        : ClangTidyCheck(name, context), context_(*context) {}

    void registerMatchers(ast_matchers::MatchFinder* Finder) override;

    void check(ast_matchers::MatchFinder::MatchResult const& result) override;

private:
    ClangTidyContext const& context_;
};

}  // namespace clang::tidy::misc
