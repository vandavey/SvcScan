/*
* @file
*     algo.cpp
* @brief
*     Source file for range algorithms and utilities.
*/
#include <cctype>
#include <charconv>
#include <regex>
#include <system_error>
#include "includes/console/util.h"
#include "includes/errors/arg_ex.h"
#include "includes/errors/error_const_defs.h"
#include "includes/ranges/algo.h"

/**
* @brief
*     Determine whether the given data contains only integral numbers.
*     Optionally consider only unsigned integral numbers as valid. When unsigned
*     validation is enabled, the value must also fit within an unsigned integer.
*/
bool scan::algo::is_integral(const string& t_data, bool t_unsigned)
{
    const bool digit = !t_data.empty() && ranges::all_of(t_data, [](char l_ch) -> bool
    {
        return std::isdigit(static_cast<unsigned char>(l_ch)) != 0;
    });

    if (!digit || !t_unsigned)
    {
        return digit;
    }
    uint_t value;
    const char* endp{t_data.data() + t_data.size()};

    const std::from_chars_result result{std::from_chars(t_data.data(), endp, value)};
    return result.ec == std::errc{} && result.ptr == endp;
}

/**
* @brief
*     Determine whether the given data matches the specified regular expression pattern.
*/
bool scan::algo::matches(const string& t_data, const string& t_rgx_pattern)
{
    return std::regex_match(t_data, std::regex(t_rgx_pattern));
}

/**
* @brief
*     Convert the given data to a 16-bit unsigned integer.
*/
uint16_t scan::algo::to_word(const string& t_data)
{
    return static_cast<uint16_t>(to_uint(t_data));
}

/**
* @brief
*     Convert the given data to an unsigned integer. Throws an argument
*     exception when the data is not an integral unsigned integer value.
*/
scan::uint_t scan::algo::to_uint(const string& t_data)
{
    if (!is_integral(t_data, true))
    {
        throw ArgEx{NOT_INTEGRAL_MSG, "t_data"};
    }
    uint_t value{0U};
    std::from_chars(t_data.data(), t_data.data() + t_data.size(), value);

    return value;
}

/**
* @brief
*     Transform the given string characters into their lowercase equivalents.
*/
std::string scan::algo::to_lower(const string& t_data)
{
    string buffer{t_data};
    ranges::transform(buffer.begin(), buffer.end(), buffer.begin(), ::tolower);
    return buffer;
}

/**
* @brief
*     Transform the given string characters into their uppercase equivalents.
*/
std::string scan::algo::to_upper(const string& t_data)
{
    string buffer{t_data};
    ranges::transform(buffer.begin(), buffer.end(), buffer.begin(), ::toupper);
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
