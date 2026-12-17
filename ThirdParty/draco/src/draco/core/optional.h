#ifndef DRACO_CORE_OPTIONAL_H_
#define DRACO_CORE_OPTIONAL_H_

#include <utility>

namespace std {

struct nullopt_t {
  explicit nullopt_t(int) {}
};

static const nullopt_t nullopt(0);

template <typename T>
class optional {
 public:
  optional() : has_value_(false), value_() {}
  optional(nullopt_t) : has_value_(false), value_() {}
  optional(const T& value) : has_value_(true), value_(value) {}
  optional(const optional& other) : has_value_(other.has_value_), value_(other.value_) {}

  optional& operator=(nullopt_t) {
    has_value_ = false;
    value_ = T();
    return *this;
  }

  optional& operator=(const T& value) {
    has_value_ = true;
    value_ = value;
    return *this;
  }

  explicit operator bool() const { return has_value_; }
  bool has_value() const { return has_value_; }
  T& value() { return value_; }
  const T& value() const { return value_; }

 private:
  bool has_value_;
  T value_;
};

}  // namespace std

#endif  // DRACO_CORE_OPTIONAL_H_
