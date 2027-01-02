/*
* @file
*     iterator.h
* @brief
*     Header file for a generic contiguous iterator.
*/
#pragma once

#ifndef SCAN_ITERATOR_H
#define SCAN_ITERATOR_H

#include <compare>
#include "../utils/aliases.h"
#include "iterator_traits.h"

namespace scan
{
    /**
    * @brief
    *     Generic contiguous iterator.
    */
    template<class T>
    class Iterator
    {
    public:  /* Type Aliases */
        using value_type      = typename IteratorTraits<T>::value_type;
        using pointer         = typename IteratorTraits<T>::pointer;
        using reference       = typename IteratorTraits<T>::reference;
        using difference_type = typename IteratorTraits<T>::difference_type;

        using iterator_category = typename IteratorTraits<T>::iterator_category;
        using iterator_concept  = typename IteratorTraits<T>::iterator_concept;

    private:  /* Fields */
        pointer m_ptr;  // Range value pointer

    public:  /* Constructors & Destructor */
        /**
        * @brief
        *     Initialize the object.
        */
        constexpr Iterator() noexcept : Iterator{nullptr}
        {
        }

        constexpr Iterator(const Iterator&) = default;
        constexpr Iterator(Iterator&&) = default;

        /**
        * @brief
        *     Initialize the object.
        */
        constexpr explicit Iterator(pointer t_ptr) noexcept : m_ptr{t_ptr}
        {
        }

        constexpr ~Iterator() = default;

    public:  /* Operators */
        constexpr Iterator& operator=(const Iterator&) = default;
        constexpr Iterator& operator=(Iterator&&) = default;

        /**
        * @brief
        *     Addition assignment operator overload.
        */
        constexpr Iterator& operator+=(difference_type t_offset) noexcept
        {
            m_ptr += t_offset;
            return *this;
        }

        /**
        * @brief
        *     Subtraction assignment operator overload.
        */
        constexpr Iterator& operator-=(difference_type t_offset) noexcept
        {
            m_ptr -= t_offset;
            return *this;
        }

        constexpr strong_ordering operator<=>(const Iterator&) const = default;

        /**
        * @brief
        *     Dereference operator overload.
        */
        constexpr pointer operator->() const noexcept
        {
            return m_ptr;
        }

        /**
        * @brief
        *     Indirection operator overload.
        */
        constexpr reference operator*() const noexcept
        {
            return *m_ptr;
        }

        /**
        * @brief
        *     Subscript operator overload.
        */
        constexpr reference operator[](difference_type t_index) const noexcept
        {
            return m_ptr[t_index];
        }

        /**
        * @brief
        *     Addition operator overload.
        */
        constexpr Iterator operator+(difference_type t_offset) const noexcept
        {
            return Iterator{m_ptr + t_offset};
        }

        /**
        * @brief
        *     Subtraction operator overload.
        */
        constexpr Iterator operator-(difference_type t_offset) const noexcept
        {
            return Iterator{m_ptr - t_offset};
        }

        /**
        * @brief
        *     Distance operator overload.
        */
        constexpr difference_type operator-(Iterator t_iter) const noexcept
        {
            return m_ptr - t_iter.m_ptr;
        }

        /**
        * @brief
        *     Preincrement operator overload.
        */
        constexpr Iterator& operator++() noexcept
        {
            ++m_ptr;
            return *this;
        }

        /**
        * @brief
        *     Postincrement operator overload.
        */
        constexpr Iterator operator++(int) noexcept
        {
            Iterator copy{*this};
            ++*this;
            return copy;
        }

        /**
        * @brief
        *     Predecrement operator overload.
        */
        constexpr Iterator& operator--() noexcept
        {
            --m_ptr;
            return *this;
        }

        /**
        * @brief
        *     Postdecrement operator overload.
        */
        constexpr Iterator operator--(int) noexcept
        {
            Iterator copy{*this};
            --*this;
            return copy;
        }

        /**
        * @brief
        *     Addition operator overload.
        */
        friend constexpr Iterator operator+(difference_type t_offset, Iterator t_iter)
            noexcept
        {
            return t_iter + t_offset;
        }

    public:  /* Methods */
        /**
        * @brief
        *     Get the underlying pointer.
        */
        constexpr pointer ptr() const noexcept
        {
            return m_ptr;
        }
    };
}

#endif // !SCAN_ITERATOR_H
