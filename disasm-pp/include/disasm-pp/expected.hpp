// Copyright (c) 2007-2008, Marton Anka, 2018 Yurii Cherkasov
//
// Permission is hereby granted, free of charge, to any person obtaining a
// copy of this software and associated documentation files (the "Software"),
// to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sub-license,
// and/or sell copies of the Software, and to permit persons to whom the
// Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included
// in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
// OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
// IN THE SOFTWARE.

#pragma once

// A minimal C++20 stand-in for C++23's std::expected / std::unexpected.
//
// Mhook++ builds as C++20, and MSVC provides <expected> only in C++23 mode
// (/std:c++latest). Milestone 0004's ruling (docs/roadmap/
// 0004-disasm-pp-wrapper-library/status.md, "Notes & decisions") is to keep
// C++20 and mirror the subset of the std::expected API disasm-pp needs. Member
// names deliberately follow the standard library (has_value, value, error,
// value_or), not the project's camelCase convention, so that moving to C++23
// is an alias change:
//
//     template <class T, class E> using Expected = std::expected<T, E>;
//     template <class E> using Unexpected = std::unexpected<E>;
//     template <class E> using BadExpectedAccess = std::bad_expected_access<E>;
//
// Deliberately omitted (not needed yet): Expected<void, E>, monadic operations
// (and_then, transform, or_else), comparison operators, emplace, swap, the
// converting Expected(U&&) constructor, and the bad_expected_access<void> base
// class. std::expected accepts a superset of what this type accepts, so code
// written against it still compiles after the swap.

#include <exception>
#include <type_traits>
#include <utility>
#include <variant>

namespace disasmpp
{

/**
 * @brief Wraps an error value so it can initialise an Expected in its error
 *        state (std::unexpected equivalent).
 * @tparam E Error type; must not be a reference, array or cv-qualified type.
 */
template<class E>
class Unexpected
{
public:
    static_assert(!std::is_reference_v<E> && !std::is_array_v<E> && !std::is_const_v<E> && !std::is_volatile_v<E>,
                  "Unexpected<E>: E must be a non-reference, non-array, cv-unqualified type");

    /// @brief Stores @p error.
    constexpr explicit Unexpected(E error) noexcept(std::is_nothrow_move_constructible_v<E>)
        : _error(std::move(error))
    {
    }

    /// @brief The wrapped error.
    [[nodiscard]] constexpr const E& error() const& noexcept { return _error; }

    /// @brief The wrapped error.
    [[nodiscard]] constexpr E& error() & noexcept { return _error; }

    /// @brief The wrapped error, moved out.
    [[nodiscard]] constexpr E&& error() && noexcept { return std::move(_error); }

private:
    E _error;
};

template<class E>
Unexpected(E) -> Unexpected<E>;

/// @brief True for any Unexpected<E> specialisation (implementation detail).
template<class T>
struct IsUnexpected : std::false_type
{
};

template<class E>
struct IsUnexpected<Unexpected<E>> : std::true_type
{
};

/**
 * @brief Thrown by Expected::value() when the Expected holds an error
 *        (std::bad_expected_access equivalent).
 */
template<class E>
class BadExpectedAccess : public std::exception
{
public:
    /// @brief Captures the error the caller tried to read past.
    explicit BadExpectedAccess(E error)
        : _error(std::move(error))
    {
    }

    /// @brief Fixed description; the error itself is available via error().
    [[nodiscard]] const char* what() const noexcept override
    {
        return "disasmpp::Expected::value() called on an Expected holding an error";
    }

    /// @brief The error the Expected held.
    [[nodiscard]] const E& error() const noexcept { return _error; }

private:
    E _error;
};

/**
 * @brief Holds either a value of type T or an error of type E
 *        (std::expected<T, E> equivalent, subset).
 *
 * Construct from a T (implicitly) for success, or from an Unexpected<E> for
 * failure. operator* and operator-> do not check the state, just as with
 * std::expected: calling them on an error is undefined behaviour. value()
 * checks it and throws BadExpectedAccess<E>.
 *
 * Thread safety: none beyond that of T and E (a plain value type).
 *
 * @tparam T Value type; must not be void, a reference or an Unexpected.
 * @tparam E Error type.
 */
template<class T, class E>
class Expected
{
public:
    static_assert(!std::is_void_v<T> && !std::is_reference_v<T>,
                  "Expected<T, E>: T must be a non-void, non-reference type");
    static_assert(!IsUnexpected<std::remove_cv_t<T>>::value, 
                  "Expected<T, E>: T must not be an Unexpected");

    using value_type = T;
    using error_type = E;
    using unexpected_type = Unexpected<E>;

    // Restrict assignment so std::variant cannot become valueless by exception.
    constexpr Expected(const Expected&) = default;
    constexpr Expected(Expected&&) = default;
    constexpr Expected& operator=(const Expected&)
    requires(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_constructible_v<E>) = default;
    constexpr Expected& operator=(Expected&&) 
    requires(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_constructible_v<E>) = default;

    /// @brief Holds a value-initialised T.
    constexpr Expected() noexcept(std::is_nothrow_default_constructible_v<T>)
        requires std::is_default_constructible_v<T>
        : _storage(std::in_place_index<0>)
    {
    }

    /// @brief Holds @p value (success).
    constexpr Expected(const T& value) noexcept(std::is_nothrow_copy_constructible_v<T>)
        : _storage(std::in_place_index<0>, value)
    {
    }

    /// @brief Holds @p value (success).
    constexpr Expected(T&& value) noexcept(std::is_nothrow_move_constructible_v<T>)
        : _storage(std::in_place_index<0>, std::move(value))
    {
    }

    /// @brief Holds the error carried by @p unexpected (failure).
    template<class G>
    requires std::is_constructible_v<E, const G&>
    constexpr explicit(!std::is_convertible_v<const G&, E>)
        Expected(const Unexpected<G>& unexpected) noexcept(std::is_nothrow_constructible_v<E, const G&>)
        : _storage(std::in_place_index<1>, unexpected.error())
    {
    }

    /// @brief Holds the error carried by @p unexpected (failure).
    template<class G>
    requires std::is_constructible_v<E, G>
    constexpr explicit(!std::is_convertible_v<G, E>)
        Expected(Unexpected<G>&& unexpected) noexcept(std::is_nothrow_constructible_v<E, G>)
        : _storage(std::in_place_index<1>, std::move(unexpected).error())
    {
    }

    /// @brief True when a value (not an error) is held.
    [[nodiscard]] constexpr bool has_value() const noexcept { return _storage.index() == 0; }
    
    /// @brief Same as has_value().
    [[nodiscard]] constexpr explicit operator bool() const noexcept { return has_value(); }

    /// @brief The held value. Precondition: has_value() (unchecked).
    [[nodiscard]] constexpr const T& operator*() const& noexcept { return *std::get_if<0>(&_storage); }
    
    /// @brief The held value. Precondition: has_value() (unchecked).
    [[nodiscard]] constexpr T& operator*() & noexcept { return *std::get_if<0>(&_storage); }
    
    /// @brief The held value, moved out. Precondition: has_value() (unchecked).
    [[nodiscard]] constexpr T&& operator*() && noexcept { return std::move(*std::get_if<0>(&_storage)); }
    
    /// @brief Member access to the held value. Precondition: has_value() (unchecked).
    [[nodiscard]] constexpr const T* operator->() const noexcept { return std::get_if<0>(&_storage); }
    
    /// @brief Member access to the held value. Precondition: has_value() (unchecked).
    [[nodiscard]] constexpr T* operator->() noexcept { return std::get_if<0>(&_storage); }

    /// @brief The held value.
    /// @throws BadExpectedAccess<E> if an error is held. Requires a copyable E
    ///         (std::expected mandates the same).
    [[nodiscard]] constexpr const T& value() const&
        requires std::is_copy_constructible_v<E>
    {
        throwIfError();
        return **this;
    }

    /// @brief The held value.
    /// @throws BadExpectedAccess<E> if an error is held. Requires a copyable E
    ///         (std::expected mandates the same).
    [[nodiscard]] constexpr T& value() &
        requires std::is_copy_constructible_v<E>
    {
        throwIfError();
        return **this;
    }

    /// @brief The held value, moved out.
    /// @throws BadExpectedAccess<E> if an error is held. Requires a copyable E
    ///         (std::expected mandates the same).
    [[nodiscard]] constexpr T&& value() &&
        requires std::is_copy_constructible_v<E>
    {
        if (!has_value()) {
            throw BadExpectedAccess<E>(std::move(*this).error());
        }
        return std::move(**this);
    }

    /// @brief The held error. Precondition: !has_value() (unchecked).
    [[nodiscard]] constexpr const E& error() const& noexcept { return *std::get_if<1>(&_storage); }
    
    /// @brief The held error. Precondition: !has_value() (unchecked).
    [[nodiscard]] constexpr E& error() & noexcept { return *std::get_if<1>(&_storage); }

    /// @brief The held error, moved out. Precondition: !has_value() (unchecked).
    [[nodiscard]] constexpr E&& error() && noexcept { return std::move(*std::get_if<1>(&_storage)); }

    /// @brief The held value, or @p fallback converted to T if an error is held.
    template<class U>
    requires(std::is_copy_constructible_v<T> && std::is_convertible_v<U, T>)
    [[nodiscard]] constexpr T value_or(U&& fallback) const&
    {
        return has_value() ? **this : static_cast<T>(std::forward<U>(fallback));
    }

    /// @brief The held value moved out, or @p fallback converted to T if an error is held.
    template<class U>
    requires(std::is_move_constructible_v<T> && std::is_convertible_v<U, T>)
    [[nodiscard]] constexpr T value_or(U&& fallback) &&
    {
        return has_value() ? std::move(**this) : static_cast<T>(std::forward<U>(fallback));
    }

private:
    constexpr void throwIfError() const
    {
        if (!has_value()) {
            throw BadExpectedAccess<E>(error());
        }
    }

    std::variant<T, E> _storage;
};

}  // namespace disasmpp
