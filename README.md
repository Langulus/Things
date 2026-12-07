[![Langulus::Things CI](https://github.com/Langulus/Entity/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Langulus/Entity/actions/workflows/ci.yml)
# Langulus::Things

Code that uses `Math::LOD` and includes `CppAPI/Art.hpp` or
`CppAPI/Sound.hpp` must include `<Langulus/Math/LOD.hpp>` explicitly.

`CppAPI/Input.hpp` provides generic events but not the built-in `Events` and
`Keys` types. Include `<Langulus/Event.hpp>` to use those types.
