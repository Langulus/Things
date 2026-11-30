# Langulus C++ APIs

The headers in this directory define abstract C++ interfaces for modules and
components (also called parts). Concrete modules implement these interfaces and
are discovered through Langulus reflection when you load a mod. The interfaces
live in the `Langulus::Things` namespace. Include only the API headers required
by the module or application when using the C++ API. Langulus Flow is an
interpreted, esoteric, semi-functional language implemented by the
[Flow library](../../../../Flow/README.md). It can assemble complex scenes using
all reflected types in the framework, including these C++ API interfaces.

## Core conventions

- `*Module` types represent an implementation of a functional subsystem. These
  are also called **module instances**.
- `Part` types represent components reflected by a module. These components
  extend **Thing** objects with specific behaviors.
- `CTTI_Bases` identifies the reflected base interface.
- `CTTI_Producer` identifies the interface that produces or owns a derived part.

## APIs

### Art and generated content

- [Art.hpp](Art.hpp)
  - `ArtModule` - abstract asset module. Can be specialized for images, models, sounds, shaders, etc.
  - `Art` - abstract art content described by type-erased named data lists.

- [Image.hpp](Image.hpp)
  - `Image` - abstract texture or image content with mip/LOD and GPU handle support.
  - `Font` - abstract font content.

- [Mesh.hpp](Mesh.hpp)
  - `Mesh` - abstract geometry content with point, line, and triangle access.

- [Material.hpp](Material.hpp)
  - `Material` - abstract shader material with rate-specific input and output tags.


### Graphics and platform

- [Graphics.hpp](Graphics.hpp)
  - `GraphicsModule` - abstract graphics module. Vulkan and ASCII backends are
    currently available.
  - `Graphics` - base for graphics components.
  - `Renderer` - abstract renderer that takes care of rendering all renderables.
  - `Layer` - a collection of renderables.
  - `Camera` - a 2D/3D viewport with resolution, field of view, and other properties.
  - `Renderable` - gives a **Thing** the ability to be drawn by a renderer.
  - `Light` - supports directional, point, spot, and domain types and affects renderables.

- [Platform.hpp](Platform.hpp)
  - `PlatformModule` - abstract platform module. GLFW and FTXUI implementations
    are currently available; SDL provides input support.
  - `Platform` - base platform part.
  - `Window` - native handle, size, minimization state, and image drawing.
  - `Cursor` - abstract platform cursor.

### File system

- [IO.hpp](IO.hpp)
  - `FileSystem` - resolves files and folders and provides working/data paths.
  - `File` - typed file reads, relative path resolution, metadata, and read/write streams.
  - `Reader` / `Writer` - abstract sequential file streams.
  - `Folder` - folder metadata and relative file/folder resolution.

### Input

- [Input.hpp](Input.hpp)
  - `InputModule` - abstract input module.
  - `Input` - base input part.
  - `InputGatherer` - queues and merges events by event type and state.
  - `InputListener` - receives gathered input events, executes scripts.

### Physical simulation

- [Physical.hpp](Physical.hpp)
  - `PhysicalModule` - abstract physics or physical-world module. Currently,
    only Mod-Physics is available and is used for simple instancing; simulation
    is not supported yet.
  - `Physical` - base physical component.
  - `World` - simulated physical world, populated by **Instances**.
  - `Instance` - supports culling, level-of-detail, model/view transforms, and color.
  - `Bond` - connection or constraint between **Instances**.
  - `Particles` - particle system or emitter.
  - `Field` - physical field.

### UI and users

- [UI.hpp](UI.hpp)
  - `UIModule` - abstract UI module. FTXUI and ImGui implementations exist;
    the ImGui module is currently disabled by toaster mode.
  - `UISystem` - an isolated UI system, filled with **UIParts**.
  - `UIPart` - base UI component.
  - `UIButton`, `UILabel`, and `UIInput` - basic UI components.

- [User.hpp](User.hpp)
  - `UserModule` - abstract user-management module.
  - `User` - abstract user component.

### Artificial intelligence

- [AI.hpp](AI.hpp)
  - `AIModule` - abstract AI module.
  - `AIPart` - base for AI components.
  - `Mind` - able to build associations, convert text prompts into scripts, and execute them.


## Still under development or too niche

<details>
<summary><strong><a href="Economy.hpp">Economy.hpp</a></strong></summary>

  - `Economy` - resolves named resources and converters.
  - `Resource` - supply, demand, consumption, quantity, and local instance queries.
  - `ResourceInstance` - quantity, capacity, supply, demand, and consumption at a location.
  - `Converter` - conversion component and local instance queries.
  - `ConverterInstance` - an instance of a converter.
  - `Trader` - economy participant.

</details>

<details>
<summary><strong><a href="Life.hpp">Life.hpp</a></strong></summary>

  - `Life` - abstract life module.
  - `LifeUnit` - base life component.
  - `Ecosystem` - collection or environment of organisms.
  - `Organism` - individual life form produced within an ecosystem.

</details>

<details>
<summary><strong><a href="Network.hpp">Network.hpp</a></strong></summary>

  - `Network` - abstract networking module.
  - `NetworkPart` - base network component.
  - `Client` - network client.
  - `Server` - network server.
  - `Shared` - network-synchronized object.

</details>

## Implementation guidance

Concrete modules should inherit and implement the relevant module and part
interfaces, while applications should use the interfaces rather than depending
on a specific module implementation. Reflection metadata and `CTTI_Producer`
relationships determine how components are discovered and used in [Flow scripts](../../../../Flow/README.md).
