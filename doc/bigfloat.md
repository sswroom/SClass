# BigFloat

`Math::BigFloat` is a fixed-capacity arbitrary-precision decimal number. Its
mantissa is stored in binary words and a decimal exponent places the decimal
point. The capacity is chosen per instance; calculations are bounded by that
capacity and are not exact when they exceed the available precision.

The public API is declared in [`header/Math/BigFloat.h`](../header/Math/BigFloat.h)
and implemented in [`src/Math/BigFloat.cpp`](../src/Math/BigFloat.cpp).

## Construction and capacity

The size argument is a capacity in **bytes**, not a digit count. It is rounded
up to a multiple of `sizeof(UIntOS)` and has a minimum of 16 bytes.

```cpp
Math::BigFloat amount(128, CSTR("123.45"));
Math::BigFloat divisor(128, (IntOS)2);
Math::BigFloat result(128);
```

Constructors accept a decimal `Text::CStringNN`, an `IntOS`, or another
`BigFloat`. `GetSize()` returns the configured capacity in bytes. When
operands have different capacities, arithmetic uses the capacity of the
mutated (left-hand) instance.

## Input and output

Assign values with `operator=`. Decimal strings accept a leading minus sign,
an optional decimal point, and an optional signed decimal exponent. The
exponent is written as a trailing sign and digits, without an `e`; for example,
`"1.25-3"` represents `0.00125`. `"NaN"` is also accepted, case-insensitively.

Use either `ToString(UnsafeArray<UTF8Char>)` to write a NUL-terminated string
to a caller-provided buffer, or `ToString(NN<Text::StringBuilderUTF8>)` to
append the representation to a string builder. Small or large exponents may
be formatted with the same signed exponent suffix. NaN formats as `"NaN"`.

## Arithmetic

The compound operators mutate their left-hand operand and return it:

| Operator | Operation |
| --- | --- |
| `+=`, `-=` | Add or subtract another `BigFloat`. |
| `*=` | Multiply by another `BigFloat` or by an `IntOS`. |
| `/=` | Divide by another `BigFloat` or by a `UIntOS`. |

For example:

```cpp
Math::BigFloat value(128, CSTR("5"));
Math::BigFloat half(128, CSTR("2"));
value /= NN<const Math::BigFloat>::FromPtr(&half); // value is 2.5
```

Division by zero does not throw: it sets the result to NaN. NaN propagates
through arithmetic. `IsNaN()` detects it, and `IsZero()` returns false for
NaN. Equality and ordered comparisons involving NaN are false; inequality is
true.

`ToNeg()` negates the receiver. The comparison operators compare two
`BigFloat` values.

## Mathematical helpers

These methods write their result into the receiver:

| Method | Result |
| --- | --- |
| `Factorial(n)` | `n!`; values below 1 produce 1. |
| `SetPI()` | An approximation of π. |
| `SetE(x)` | An approximation of `e^x`. |
| `SetLn(x)` | An approximation of the natural logarithm `ln(x)`. |
| `SetSin(x)`, `SetCos(x)` | Sine and cosine, with `x` in radians. |
| `SetTan(x)` | Tangent, computed from sine divided by cosine. |

These series-based calculations are limited by the receiver's capacity and
input magnitude. `SetLn` requires a positive input; it does not report domain
errors (a negative input leaves the receiver unchanged, and zero is
unsupported). Trigonometric methods do not reduce large inputs to a principal
range before evaluating their series.

`CalcPow` and `ToSqrt` are declared in the header but currently have no
definitions in the implementation.

## Tests

The focused arithmetic test is
[`main/Math/BigFloatDivTest.cpp`](../main/Math/BigFloatDivTest.cpp). From
`build/Linux_dbg_x64`, build and run it with:

```sh
smake BigFloatDivTest
./bin/BigFloatDivTest
```

The PI calculation also has a standalone test in
[`main/Math/BigFloatPITest.cpp`](../main/Math/BigFloatPITest.cpp).
