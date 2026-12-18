#include "dev/tidyexts/checks/loggingformat.h"

#include <clang/Basic/FileManager.h>
#include <clang/Basic/SourceManager.h>
#include <clang/Lex/Lexer.h>
#include <clang/Lex/MacroArgs.h>
#include <clang/Lex/PPCallbacks.h>
#include <clang/Lex/Preprocessor.h>
#include <llvm/ADT/ArrayRef.h>
#include <llvm/ADT/SmallString.h>
#include <llvm/Support/Path.h>
#include <memory>
#include <string>

namespace clang::tidy::misc {

bool LoggingFormatCheck::IsLoggingMacroName(StringRef name) {
    return name == "LOG_TRACE" || name == "LOG_DEBUG" || name == "LOG_INFO" || name == "LOG_WARN" ||
           name == "LOG_ERROR" || name == "LOG_CRITICAL";
}

bool LoggingFormatCheck::IsProjectLogger(SourceManager const& source_manager,
                                         SourceLocation definition) {
    auto file = source_manager.getFileEntryRefForID(source_manager.getFileID(definition));
    if (!file) return false;

    auto& files = source_manager.getFileManager();
    namespace path = llvm::sys::path;
    std::string canonical_path = path::convert_to_slash(files.getCanonicalName(*file));
    StringRef root(canonical_path);
    if (!root.consume_back("/src/core/util/logger.h")) return false;

    llvm::SmallString<256> marker(root);
    path::append(marker, "cmake", "desbordante_helpers.cmake");
    return files.getVirtualFileSystem().exists(marker);
}

bool LoggingFormatCheck::IsLiteral(llvm::ArrayRef<Token> tokens) {
    while (tokens.size() >= 2 && tokens.front().is(tok::l_paren) &&
           tokens.back().is(tok::r_paren)) {
        tokens = tokens.drop_front().drop_back();
    }
    if (tokens.size() == 1 &&
        (tokens.front().isLiteral() ||
         tokens.front().isOneOf(tok::kw_true, tok::kw_false, tok::kw_nullptr))) {
        return true;
    }
    for (Token const& token : tokens) {
        if (!tok::isStringLiteral(token.getKind())) return false;
    }
    return !tokens.empty();
}

bool LoggingFormatCheck::IsSingleRuntimeMessage(llvm::ArrayRef<Token> tokens, Preprocessor& pp) {
    if (tokens.empty() || IsLiteral(tokens)) return false;

    unsigned depth = 0;
    for (auto it = tokens.begin(); it != tokens.end(); ++it) {
        if (it->is(tok::l_paren)) {
            ++depth;
        } else if (it->is(tok::r_paren)) {
            if (depth == 0) return false;
            --depth;
        } else if (it->is(tok::comma) && depth == 0) {
            return false;
        }

        // Don't guess whether expansion would yield a literal or a format/argument pack.
        if (auto const* identifier = it->getIdentifierInfo()) {
            auto const* macro = pp.getMacroDefinition(identifier).getMacroInfo();
            if (macro &&
                (macro->isObjectLike() || (it + 1 != tokens.end() && (it + 1)->is(tok::l_paren)))) {
                return false;
            }
        }
    }
    return depth == 0;
}

class LoggingFormatCheck::LoggingFormatCallbacks : public PPCallbacks {
public:
    LoggingFormatCallbacks(LoggingFormatCheck& check, SourceManager const& source_manager,
                           Preprocessor& pp)
        : check_(check), source_manager_(source_manager), pp_(pp) {}

    void MacroExpands(Token const& name_token, MacroDefinition const& definition, SourceRange range,
                      MacroArgs const* args) override {
        if (range.getBegin().isMacroID() || !args || args->getNumMacroArguments() != 1) return;

        StringRef name = name_token.getIdentifierInfo()->getName();
        if (!IsLoggingMacroName(name) ||
            !IsProjectLogger(source_manager_, definition.getMacroInfo()->getDefinitionLoc())) {
            return;
        }

        Token const* arg = args->getUnexpArgument(0);
        llvm::ArrayRef<Token> tokens(arg, MacroArgs::getArgLength(arg));
        if (!IsSingleRuntimeMessage(tokens, pp_)) return;

        auto diag = check_.diag(range.getBegin(),
                                "use an explicit format string for a single runtime "
                                "message: %0(\"{}\", message)");
        diag << name;

        SourceLocation begin = tokens.front().getLocation();
        SourceLocation end = tokens.back().getLocation();
        if (tokens.front().is(tok::l_brace) || begin.isMacroID() || end.isMacroID()) return;

        auto message_range = Lexer::makeFileCharRange(CharSourceRange::getTokenRange(begin, end),
                                                      source_manager_, pp_.getLangOpts());
        if (message_range.isValid()) {
            diag << FixItHint::CreateInsertion(message_range.getBegin(), "\"{}\", ");
        }
    }

private:
    LoggingFormatCheck& check_;
    SourceManager const& source_manager_;
    Preprocessor& pp_;
};

void LoggingFormatCheck::registerPPCallbacks(SourceManager const& source_manager, Preprocessor* pp,
                                             Preprocessor*) {
    pp->addPPCallbacks(std::make_unique<LoggingFormatCallbacks>(*this, source_manager, *pp));
}

}  // namespace clang::tidy::misc
