#include <llvm/Config/llvm-config.h>

#include "clang-tidy/ClangTidyModule.h"
#if LLVM_VERSION_MAJOR < 22
#include "clang-tidy/ClangTidyModuleRegistry.h"
#endif

#include "dev/tidyexts/checks/bitset.h"
#include "dev/tidyexts/checks/explicitcapture.h"
#include "dev/tidyexts/checks/loggingformat.h"
#include "dev/tidyexts/checks/makeauto.h"
#include "dev/tidyexts/checks/noheadernamespaceimports.h"
#include "dev/tidyexts/checks/prohibitat.h"
#include "dev/tidyexts/checks/projectincludepath.h"
#include "dev/tidyexts/checks/pybind/bindcase.h"
#include "dev/tidyexts/checks/pybind/pythonrepr.h"
#include "dev/tidyexts/checks/whilenotfor.h"

namespace clang::tidy::misc {
class DesbordanteModule : public ClangTidyModule {
public:
    void addCheckFactories(ClangTidyCheckFactories& factories) override {
        factories.registerCheck<MakeAutoCheck>("desbordante.MakeAuto");
        factories.registerCheck<WhileNotForCheck>("desbordante.WhileNotFor");
        factories.registerCheck<ExplicitLambdaCapturesCheck>("desbordante.ExplicitLambdaCaptures");
        factories.registerCheck<ProhibitAtCheck>("desbordante.ProhibitAt");
        factories.registerCheck<BindCaseCheck>("desbordante.pybind.BindCase");
        factories.registerCheck<PythonReprCheck>("desbordante.pybind.Repr");
        factories.registerCheck<BitsetCheck>("desbordante.Bitset");
        factories.registerCheck<NoHeaderNamespaceImportsCheck>(
                "desbordante.NoHeaderNamespaceImports");
        factories.registerCheck<ProjectIncludePathCheck>("desbordante.ProjectIncludePath");
        factories.registerCheck<LoggingFormatCheck>("desbordante.LoggingFormat");
    }
};

ClangTidyModuleRegistry::Add<DesbordanteModule> module(
        "Desbordante", "Contains checks used by Desbordante project");
};  // namespace clang::tidy::misc
