#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include <disasm-pp/expected.hpp>
#include <gtest/gtest.h>

// Unit tests for disasmpp::Expected / Unexpected, the in-house C++20 stand-in
// for C++23's std::expected (milestone 0004 ruling). They pin down the subset
// of std::expected semantics disasm-pp and its callers rely on, so a later
// alias swap to std::expected keeps the same behaviour.

namespace disasmpp
{
namespace
{

enum class Error
{
    Bad,
    Worse,
};

struct ThrowOnCopy
{
    int value;

    explicit ThrowOnCopy(int v)
        : value(v)
    {
    }
    ThrowOnCopy(const ThrowOnCopy&) { throw std::runtime_error("copy"); }
    ThrowOnCopy(ThrowOnCopy&&) noexcept = default;
    ThrowOnCopy& operator=(const ThrowOnCopy&) = default;
    ThrowOnCopy& operator=(ThrowOnCopy&&) = default;
};

struct ThrowingMove
{
    ThrowingMove() = default;
    ThrowingMove(const ThrowingMove&) = default;
    ThrowingMove(ThrowingMove&&) noexcept(false) {}
    ThrowingMove& operator=(const ThrowingMove&) = default;
    ThrowingMove& operator=(ThrowingMove&&) = default;
};

struct ExplicitFromInt
{
    explicit ExplicitFromInt(int) {}
};

template<class Result, class Fallback>
concept HasValueOr = requires(Result&& result, Fallback&& fallback) {
    std::forward<Result>(result).value_or(std::forward<Fallback>(fallback));
};

TEST(Expected, HoldsValueFromImplicitConversion)
{
    const Expected<int, Error> result = 42;
    ASSERT_TRUE(result.has_value());
    EXPECT_TRUE(static_cast<bool>(result));
    EXPECT_EQ(*result, 42);
    EXPECT_EQ(result.value(), 42);
}

TEST(Expected, HoldsErrorFromUnexpectedWithDeducedType)
{
    const Expected<int, Error> result = Unexpected(Error::Worse);
    ASSERT_FALSE(result.has_value());
    EXPECT_FALSE(static_cast<bool>(result));
    EXPECT_EQ(result.error(), Error::Worse);
}

TEST(Expected, DefaultConstructsValueInitialisedValue)
{
    const Expected<int, Error> result;
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 0);
}

TEST(Expected, ValueThrowsBadExpectedAccessCarryingTheError)
{
    const Expected<int, Error> result = Unexpected(Error::Bad);
    try {
        (void)result.value();
        FAIL() << "value() on an error must throw";
    }
    catch (const BadExpectedAccess<Error>& e) {
        EXPECT_EQ(e.error(), Error::Bad);
        EXPECT_NE(std::string(e.what()).find("Expected"), std::string::npos);
    }
}

TEST(Expected, RvalueValueMovesTheErrorIntoBadExpectedAccess)
{
    Expected<int, ThrowOnCopy> result = Unexpected(ThrowOnCopy(42));
    try {
        (void)std::move(result).value();
        FAIL() << "value() on an error must throw";
    }
    catch (const BadExpectedAccess<ThrowOnCopy>& e) {
        EXPECT_EQ(e.error().value, 42);
    }
}

TEST(Expected, AssignmentPreservesTheOldAlternativeWhenCopyThrows)
{
    Expected<ThrowOnCopy, ThrowOnCopy> value = ThrowOnCopy(1);
    Expected<ThrowOnCopy, ThrowOnCopy> error = Unexpected(ThrowOnCopy(2));
    EXPECT_THROW(value = error, std::runtime_error);
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value->value, 1);
    EXPECT_THROW(error = value, std::runtime_error);
    ASSERT_FALSE(error.has_value());
    EXPECT_EQ(error.error().value, 2);

    static_assert(!std::is_copy_assignable_v<Expected<ThrowingMove, int>>);
    static_assert(!std::is_move_assignable_v<Expected<ThrowingMove, int>>);
    static_assert(!std::is_copy_assignable_v<Expected<int, ThrowingMove>>);
    static_assert(!std::is_move_assignable_v<Expected<int, ThrowingMove>>);
}

TEST(Expected, ConversionsMatchStdExpectedConstraints)
{
    static_assert(std::is_constructible_v<Expected<int, ExplicitFromInt>, const Unexpected<int>&>);
    static_assert(std::is_constructible_v<Expected<int, ExplicitFromInt>, Unexpected<int>&&>);
    static_assert(!std::is_convertible_v<const Unexpected<int>&, Expected<int, ExplicitFromInt>>);
    static_assert(!std::is_convertible_v<Unexpected<int>&&, Expected<int, ExplicitFromInt>>);
    static_assert(std::is_convertible_v<const Unexpected<int>&, Expected<int, long>>);
    static_assert(std::is_convertible_v<Unexpected<int>&&, Expected<int, long>>);
    static_assert(!HasValueOr<const Expected<ExplicitFromInt, Error>&, int>);
    static_assert(!HasValueOr<Expected<ExplicitFromInt, Error>, int>);
    static_assert(HasValueOr<const Expected<int, Error>&, short>);
    static_assert(!HasValueOr<const Expected<std::unique_ptr<int>, Error>&, std::nullptr_t>);
    static_assert(HasValueOr<Expected<std::unique_ptr<int>, Error>, std::nullptr_t>);
    SUCCEED();
}

TEST(Expected, ValueOrFallsBackOnlyOnError)
{
    const Expected<int, Error> ok = 7;
    const Expected<int, Error> failed = Unexpected(Error::Bad);
    EXPECT_EQ(ok.value_or(-1), 7);
    EXPECT_EQ(failed.value_or(-1), -1);
}

TEST(Expected, ArrowAccessesMembers)
{
    struct Point
    {
        int x;
        int y;
    };
    Expected<Point, Error> result = Point {1, 2};
    EXPECT_EQ(result->x, 1);
    result->y = 5;
    EXPECT_EQ(result->y, 5);
}

TEST(Expected, SupportsMoveOnlyValuesAndErrors)
{
    Expected<std::unique_ptr<int>, std::unique_ptr<std::string>> value = std::make_unique<int>(3);
    ASSERT_TRUE(value.has_value());
    // value() is unavailable here: like std::expected, it requires a copyable E.
    const std::unique_ptr<int> taken = *std::move(value);
    EXPECT_EQ(*taken, 3);

    Expected<std::unique_ptr<int>, std::unique_ptr<std::string>> error =
        Unexpected(std::make_unique<std::string>("boom"));
    ASSERT_FALSE(error.has_value());
    const std::unique_ptr<std::string> message = std::move(error).error();
    EXPECT_EQ(*message, "boom");
}

TEST(Expected, ValueOrMovesOutOfAnRvalue)
{
    Expected<std::unique_ptr<int>, Error> value = std::make_unique<int>(4);
    const std::unique_ptr<int> taken = std::move(value).value_or(nullptr);
    ASSERT_NE(taken, nullptr);
    EXPECT_EQ(*taken, 4);
    Expected<std::unique_ptr<int>, Error> failed = Unexpected(Error::Bad);
    EXPECT_EQ(std::move(failed).value_or(nullptr), nullptr);
}

TEST(Expected, SameValueAndErrorTypeKeepsTheStatesApart)
{
    const Expected<int, int> value = 1;
    const Expected<int, int> error = Unexpected(1);
    EXPECT_TRUE(value.has_value());
    EXPECT_FALSE(error.has_value());
    EXPECT_EQ(error.error(), 1);
}

TEST(Expected, ConvertsCompatibleUnexpectedErrorType)
{
    // std::expected<T, E> accepts std::unexpected<G> when E is constructible from G.
    const Expected<int, long long> result = Unexpected(5);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), 5LL);
}

TEST(Expected, IsUsableInConstantExpressions)
{
    constexpr Expected<int, Error> ok = 9;
    constexpr Expected<int, Error> failed = Unexpected(Error::Bad);
    static_assert(ok.has_value() && *ok == 9);
    static_assert(!failed.has_value() && failed.error() == Error::Bad);
    SUCCEED();
}

TEST(Expected, MatchesStdExpectedTypeAliases)
{
    static_assert(std::is_same_v<Expected<int, Error>::value_type, int>);
    static_assert(std::is_same_v<Expected<int, Error>::error_type, Error>);
    static_assert(std::is_same_v<Expected<int, Error>::unexpected_type, Unexpected<Error>>);
    SUCCEED();
}

}  // namespace
}  // namespace disasmpp
