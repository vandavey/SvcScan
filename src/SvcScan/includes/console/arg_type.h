/*
* @file
*     arg_type.h
* @brief
*     Header file for a command-line argument type enumeration.
*/
#pragma once

#ifndef SCAN_ARG_TYPE_H
#define SCAN_ARG_TYPE_H

#include <cstdint>

namespace scan
{
    /**
    * @brief
    *     Command-line argument type enumeration.
    */
    enum class ArgType : uint8_t
    {
        unknown,  // Unknown argument type
        alias,    // Argument alias (e.g., -f)
        flag,     // Argument flag (e.g., --foo)
        value     // Positional or named argument value
    };
}

#endif // !SCAN_ARG_TYPE_H
