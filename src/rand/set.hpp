/****************************************************************
**set.hpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-12.
*
* Description: Set type that can efficiently yield elements in
*              random order in addition to insert/remove.
*
*****************************************************************/
#pragma once

// base
#include "error.hpp"

// C++ standard library
#include <map>
#include <vector>

namespace rng {

/****************************************************************
** random_set
*****************************************************************/
// Set type that can efficiently yield elements in random order
// in addition to insert/remove.
template<typename T>
struct random_set {
  [[nodiscard]] bool empty() const {
    CHECK_EQ( v_.size(), m_.size() );
    return v_.empty();
  }

  [[nodiscard]] int size() const {
    CHECK_EQ( v_.size(), m_.size() );
    return v_.size();
  }

  void insert( T const p ) {
    CHECK_EQ( v_.size(), m_.size() );
    if( m_.contains( p ) ) return;
    v_.push_back( p );
    m_[p] = v_.size() - 1;
    CHECK_EQ( v_.size(), m_.size() );
  }

  void erase( T const p ) {
    CHECK_EQ( v_.size(), m_.size() );
    auto const it = m_.find( p );
    if( it == m_.end() ) return;
    int const idx = it->second;
    CHECK( idx >= 0 );
    CHECK( idx < ssize( v_ ) );
    bool const self_swap = idx == ssize( v_ ) - 1;
    std::swap( v_[idx], v_.back() );
    v_.pop_back();
    m_.erase( it );
    CHECK_EQ( v_.size(), m_.size() );
    if( !self_swap ) m_[v_[idx]] = idx;
    CHECK_EQ( v_.size(), m_.size() );
  }

  // Rng is an object that, when called with two integers, gener-
  // ates a random integer in that range (inclusive).
  template<typename Rng>
  [[nodiscard]] T pick( Rng&& rand ) const {
    CHECK( !empty() );
    int const idx = rand( 0, v_.size() - 1 );
    CHECK( idx >= 0 );
    CHECK( idx < ssize( v_ ) );
    return v_[idx];
  }

 private:
  std::vector<T> v_;
  std::map<T, int> m_;
};

} // namespace rng
