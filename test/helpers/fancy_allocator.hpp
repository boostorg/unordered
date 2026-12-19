// Copyright 2006-2011 Daniel James.
// Copyright 2023 Christian Mazakas.
// Copyright 2026 Joaquin M Lopez Munoz.
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#ifndef BOOST_UNORDERED_TEST_HELPERS_FANCY_ALLOCATOR_HPP
#define BOOST_UNORDERED_TEST_HELPERS_FANCY_ALLOCATOR_HPP

#include <boost/core/pointer_traits.hpp>
#include <cstddef>
#include <iterator>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

template <class T> class ptr;
template <class T> class const_ptr;
template <class T> class fancy_allocator;

struct void_ptr
{
  template <typename T> friend class ptr;
  friend class void_const_ptr;

private:
  void* ptr_;

public:
  void_ptr() : ptr_(0) {}
  void_ptr(std::nullptr_t) : ptr_(nullptr) {}

  template <typename T> explicit void_ptr(ptr<T> const& x) : ptr_(x.ptr_) {}

  // I'm not using the safe bool idiom because the containers should be
  // able to cope with bool conversions.
  operator bool() const { return !!ptr_; }

  bool operator==(void_ptr const& x) const { return ptr_ == x.ptr_; }
  bool operator!=(void_ptr const& x) const { return ptr_ != x.ptr_; }
};

class void_const_ptr
{
  template <typename T> friend class const_ptr;

private:
  void const* ptr_;

public:
  void_const_ptr() : ptr_(0) {}
  void_const_ptr(std::nullptr_t) : ptr_(nullptr) {}
  void_const_ptr(void_ptr const& x) : ptr_(x.ptr_) {}

  template <typename T>
  explicit void_const_ptr(const_ptr<T> const& x) : ptr_(x.ptr_)
  {
  }

  // I'm not using the safe bool idiom because the containers should be
  // able to cope with bool conversions.
  operator bool() const { return !!ptr_; }

  bool operator==(void_const_ptr const& x) const { return ptr_ == x.ptr_; }
  bool operator!=(void_const_ptr const& x) const { return ptr_ != x.ptr_; }
};

template <class T> class ptr
{
  friend class fancy_allocator<T>;
  friend class const_ptr<T>;
  friend struct void_ptr;

  T* ptr_;

  ptr(T* x) : ptr_(x) {}

public:
  typedef T element_type;
  typedef typename std::remove_cv<T>::type value_type;
  typedef std::ptrdiff_t difference_type;
  typedef ptr pointer;
  typedef T& reference;
  typedef std::random_access_iterator_tag iterator_category;

  ptr() : ptr_(0) {}
  ptr(std::nullptr_t) : ptr_(nullptr) {}
  explicit ptr(void_ptr const& x) : ptr_((T*)x.ptr_) {}

  T& operator*() const { return *ptr_; }
  T* operator->() const { return ptr_; }
  ptr& operator++()
  {
    ++ptr_;
    return *this;
  }
  ptr operator++(int)
  {
    ptr tmp(*this);
    ++ptr_;
    return tmp;
  }
  ptr& operator--()
  {
    --ptr_;
    return *this;
  }
  ptr operator--(int)
  {
    ptr tmp(*this);
    --ptr_;
    return tmp;
  }

  template <class I>
  typename std::enable_if<std::is_integral<I>::value, ptr>::type
  operator+(I s) const
  {
    return ptr<T>(ptr_ + s);
  }

  template <class I>
  friend typename std::enable_if<std::is_integral<I>::value, ptr>::type
  operator+(I s, ptr p)
  {
    return ptr<T>(s + p.ptr_);
  }

  friend std::ptrdiff_t operator-(ptr x, ptr y)
  {
    return x.ptr_ - y.ptr_;
  }

  template <class I>
  typename std::enable_if<std::is_integral<I>::value, ptr>::type
  operator-(I s) const
  {
    return ptr(ptr_ - s);
  }

  T& operator[](std::ptrdiff_t s) const { return ptr_[s]; }
  bool operator!() const { return !ptr_; }

  ptr& operator+=(std::ptrdiff_t s)
  {
    *this = *this + s;
    return *this;
  }
  ptr& operator-=(std::ptrdiff_t s)
  {
    *this = *this - s;
    return *this;
  }

  static ptr pointer_to(T& p) { return ptr(std::addressof(p)); }

  // I'm not using the safe bool idiom because the containers should be
  // able to cope with bool conversions.
  operator bool() const { return !!ptr_; }

  friend bool operator==(ptr x, ptr y) { return x.ptr_ == y.ptr_; }
  friend bool operator!=(ptr x, ptr y) { return x.ptr_ != y.ptr_; }
  friend bool operator<(ptr x, ptr y) { return x.ptr_ < y.ptr_; }
  friend bool operator>(ptr x, ptr y) { return x.ptr_ > y.ptr_; }
  friend bool operator<=(ptr x, ptr y) { return x.ptr_ <= y.ptr_; }
  friend bool operator>=(ptr x, ptr y) { return x.ptr_ >= y.ptr_; }
};

template <class T> class const_ptr
{
  friend class fancy_allocator<T>;
  friend class void_const_ptr;

  T const* ptr_;

  const_ptr(T const* ptr) : ptr_(ptr) {}

public:
  typedef T const element_type;
  typedef typename std::remove_cv<T>::type value_type;
  typedef std::ptrdiff_t difference_type;
  typedef const_ptr pointer;
  typedef T const& reference;
  typedef std::random_access_iterator_tag iterator_category;

  const_ptr() : ptr_(0) {}
  const_ptr(std::nullptr_t) : ptr_(nullptr) {}
  const_ptr(ptr<T> const& x) : ptr_(x.ptr_) {}
  explicit const_ptr(void_const_ptr const& x) : ptr_((T const*)x.ptr_) {}

  T const& operator*() const { return *ptr_; }
  T const* operator->() const { return ptr_; }
  const_ptr& operator++()
  {
    ++ptr_;
    return *this;
  }
  const_ptr operator++(int)
  {
    const_ptr tmp(*this);
    ++ptr_;
    return tmp;
  }
  const_ptr& operator--()
  {
    --ptr_;
    return *this;
  }
  const_ptr operator--(int)
  {
    const_ptr tmp(*this);
    --ptr_;
    return tmp;
  }

  template <class I>
  typename std::enable_if<std::is_integral<I>::value, const_ptr>::type
  operator+(I s) const
  {
    return const_ptr(ptr_ + s);
  }

  template <class I>
  friend typename std::enable_if<std::is_integral<I>::value, const_ptr>::type
  operator+(I s, const_ptr p)
  {
    return const_ptr<T>(s + p.ptr_);
  }

  friend std::ptrdiff_t operator-(const_ptr x, const_ptr y)
  {
    return x.ptr_ - y.ptr_;
  }

  template <class I>
  typename std::enable_if<std::is_integral<I>::value, const_ptr>::type
  operator-(I s) const
  {
    return const_ptr(ptr_ - s);
  }

  T const& operator[](std::ptrdiff_t s) const { return ptr_[s]; }
  bool operator!() const { return !ptr_; }
  operator bool() const { return !!ptr_; }

  const_ptr& operator+=(std::ptrdiff_t s)
  {
    *this = *this + s;
    return *this;
  }
  const_ptr& operator-=(std::ptrdiff_t s)
  {
    *this = *this - s;
    return *this;
  }

  static const_ptr pointer_to(T const& p)
  {
    return const_ptr(std::addressof(p));
  }

  friend bool operator==(const_ptr x, const_ptr y)
  {
    return x.ptr_ == y.ptr_;
  }
  friend bool operator!=(const_ptr x, const_ptr y)
  {
    return x.ptr_ != y.ptr_;
  }
  friend bool operator<(const_ptr x, const_ptr y)
  {
    return x.ptr_ < y.ptr_;
  }
  friend bool operator>(const_ptr x, const_ptr y)
  {
    return x.ptr_ > y.ptr_;
  }
  friend bool operator<=(const_ptr x, const_ptr y)
  {
    return x.ptr_ <= y.ptr_;
  }
  friend bool operator>=(const_ptr x, const_ptr y)
  {
    return x.ptr_ >= y.ptr_;
  }
};

template <class T> class fancy_allocator
{
public:
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef void_ptr void_pointer;
  typedef void_const_ptr const_void_pointer;
  typedef ptr<T> pointer;
  typedef const_ptr<T> const_pointer;
  typedef T& reference;
  typedef T const& const_reference;
  typedef T value_type;

  template <class U> struct rebind
  {
    typedef fancy_allocator<U> other;
  };

  fancy_allocator() {}
  template <class Y> fancy_allocator(fancy_allocator<Y> const&) {}
  fancy_allocator(fancy_allocator const&) {}
  ~fancy_allocator() {}

  pointer address(reference r) { return pointer(std::addressof(r)); }
  const_pointer address(const_reference r)
  {
    return const_pointer(std::addressof(r));
  }

  pointer allocate(size_type n)
  {
    return pointer(static_cast<T*>(::operator new(n * sizeof(T))));
  }

  template <class Y> pointer allocate(size_type n, const_ptr<Y>)
  {
    return pointer(static_cast<T*>(::operator new(n * sizeof(T))));
  }

  void deallocate(pointer p, size_type) { ::operator delete((void*)p.ptr_); }

  template <class U, class... Args> void construct(U* p, Args&&... args)
  {
    new ((void*)p) U(std::forward<Args>(args)...);
  }

  template <class U> void destroy(U* p) { p->~U(); }

  size_type max_size() const { return 1000; }

  fancy_allocator& operator=(fancy_allocator const&) { return *this; }

  bool operator==(fancy_allocator const&) const { return true; }
  bool operator!=(fancy_allocator const&) const { return false; }
};

namespace boost {
  template <> struct pointer_traits<void_ptr>
  {
    template <class U> struct rebind_to
    {
      typedef ptr<U> type;
    };

    template<class U>
    using rebind=typename rebind_to<U>::type;
  };
} // namespace boost

#endif
