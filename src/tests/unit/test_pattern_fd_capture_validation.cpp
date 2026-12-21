#include <gtest/gtest.h>

#include "core/algorithms/pattern_fd/model/pattern.h"

namespace tests {
namespace {

using algos::pattern_fd::Pattern;

TEST(PatternFDAmbiguityTest, WildcardAndFixedCapturesAreUnambiguous) {
    auto const wildcard = Pattern::Wildcard();
    EXPECT_FALSE(wildcard.IsAmbiguous());
    EXPECT_FALSE(wildcard.IsAmbiguousFor(""));
    EXPECT_FALSE(Pattern(R"(\A*<ABC>\A*)").IsAmbiguous());
    EXPECT_FALSE(Pattern(R"(\A{2}<\A+>\A{3})").IsAmbiguous());
}

TEST(PatternFDAmbiguityTest, ComparesCapturesWithVariableBoundaries) {
    EXPECT_FALSE(Pattern(R"(\LU*<\D+>\LL*)").IsAmbiguous());
    EXPECT_FALSE(Pattern(R"(a*<\A>a*)").IsAmbiguous());
    EXPECT_FALSE(Pattern(R"((AB)*<\A{2}>(AB)*)").IsAmbiguous());

    Pattern const pattern(R"(a*<\A>b*)");
    EXPECT_TRUE(pattern.IsAmbiguous());
    EXPECT_TRUE(pattern.IsAmbiguousFor("ab"));
}

TEST(PatternFDAmbiguityTest, ComparesCaptureTextAcrossFullMatches) {
    Pattern const pattern(R"(\A*<\D{2}>\A*)");
    EXPECT_TRUE(pattern.IsAmbiguous());
    EXPECT_TRUE(pattern.IsAmbiguousFor("12x34"));
    EXPECT_FALSE(pattern.IsAmbiguousFor("12x12"));
    EXPECT_FALSE(pattern.IsAmbiguousFor("x12"));
    EXPECT_FALSE(pattern.IsAmbiguousFor("x1"));
}

TEST(PatternFDAmbiguityTest, ComparesOverlappingCapturesByText) {
    Pattern const pattern(R"(a*<\A{2}>a*)");
    EXPECT_TRUE(pattern.IsAmbiguous());
    EXPECT_TRUE(pattern.IsAmbiguousFor("aba"));
    EXPECT_FALSE(pattern.IsAmbiguousFor("aaa"));
}

TEST(PatternFDAmbiguityTest, RequiresAnAcceptingContinuation) {
    Pattern const pattern(R"(<\D+>\D+X)");
    EXPECT_TRUE(pattern.IsAmbiguous());
    EXPECT_FALSE(pattern.IsAmbiguousFor("123"));
    EXPECT_FALSE(pattern.IsAmbiguousFor("12X"));
    EXPECT_TRUE(pattern.IsAmbiguousFor("123X"));
}

TEST(PatternFDAmbiguityTest, HandlesEmptyCapturesAndConsecutiveSkips) {
    Pattern const pattern(R"(a*(bc)*<\D*>\D*x*(yz)*)");
    EXPECT_TRUE(pattern.IsAmbiguous());
    EXPECT_FALSE(pattern.IsAmbiguousFor(""));
    EXPECT_TRUE(pattern.IsAmbiguousFor("1"));
    EXPECT_TRUE(pattern.IsAmbiguousFor("abcbc12xxyzyz"));
    EXPECT_FALSE(pattern.IsAmbiguousFor("abcbc12xxyzy"));
}

TEST(PatternFDAmbiguityTest, RequiresCompleteGroupRepetitions) {
    Pattern const pattern(R"((ab)+<\A+>(cd)+)");
    EXPECT_TRUE(pattern.IsAmbiguous());
    EXPECT_FALSE(pattern.IsAmbiguousFor("abxcd"));
    EXPECT_TRUE(pattern.IsAmbiguousFor("ababxcd"));
    EXPECT_TRUE(pattern.IsAmbiguousFor("abxcdcd"));
    EXPECT_FALSE(pattern.IsAmbiguousFor("ababxc"));
}

}  // namespace
}  // namespace tests
