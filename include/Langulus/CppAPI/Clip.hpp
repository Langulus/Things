/// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Graphics.hpp"
#include <Langulus/Math/Range.hpp>

namespace Langulus::Things
{
   enum class ClipMode { KeepInside, KeepOutside };

   /// Clips descendants in the local XY plane of the owning Thing.
   struct Clip : virtual Graphics {
      using CTTI_Bases = Graphics;
      using CTTI_Producer = Layer;
      Clip() : Downcastable {this} {}

      virtual void Configure(Math::Range2 const&, ClipMode) = 0;
      virtual Math::Range2 GetRectangle() const noexcept = 0;
      virtual ClipMode GetMode() const noexcept = 0;
   };
}
