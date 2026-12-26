#include "dev/tidyexts/checks/projectincludepath.h"

#include <clang/Basic/FileManager.h>
#include <clang/Basic/SourceManager.h>
#include <clang/Lex/Lexer.h>
#include <clang/Lex/PPCallbacks.h>
#include <clang/Lex/Preprocessor.h>
#include <llvm/ADT/SmallString.h>
#include <llvm/Support/Path.h>
#include <memory>
#include <string>
#include <utility>

namespace clang::tidy::misc {
namespace {

std::string FindSourceRoot(SourceManager const& source_manager) {
    auto main_file = source_manager.getFileEntryRefForID(source_manager.getMainFileID());
    if (!main_file) return {};

    auto& files = source_manager.getFileManager();
    namespace path = llvm::sys::path;
    StringRef dir = path::parent_path(files.getCanonicalName(*main_file));
    while (!dir.empty()) {
        llvm::SmallString<256> marker(dir);
        path::append(marker, "cmake", "desbordante_helpers.cmake");
        if (files.getVirtualFileSystem().exists(marker)) {
            llvm::SmallString<256> src(dir);
            path::append(src, "src");
            if (auto source_dir = files.getOptionalDirectoryRef(src)) {
                return path::convert_to_slash(files.getCanonicalName(*source_dir)) + '/';
            }
            return {};
        }
        StringRef parent = path::parent_path(dir);
        if (parent == dir) break;
        dir = parent;
    }
    return {};
}

class ProjectIncludePathCallbacks : public PPCallbacks {
public:
    ProjectIncludePathCallbacks(ProjectIncludePathCheck& check, SourceManager const& source_manager,
                                LangOptions const& lang_opts, std::string source_root)
        : check_(check),
          source_manager_(source_manager),
          lang_opts_(lang_opts),
          source_root_(std::move(source_root)) {}

    void InclusionDirective(SourceLocation hash_loc, Token const&, StringRef file_name,
                            bool is_angled, CharSourceRange filename_range,
                            OptionalFileEntryRef file, StringRef, StringRef, Module const*, bool,
                            SrcMgr::CharacteristicKind file_type) override {
        if (!file || SrcMgr::isSystem(file_type) || source_manager_.isInSystemHeader(hash_loc)) {
            return;
        }
        std::string resolved_path = CanonicalPath(*file);
        StringRef expected(resolved_path);
        if (!expected.consume_front(source_root_) || expected == file_name) return;

        auto including_file =
                source_manager_.getFileEntryRefForID(source_manager_.getFileID(hash_loc));
        if (!including_file ||
            !StringRef(CanonicalPath(*including_file)).starts_with(source_root_)) {
            return;
        }

        auto diag = check_.diag(hash_loc, "project include '%0' must use its path from src: '%1'");
        diag << file_name << expected;

        if (filename_range.isInvalid() || filename_range.getBegin().isMacroID() ||
            filename_range.getEnd().isMacroID()) {
            return;
        }
        char const open = is_angled ? '<' : '"';
        char const close = is_angled ? '>' : '"';
        // Rewrite only directly spelled header names, not macro invocations.
        StringRef spelled = Lexer::getSourceText(filename_range, source_manager_, lang_opts_);
        if (spelled == open + file_name.str() + close) {
            diag << FixItHint::CreateReplacement(filename_range, open + expected.str() + close);
        }
    }

private:
    std::string CanonicalPath(FileEntryRef file) const {
        return llvm::sys::path::convert_to_slash(
                source_manager_.getFileManager().getCanonicalName(file));
    }

    ProjectIncludePathCheck& check_;
    SourceManager const& source_manager_;
    LangOptions const& lang_opts_;
    std::string source_root_;
};

}  // namespace

void ProjectIncludePathCheck::registerPPCallbacks(SourceManager const& source_manager,
                                                  Preprocessor* pp, Preprocessor*) {
    std::string source_root = FindSourceRoot(source_manager);
    if (!source_root.empty()) {
        pp->addPPCallbacks(std::make_unique<ProjectIncludePathCallbacks>(
                *this, source_manager, pp->getLangOpts(), std::move(source_root)));
    }
}

}  // namespace clang::tidy::misc
