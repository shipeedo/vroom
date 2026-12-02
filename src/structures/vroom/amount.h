#ifndef AMOUNT_H
#define AMOUNT_H

/*

This file is part of VROOM.

Copyright (c) 2015-2025, Julien Coupey.
All rights reserved (see LICENSE).

*/

#include <array>
#include <cassert>
#include <vector>

#include "structures/typedefs.h"

namespace vroom {

template <typename E> class AmountExpression {
public:
  Capacity operator[](size_t i) const {
    return static_cast<const E&>(*this)[i];
  };
  std::size_t size() const {
    return static_cast<const E&>(*this).size();
  };
  bool empty() const {
    return size() == 0;
  };
};

// Lexicographical comparison, useful for situations where a total
// order is required.
template <typename E1, typename E2>
bool operator<(const AmountExpression<E1>& lhs,
               const AmountExpression<E2>& rhs) {
  assert(lhs.size() == rhs.size());
  if (lhs.empty()) {
    return false;
  }
  auto last_rank = lhs.size() - 1;
  for (std::size_t i = 0; i < last_rank; ++i) {
    if (lhs[i] < rhs[i]) {
      return true;
    }
    if (lhs[i] > rhs[i]) {
      return false;
    }
  }
  return lhs[last_rank] < rhs[last_rank];
}

template <typename E1, typename E2>
bool operator<=(const AmountExpression<E1>& lhs,
                const AmountExpression<E2>& rhs) {
  bool is_inf = true;
  assert(lhs.size() == rhs.size());
  for (std::size_t i = 0; i < lhs.size(); ++i) {
    if (lhs[i] > rhs[i]) {
      is_inf = false;
      break;
    }
  }

  return is_inf;
}

template <typename E1, typename E2>
bool operator==(const AmountExpression<E1>& lhs,
                const AmountExpression<E2>& rhs) {
  bool is_equal = true;
  assert(lhs.size() == rhs.size());
  for (std::size_t i = 0; i < lhs.size(); ++i) {
    if (lhs[i] != rhs[i]) {
      is_equal = false;
      break;
    }
  }

  return is_equal;
}

class Amount : public AmountExpression<Amount> {

  // Amounts are created and copied in the innermost local search
  // loops, so small ones are stored inline to avoid a heap
  // allocation each time. Larger ones fall back to _heap.
  static constexpr std::size_t INLINE_SIZE = 4;

  std::size_t _size{0};
  std::array<Capacity, INLINE_SIZE> _inline {};
  std::vector<Capacity> _heap;

  bool is_inline() const {
    return _size <= INLINE_SIZE;
  }

  const Capacity* data() const {
    return is_inline() ? _inline.data() : _heap.data();
  }

  Capacity* data() {
    return is_inline() ? _inline.data() : _heap.data();
  }

public:
  Amount() = default;

  explicit Amount(std::size_t size) : _size(size) {
    if (!is_inline()) {
      _heap.assign(size, 0);
    }
  };

  template <typename E> Amount(const AmountExpression<E>& u) : _size(u.size()) {
    if (!is_inline()) {
      _heap.resize(_size);
    }
    auto* d = data();
    for (std::size_t i = 0; i < _size; ++i) {
      d[i] = u[i];
    }
  }

  void push_back(Capacity c) {
    if (_size < INLINE_SIZE) {
      _inline[_size] = c;
    } else {
      if (_size == INLINE_SIZE) {
        _heap.assign(_inline.begin(), _inline.end());
      }
      _heap.push_back(c);
    }
    ++_size;
  }

  Capacity operator[](std::size_t i) const {
    assert(i < _size);
    return data()[i];
  }

  Capacity& operator[](std::size_t i) {
    assert(i < _size);
    return data()[i];
  }

  std::size_t size() const {
    return _size;
  }

  Amount& operator+=(const Amount& rhs) {
    assert(this->size() == rhs.size());
    for (std::size_t i = 0; i < this->size(); ++i) {
      (*this)[i] += rhs[i];
    }
    return *this;
  }

  Amount& operator-=(const Amount& rhs) {
    assert(this->size() == rhs.size());
    for (std::size_t i = 0; i < this->size(); ++i) {
      (*this)[i] -= rhs[i];
    }
    return *this;
  }

#if USE_PYTHON_BINDINGS
  Capacity* get_data() {
    return data();
  };
#endif

  template <class AmountExpression>
  Amount& operator+=(const AmountExpression& rhs) {
    assert(this->size() == rhs.size());
    for (std::size_t i = 0; i < this->size(); ++i) {
      (*this)[i] += rhs[i];
    }
    return *this;
  }

  template <class AmountExpression>
  Amount& operator-=(const AmountExpression& rhs) {
    assert(this->size() == rhs.size());
    for (std::size_t i = 0; i < this->size(); ++i) {
      (*this)[i] -= rhs[i];
    }
    return *this;
  }
};

template <typename E1, typename E2>
class AmountSum : public AmountExpression<AmountSum<E1, E2>> {
  const E1& lhs;
  const E2& rhs;

public:
  AmountSum(const E1& a, const E2& b) : lhs(a), rhs(b) {
    assert(a.size() == b.size());
  }

  Capacity operator[](std::size_t i) const {
    return lhs[i] + rhs[i];
  }

  std::size_t size() const {
    return lhs.size();
  }
};

template <typename E1, typename E2>
auto operator+(const AmountExpression<E1>& u, const AmountExpression<E2>& v)
  -> AmountSum<AmountExpression<E1>, AmountExpression<E2>> {
  return {u, v};
}

template <typename E1, typename E2>
class AmountDiff : public AmountExpression<AmountDiff<E1, E2>> {
  const E1& lhs;
  const E2& rhs;

public:
  AmountDiff(const E1& a, const E2& b) : lhs(a), rhs(b) {
    assert(a.size() == b.size());
  }

  Capacity operator[](std::size_t i) const {
    return lhs[i] - rhs[i];
  }

  std::size_t size() const {
    return lhs.size();
  }
};

template <typename E1, typename E2>
auto operator-(const AmountExpression<E1>& lhs, const AmountExpression<E2>& rhs)
  -> AmountDiff<AmountExpression<E1>, AmountExpression<E2>> {
  return {lhs, rhs};
}

} // namespace vroom

#endif
