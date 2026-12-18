#pragma once

#include <llvm/ADT/ArrayRef.h>

#include "clang-tidy/ClangTidyCheck.h"

namespace clang {
class Token;
}  // namespace clang

namespace clang::tidy::misc {

class LoggingFormatCheck : public ClangTidyCheck {
public:
    using ClangTidyCheck::ClangTidyCheck;

    void registerPPCallbacks(SourceManager const& source_manager, Preprocessor* pp,
                             Preprocessor* module_expander_pp) override;

private:
    class LoggingFormatCallbacks;

    static bool IsLoggingMacroName(StringRef name);
    static bool IsProjectLogger(SourceManager const& source_manager, SourceLocation definition);
    static bool IsLiteral(llvm::ArrayRef<Token> tokens);
    static bool IsSingleRuntimeMessage(llvm::ArrayRef<Token> tokens, Preprocessor& pp);
};

}  // namespace clang::tidy::misc
