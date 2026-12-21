#pragma once

#include <utility>

namespace ev {

struct Nullopt {};
constexpr Nullopt nullopt{};

// Minimal C++14 stand-in for std::optional so we don't require C++17.
template <typename T>
class Optional {
public:
    Optional() : hasValue_(false), value_() {}
    Optional(Nullopt) : hasValue_(false), value_() {}
    Optional(const T& value) : hasValue_(true), value_(value) {}
    Optional(T&& value) : hasValue_(true), value_(std::move(value)) {}

    explicit operator bool() const noexcept { return hasValue_; }
    bool has_value() const noexcept { return hasValue_; }

    const T& operator*() const { return value_; }
    T& operator*() { return value_; }
    const T* operator->() const { return &value_; }
    T* operator->() { return &value_; }

private:
    bool hasValue_;
    T value_;
};

}  // namespace ev
