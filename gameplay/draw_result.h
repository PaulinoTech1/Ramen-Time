#pragma once
// What the drawModel(expression) macro in native.cpp hands to drawBuilt.
//
// The macro used to wrap its argument in a lambda with a deduced return type,
// which always returns by value. For an argument that names an existing Model
// (entry.vista, models[k], a cached figure returned by reference, ...) that
// meant a deep copy of every part and vertex vector on every draw, only to
// read it once and throw it away.
//
// DrawResult<decltype((expression))> keeps an lvalue as a reference to the
// existing object and makes anything else (a freshly built Model, or a member
// of a temporary) a value, so no reference ever outlives its object.
#include <type_traits>
namespace ramen {
template<class Expression>
using DrawResult = std::conditional_t<std::is_lvalue_reference_v<Expression>, Expression,
                                      std::remove_cvref_t<Expression>>;
} // namespace ramen
