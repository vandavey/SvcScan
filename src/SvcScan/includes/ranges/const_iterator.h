/*
* @file
*     const_iterator.h
* @brief
*     Header file for a generic constant contiguous iterator.
*/
#pragma once

#ifndef SCAN_CONST_ITERATOR_H
#define SCAN_CONST_ITERATOR_H

#include <compare>
#include "../utils/aliases.h"
#include "iterator.h"
#include "iterator_traits.h"

namespace scan
{
    /**
    * @brief
    *     Generic constant contiguous iterator.
    */
    template<class T>
    class ConstIterator
    {
    public:  /* Type Aliases */
        using value_type      = typename IteratorTraits<const T>::value_type;
        using pointer         = typename IteratorTraits<const T>::pointer;
        using reference       = typename IteratorTraits<const T>::reference;
        using difference_type = typename IteratorTraits<const T>::difference_type;

        using iterator_category = typename IteratorTraits<const T>::iterator_category;
        using iterator_concept  = typename IteratorTraits<const T>::iterator_concept;

    private:  /* Fields */
        pointer m_ptr;  // Range value pointer

    public:  /* Constructors & Destructor */
        /**
        * @brief
        *     Initialize the object.
        */
        constexpr ConstIterator() noexcept : ConstIterator{nullptr}
        {
        }

        constexpr ConstIterator(const ConstIterator&) = default;
        constexpr ConstIterator(ConstIterator&&) = default;

        /**
        * @brief
        *     Initialize the object.
        */
        constexpr explicit ConstIterator(pointer t_ptr) noexcept : m_ptr{t_ptr}
        {
        }

        /**
        * @brief
        *     Initialize the object.
        */
        constexpr ConstIterator(Iterator<T> t_iter) noexcept : ConstIterator{t_iter.ptr()}
        {
        }

        constexpr ~ConstIterator() = default;

    public:  /* Operators */
        constexpr ConstIterator& operator=(const ConstIterator&) = default;
        constexpr ConstIterator& operator=(ConstIterator&&) = default;

        /**
        * @brief
        *     Addition assignment operator overload.
        */
        constexpr ConstIterator& operator+=(difference_type t_offset) noexcept
        {
            m_ptr += t_offset;
            return *this;
        }

        /**
        * @brief
        *     Subtraction assignment operator overload.
        */
        constexpr ConstIterator& operator-=(difference_type t_offset) noexcept
        {
            m_ptr -= t_offset;
            return *this;
        }

        constexpr strong_ordering operator<=>(const ConstIterator&) const = default;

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
        constexpr ConstIterator operator+(difference_type t_offset) const noexcept
        {
            return ConstIterator{m_ptr + t_offset};
        }

        /**
        * @brief
        *     Subtraction operator overload.
        */
        constexpr ConstIterator operator-(difference_type t_offset) const noexcept
        {
            return ConstIterator{m_ptr - t_offset};
        }

        /**
        * @brief
        *     Distance operator overload.
        */
        constexpr difference_type operator-(ConstIterator t_iter) const noexcept
        {
            return m_ptr - t_iter.m_ptr;
        }

        /**
        * @brief
        *     Preincrement operator overload.
        */
        constexpr ConstIterator& operator++() noexcept
        {
            ++m_ptr;
            return *this;
        }

        /**
        * @brief
        *     Postincrement operator overload.
        */
        constexpr ConstIterator operator++(int) noexcept
        {
            ConstIterator copy{*this};
            ++*this;
            return copy;
        }

        /**
        * @brief
        *     Predecrement operator overload.
        */
        constexpr ConstIterator& operator--() noexcept
        {
            --m_ptr;
            return *this;
        }

        /**
        * @brief
        *     Postdecrement operator overload.
        */
        constexpr ConstIterator operator--(int) noexcept
        {
            ConstIterator copy{*this};
            --*this;
            return copy;
        }

        /**
        * @brief
        *     Addition operator overload.
        */
        friend constexpr ConstIterator operator+(difference_type t_offset,
                                                 ConstIterator t_iter)
            noexcept
        {
            return t_iter + t_offset;
        }

    public:  /* Methods */
        /**
        * @brief
        *     Get the underlying constant pointer.
        */
        constexpr pointer ptr() const noexcept
        {
            return m_ptr;
        }
    };

    /**
    * @brief
    *     Distance operator overload.
    */
    template<class T>
    constexpr typename Iterator<T>::difference_type operator-(const Iterator<T>& t_lhs,
                                                              const ConstIterator<T>& t_rhs)
        noexcept
    {
        return t_lhs.ptr() - t_rhs.ptr();
    }

    /**
    * @brief
    *     Distance operator overload.
    */
    template<class T>
    constexpr typename ConstIterator<T>::difference_type operator-(const ConstIterator<T>& t_lhs,
                                                                   const Iterator<T>& t_rhs)
        noexcept
    {
        return t_lhs.ptr() - t_rhs.ptr();
    }
}

#endif // !SCAN_CONST_ITERATOR_H
