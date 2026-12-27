// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#include <boost/config.hpp>
#include <boost/core/lightweight_test.hpp>
#include <boost/unordered/concurrent_flat_map.hpp>
#include <boost/unordered/concurrent_flat_set.hpp>
#include <boost/unordered/concurrent_node_map.hpp>
#include <boost/unordered/concurrent_node_set.hpp>
#include <cstddef>
#include <forward_list>
#include <string>
#include <vector>

#if !defined(BOOST_NO_CXX20_HDR_CONCEPTS) && !defined(BOOST_NO_CXX20_HDR_RANGES)
#include <ranges>
#endif

namespace {
  struct lookup_key
  {
    int n;
    static unsigned conversions;

    operator int() const
    {
      ++conversions;
      return n;
    }
  };

  unsigned lookup_key::conversions = 0;

  // Non-transparent functors can have other overloads. These must not be
  // selected by bulk visitation when ordinary visitation converts the key.
  struct hash
  {
    std::size_t operator()(int n) const { return static_cast<std::size_t>(n); }
    std::size_t operator()(lookup_key const&) const { return 0; }
  };

  struct equal
  {
    bool operator()(int x, int y) const { return x == y; }
    bool operator()(lookup_key const&, int) const { return false; }
  };

  struct transparent_hash
  {
    using is_transparent = void;
    std::size_t operator()(int n) const { return static_cast<std::size_t>(n); }
    std::size_t operator()(lookup_key const& k) const { return (*this)(k.n); }
  };

  struct transparent_equal
  {
    using is_transparent = void;
    bool operator()(int x, int y) const { return x == y; }
    bool operator()(lookup_key const& k, int y) const { return k.n == y; }
  };

  template<class C>
  void test(typename C::value_type const& a,
    typename C::value_type const& b, bool transparent)
  {
    C c;
    c.insert(a);
    c.insert(b);
    C const& cc = c;

    // Repeated present keys and an absent key, spanning multiple batches.
    std::vector<lookup_key> keys;
    for (std::size_t i = 0; i < 3 * C::bulk_visit_size; ++i) {
      keys.push_back(lookup_key{static_cast<int>(i % 3) + 1});
    }

    std::size_t expected = 2 * C::bulk_visit_size;
    std::size_t count = 0;
    auto visitor = [&count](typename C::value_type const&) { ++count; };

    lookup_key::conversions = 0;
    BOOST_TEST_EQ(c.visit(keys.begin(), keys.end(), visitor), expected);
    BOOST_TEST_EQ(cc.visit(keys.begin(), keys.end(), visitor), expected);
    BOOST_TEST_EQ(cc.cvisit(keys.begin(), keys.end(), visitor), expected);
    BOOST_TEST_EQ(count, 3 * expected);
    if (transparent) {
      BOOST_TEST_EQ(lookup_key::conversions, 0u);
    } else {
      BOOST_TEST_EQ(lookup_key::conversions, 6 * keys.size());
    }

    BOOST_TEST_EQ(cc.cvisit(keys.begin(), keys.begin(), visitor), 0u);
    BOOST_TEST_EQ(count, 3 * expected);

    // Exact-type keys still work, including non-random-access iterators.
    std::forward_list<int> exact_keys{1, 2, 3};
    count = 0;
    BOOST_TEST_EQ(cc.cvisit(exact_keys.begin(), exact_keys.end(), visitor), 2u);
    BOOST_TEST_EQ(count, 2u);
  }

#if !defined(BOOST_NO_CXX20_HDR_CONCEPTS) && !defined(BOOST_NO_CXX20_HDR_RANGES)
  // A C++20 forward iterator can dereference to a prvalue. The by-value
  // predicate consumes that prvalue, so each collision needs a fresh one.
  struct movable_key
  {
    int n;

    explicit movable_key(int x) : n(x) {}
    movable_key(movable_key const&) = default;
    movable_key(movable_key&& x) : n(x.n) { x.n = -1; }
  };

  struct colliding_hash
  {
    std::size_t operator()(int) const { return 0; }
    std::size_t operator()(movable_key const&) const { return 0; }
  };

  struct colliding_pred
  {
    bool operator()(movable_key x, movable_key const& y) const
    {
      return x.n == y.n;
    }

    bool operator()(movable_key x, int y) const { return x.n == y; }
    bool operator()(int x, movable_key const& y) const { return x == y.n; }
    bool operator()(int x, int y) const { return x == y; }
  };

  struct transparent_colliding_hash : colliding_hash
  {
    using is_transparent = void;
  };

  struct transparent_colliding_pred : colliding_pred
  {
    using is_transparent = void;
  };

  void test_prvalue_keys()
  {
    boost::concurrent_flat_set<movable_key, colliding_hash, colliding_pred> exact;
    boost::concurrent_flat_set<int, transparent_colliding_hash,
      transparent_colliding_pred> transparent;
    for (int n = 0; n < 8; ++n) {
      exact.insert(movable_key(n));
      transparent.insert(n);
    }

    auto keys = std::views::iota(0, 8) |
      std::views::transform([](int n) { return movable_key(n); });

    BOOST_TEST_EQ(exact.cvisit(keys.begin(), keys.end(),
      [](movable_key const&) {}), 8u);
    BOOST_TEST_EQ(transparent.cvisit(keys.begin(), keys.end(),
      [](int) {}), 8u);
  }
#endif

  template<class H, class E>
  void test_containers(bool transparent)
  {
    test<boost::concurrent_flat_map<int, int, H, E> >({1, 10}, {2, 20}, transparent);
    test<boost::concurrent_node_map<int, int, H, E> >({1, 10}, {2, 20}, transparent);
    test<boost::concurrent_flat_set<int, H, E> >(1, 2, transparent);
    test<boost::concurrent_node_set<int, H, E> >(1, 2, transparent);
  }
}

int main()
{
  test_containers<hash, equal>(false);
  test_containers<transparent_hash, transparent_equal>(true);

  // The ordinary default hash/equality case needs no custom functors.
  boost::concurrent_flat_set<std::string> strings{"one", "two"};
  std::forward_list<char const*> literals{"one", "two", "three", "one"};
  BOOST_TEST_EQ(strings.cvisit(literals.begin(), literals.end(),
    [](std::string const&) {}), 3u);
#if !defined(BOOST_NO_CXX20_HDR_CONCEPTS) && !defined(BOOST_NO_CXX20_HDR_RANGES)
  test_prvalue_keys();
#endif
  return boost::report_errors();
}
