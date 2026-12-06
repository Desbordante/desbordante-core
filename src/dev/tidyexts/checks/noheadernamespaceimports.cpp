#include "dev/tidyexts/checks/noheadernamespaceimports.h"

#include "clang/AST/DeclCXX.h"
#include "clang/ASTMatchers/ASTMatchers.h"
#include "clang/Basic/SourceManager.h"
#include "llvm/Support/Path.h"

namespace clang::tidy::misc {
using namespace ast_matchers;

void NoHeaderNamespaceImportsCheck::registerMatchers(MatchFinder* finder) {
    finder->addMatcher(traverse(TK_IgnoreUnlessSpelledInSource,
                                decl(anyOf(usingDecl(), usingDirectiveDecl(), usingEnumDecl(),
                                           namespaceAliasDecl()))
                                        .bind("import")),
                       this);
}

void NoHeaderNamespaceImportsCheck::check(MatchFinder::MatchResult const& result) {
    auto const* import = result.Nodes.getNodeAs<Decl>("import");
    if (!import->getLexicalDeclContext()->getRedeclContext()->isFileContext()) return;

    auto const& sm = *result.SourceManager;
    auto const loc = sm.getExpansionLoc(import->getBeginLoc());
    if (loc.isInvalid() || sm.isInSystemHeader(loc)) return;

    auto const filename = sm.getFilename(loc);
    if (filename.empty()) return;
    auto extension = llvm::sys::path::extension(filename);
    extension.consume_front(".");
    if (!context_.getHeaderFileExtensions().contains(extension)) return;

    diag(loc, "avoid namespace-scope imports and namespace aliases in headers");
}

}  // namespace clang::tidy::misc
