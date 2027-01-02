[![Langulus::Things CI](https://github.com/Langulus/Entity/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Langulus/Entity/actions/workflows/ci.yml)
# Langulus::Things

Code that uses `Math::LOD` and includes `CppAPI/Art.hpp` or
`CppAPI/Art-Sound.hpp` must include `<Langulus/Math/LOD.hpp>` explicitly.

`CppAPI/Input.hpp` provides generic events but not the built-in `Events` and
`Keys` types. Include `<Langulus/Event.hpp>` to use those types.

Things created from descriptors or scene files retain their children and
locally created parts with or without managed memory. In unmanaged builds,
locally created parts are returned as owning pointer results; use
`As<PartType*>()` to read them in either build. Parts borrowed from a factory
remain owned by that factory. Raw pointers to externally owned objects, such
as stack objects passed to `AddChild()` or `AddPart()`, do not transfer
ownership.

`LoadScene(owner, path)` reads an ordered Flow `Thing(...)` descriptor from
the runtime filesystem. Tags and parts belong to the current Thing; nested
Things are created in declaration order. A bare `{...}` block is evaluated
with its owner as the context. If the block selects a part, that part is
shared with the owner, not recreated. Code inside a tag remains data.

```text
Thing(
   Thing(name(`quad`), Mesh(Box2())),
   Thing(name(`tile`), data(Thing({#quad.Langulus::Things::Mesh}, VulkanRenderable()))),
   Thing(name(`strip`), {create*4 (#tile.data)})
)
```

`#name` searches the current subtree, then successively wider enclosing
scopes. Names must be unique within the first matching scope. `.Thing`
selects the immediate children, and `.PartType` selects a component.
`#target = #source.PartType` replaces the target's local part of that
concrete type with the selected one; `#target = tag(value)` replaces its
local tag of that type. `~` removes the association.
