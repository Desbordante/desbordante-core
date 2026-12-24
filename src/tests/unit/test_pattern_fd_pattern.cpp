#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>

#include <gtest/gtest.h>

#include "core/algorithms/pattern_fd/model/pattern.h"

namespace tests {
namespace {

using algos::pattern_fd::Pattern;

TEST(PatternFDPatternTest, PreservesAndComparesExpressions) {
    std::string const expression = R"(<\D{3}>\D{2})";
    Pattern const pattern(expression);
    EXPECT_EQ(pattern.GetExpression(), expression);
    EXPECT_EQ(pattern.ToString(), expression);
    EXPECT_EQ(pattern, Pattern(expression));
    EXPECT_NE(pattern, Pattern(R"(<\D\D\D>\D{2})"));
    EXPECT_EQ(pattern.Apply("00123"), "001");
}

TEST(PatternFDPatternTest, WildcardCapturesTheEntireCell) {
    auto const pattern = Pattern::Wildcard();
    EXPECT_FALSE(pattern.GetExpression());
    EXPECT_EQ(pattern.ToString(), "⊥");
    EXPECT_EQ(pattern, Pattern::Wildcard());
    EXPECT_NE(pattern, Pattern("<>"));
    EXPECT_EQ(pattern.Apply("123"), "123");
    EXPECT_EQ(pattern.Apply(""), "");
}

TEST(PatternFDPatternTest, RejectsInvalidSyntax) {
    for (auto expression : {"missing", "<A", "<A><B>", "<A>+", "<A&B>", R"(<\Z>)", "<A\\", "<A>\\",
                            "<(AB>", "<AB)>", "<((AB)){2}>", "<(){2}>"}) {
        SCOPED_TRACE(expression);
        EXPECT_THROW(static_cast<void>(Pattern(expression)), std::invalid_argument);
    }
}

TEST(PatternFDPatternTest, RejectsInvalidRepetitions) {
    for (auto expression : {"<A{2x}>", "<A{2>", "<*A>", "<A*+>", "<A{2}*>", "<(A+)*>"}) {
        SCOPED_TRACE(expression);
        EXPECT_THROW(static_cast<void>(Pattern(expression)), std::invalid_argument);
    }

    auto const max_unsigned = std::to_string(std::numeric_limits<std::uintmax_t>::max());
    EXPECT_THROW(Pattern("<A{" + max_unsigned + "}>"), std::invalid_argument);
    EXPECT_THROW(Pattern("<A{" + max_unsigned + "0}>"), std::invalid_argument);
}

TEST(PatternFDPatternTest, MatchesCharacterClassesAcrossTheWholeCell) {
    Pattern const pattern(R"(<\LU\LL{2}\D\S>\A)");
    EXPECT_EQ(pattern.Apply("Abc7-\n"), "Abc7-");
    EXPECT_FALSE(pattern.Apply("abc7-\n"));
    EXPECT_FALSE(pattern.Apply("Abc7a\n"));
    EXPECT_FALSE(pattern.Apply("Abc7-xy"));
}

TEST(PatternFDPatternTest, MatchesEscapedOperatorsAndLiteralRegexCharacters) {
    EXPECT_EQ(Pattern(R"(\<<\D>\>)").Apply("<8>"), "8");
    EXPECT_EQ(Pattern(R"(<\(\+\*\&\)>)").Apply("(+*&)"), "(+*&)");
    EXPECT_EQ(Pattern(R"(<\\+>)").Apply(R"(\\)"), R"(\\)");
    EXPECT_EQ(Pattern("<.$?^[|]>").Apply(".$?^[|]"), ".$?^[|]");
}

TEST(PatternFDPatternTest, RepeatsCompleteGroups) {
    Pattern const pattern("<(A{2}B)+>");
    EXPECT_EQ(pattern.Apply("AABAAB"), "AABAAB");
    EXPECT_FALSE(pattern.Apply("AABA"));
    EXPECT_EQ(Pattern(R"((\LU\LL*\ ){2}<\LU\LL*>)").Apply("Al Bo Jones"), "Jones");
    EXPECT_EQ(Pattern("<(AB){0}>").Apply(""), "");
    EXPECT_EQ(Pattern("<(A{0}B){2}>").Apply("BB"), "BB");
}

TEST(PatternFDPatternTest, DistinguishesEmptyCaptureFromNoMatch) {
    EXPECT_EQ(Pattern("<>").Apply(""), "");
    EXPECT_EQ(Pattern("<A{0}>").Apply(""), "");
    EXPECT_FALSE(Pattern("<>").Apply("x"));
    EXPECT_EQ(Pattern(R"(\A<\A*>\A)").Apply("AZ"), "");
    EXPECT_FALSE(Pattern(R"(\A<\A+>\A)").Apply("AZ"));
}

TEST(PatternFDPatternTest, GreedyRepetitionsLeaveEnoughInputForTheSuffix) {
    EXPECT_EQ(Pattern(R"(<\D+>\D+)").Apply("123"), "12");
    EXPECT_EQ(Pattern(R"(\D*<\D+>\D+)").Apply("12345"), "4");
    EXPECT_EQ(Pattern(R"(\A*<\D{2}>\A*)").Apply("12x34"), "34");
    EXPECT_EQ(Pattern(R"((AB)*<\A+>(AB)*)").Apply("ABABxAB"), "xAB");
}

TEST(PatternFDPatternTest, MatchesLongCellsWithVariableRepetitions) {
    std::string const value(100000, 'A');
    auto const middle = Pattern(R"(\A{2}<\A+>\A{3})").Apply(value);
    ASSERT_TRUE(middle);
    EXPECT_EQ(middle->data(), value.data() + 2);
    EXPECT_EQ(middle->size(), value.size() - 5);
    EXPECT_FALSE(Pattern(R"(<\A*\A*\A*>X)").Apply(value));
}

}  // namespace
}  // namespace tests
