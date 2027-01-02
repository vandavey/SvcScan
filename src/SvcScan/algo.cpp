/*
* @file
*     algo.cpp
* @brief
*     Source file for range algorithms and utilities.
*/
#include <cctype>
#include <charconv>
#include <cmath>
#include <system_error>
#include "includes/console/util.h"
#include "includes/errors/arg_ex.h"
#include "includes/errors/error_const_defs.h"
#include "includes/ranges/algo.h"

namespace
{
    /**
    * @brief
    *     Attempt to parse the given data as an integral value
    *     of the specified type without throwing exceptions.
    */
    template<scan::Integral T>
    bool to_integral(const std::string& t_data, T& t_result) noexcept
    {
        bool is_valid{false};

        if (!t_data.empty())
        {
            const char* first{t_data.data()};
            const char* const last{first + t_data.size()};

            // Advance pointer to ignore leading '+' character
            if constexpr (std::is_signed_v<T>)
            {
                if (*first == '+')
                {
                    ++first;
                }
            }

            if (first != last)
            {
                T result{};
                const auto [ptr, ec]{std::from_chars(first, last, result)};

                if (is_valid = ec == std::errc{} && ptr == last)
                {
                    t_result = result;
                }
            }
        }
        return is_valid;
    }

    /**
    * @brief
    *     Parse the given data as an integral value of the
    *     specified type, throwing on invalid input or overflow.
    */
    template<scan::Integral T>
    T to_integral(const std::string& t_data)
    {
        T result{};

        if (!::to_integral(t_data, result))
        {
            throw scan::ArgEx{scan::NOT_INTEGRAL_MSG, "t_data"};
        }
        return result;
    }
}

/**
* @brief
*     Determine whether the given data contains only integral numbers.
*     Optionally consider only unsigned integral numbers as valid.
*/
bool scan::algo::is_integral(const string& t_data, bool t_unsigned)
{
    const size_t size{t_data.size()};

    const bool has_sign{!t_unsigned
                        && size > 1
                        && any_eq(t_data[0], CHAR_DASH, '+')};

    return size > 0 && ranges::all_of(t_data | views::drop(has_sign ? 1 : 0),
                                      [](char l_ch) -> bool
                                      {
                                          return std::isdigit(static_cast<uchar_t>(l_ch));
                                      });
}

/**
* @brief
*     Determine whether the given data matches the specified regular expression pattern.
*/
bool scan::algo::matches(const string& t_data, const string& t_rgx_pattern)
{
    return matches(t_data, regex{t_rgx_pattern, std::regex_constants::optimize});
}

/**
* @brief
*     Determine whether the given data matches the specified regular expression.
*/
bool scan::algo::matches(const string& t_data, const regex& t_rgx)
{
    return std::regex_match(t_data, t_rgx);
}

/**
* @brief
*     Convert the given data to a signed integer.
*     Returns true if parsing succeeds, otherwise false.
*/
bool scan::algo::to_int(const string& t_data, int& t_result) noexcept
{
    return ::to_integral(t_data, t_result);
}

/**
* @brief
*     Convert the given data to an unsigned integer.
*     Returns true if parsing succeeds, otherwise false.
*/
bool scan::algo::to_uint(const string& t_data, uint_t& t_result) noexcept
{
    return ::to_integral(t_data, t_result);
}

/**
* @brief
*     Convert the given data to a 16-bit unsigned integer.
*     Returns true if parsing succeeds, otherwise false.
*/
bool scan::algo::to_word(const string& t_data, uint16_t& t_result) noexcept
{
    return ::to_integral(t_data, t_result);
}

/**
* @brief
*     Convert the given data to a 16-bit unsigned integer.
*/
uint16_t scan::algo::to_word(const string& t_data)
{
    return ::to_integral<uint16_t>(t_data);
}

/**
* @brief
*     Convert the given data to an unsigned integer.
*/
scan::uint_t scan::algo::to_uint(const string& t_data)
{
    return ::to_integral<uint_t>(t_data);
}

/**
* @brief
*     Convert the given data to a signed integer.
*/
int scan::algo::to_int(const string& t_data)
{
    return ::to_integral<int>(t_data);
}

/**
* @brief
*     Transform the given string characters into their lowercase equivalents.
*/
std::string scan::algo::to_lower(const string& t_data)
{
    string buffer{t_data};

    ranges::transform(buffer.begin(),
                      buffer.end(),
                      buffer.begin(),
                      [](uchar_t l_ch) -> char
                      {
                          return static_cast<char>(std::tolower(l_ch));
                      });
    return buffer;
}

/**
* @brief
*     Transform the given string characters into their uppercase equivalents.
*/
std::string scan::algo::to_upper(const string& t_data)
{
    string buffer{t_data};

    ranges::transform(buffer.begin(),
                      buffer.end(),
                      buffer.begin(),
                      [](uchar_t l_ch) -> char
                      {
                          return static_cast<char>(std::toupper(l_ch));
                      });
    return buffer;
}

/**
* @brief
*     Add an underline to the given data.
*/
std::string scan::algo::underline(const string& t_data, char t_ln_char)
{
    const char ln_char{t_ln_char == CHAR_NULL ? CHAR_DASH : t_ln_char};
    return concat(t_data, LF, underline(t_data.size(), ln_char));
}

/**
* @brief
*     Colorize and add an underline to the given data.
*/
std::string scan::algo::underline(const string& t_data, Color t_color, char t_ln_char)
{
    const string colored_data{util::colorize(t_data, t_color)};
    const char ln_char{t_ln_char == CHAR_NULL ? CHAR_DASH : t_ln_char};

    return concat(colored_data, LF, underline(t_data.size(), ln_char));
}
