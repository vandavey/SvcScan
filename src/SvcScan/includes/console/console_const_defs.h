/*
* @file
*     console_const_defs.h
* @brief
*     Header file for console constant expression fields.
*/
#pragma once

#ifndef SCAN_CONSOLE_CONST_DEFS_H
#define SCAN_CONSOLE_CONST_DEFS_H

#include "../utils/aliases.h"

namespace scan
{
    /// @brief  CURL URI command-line argument flag alias.
    constexpr char CURL_FLAG_ALIAS = 'c';

    /// @brief  Show help command-line argument flag alias.
    constexpr char HELP_FLAG_ALIAS = 'h';

    /// @brief  Show help symbol command-line argument flag alias.
    constexpr char HELP_SYMBOL_FLAG_ALIAS = '?';

    /// @brief  Enable JSON output command-line argument flag alias.
    constexpr char JSON_FLAG_ALIAS = 'j';

    /// @brief  Output path command-line argument flag alias.
    constexpr char OUTPUT_FLAG_ALIAS = 'o';

    /// @brief  Target port(s) command-line argument flag alias.
    constexpr char PORT_FLAG_ALIAS = 'p';

    /// @brief  Enable SSL/TLS scanning command-line argument flag alias.
    constexpr char SSL_FLAG_ALIAS = 's';

    /// @brief  Scanner thread count command-line argument flag alias.
    constexpr char THREADS_FLAG_ALIAS = 'T';

    /// @brief  Connection timeout command-line argument flag alias.
    constexpr char TIMEOUT_FLAG_ALIAS = 't';

    /// @brief  Enable verbose output command-line argument flag alias.
    constexpr char VERBOSE_FLAG_ALIAS = 'v';

    /// @brief  Named argument flag alias regular expression pattern.
    constexpr c_string_t ALIAS_RGX = R"(^-[?\w]+$)";

    /// @brief  CURL URI command-line argument flag.
    constexpr c_string_t CURL_FLAG = "--curl";

    /// @brief  Application executable name.
    constexpr c_string_t EXE = "svcscan.exe";

    /// @brief  Named argument flag regular expression pattern.
    constexpr c_string_t FLAG_RGX = R"(^--\w+(-*\w*)*$)";

    /// @brief  Show help command-line argument flag.
    constexpr c_string_t HELP_FLAG = "--help";

    /// @brief  Enable JSON output command-line argument flag.
    constexpr c_string_t JSON_FLAG = "--json";

    /// @brief  Output path command-line argument flag.
    constexpr c_string_t OUTPUT_FLAG = "--output";

    /// @brief  Target port(s) command-line argument flag.
    constexpr c_string_t PORT_FLAG = "--port";

    /// @brief  Positional argument regular expression pattern.
    constexpr c_string_t POS_RGX = R"(^(?!-)[!-~\s]+$)";

    /// @brief  Range notation regular expression pattern.
    constexpr c_string_t RANGE_RGX = R"(^\w+-\w+$)";

    /// @brief  Enable SSL/TLS scanning command-line argument flag.
    constexpr c_string_t SSL_FLAG = "--ssl";

    /// @brief  Scanner thread count command-line argument flag.
    constexpr c_string_t THREADS_FLAG = "--threads";

    /// @brief  Connection timeout command-line argument flag.
    constexpr c_string_t TIMEOUT_FLAG = "--timeout";

    /// @brief  Enable verbose output command-line argument flag.
    constexpr c_string_t VERBOSE_FLAG = "--verbose";
}

#endif // !SCAN_CONSOLE_CONST_DEFS_H
