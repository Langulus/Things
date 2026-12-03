/// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Sound.hpp"
#include <array>

namespace Langulus::Things
{
   using AudioVector = std::array<float, 3>;
   enum class PlaybackMode { Buffered, Streamed };
   enum class PlaybackState { Stopped, Playing, Paused };

   struct AudioModule : virtual Module {
      using CTTI_Bases = Module;
      AudioModule() : Downcastable {this}, Module {nullptr} {}

      /// Right-handed coordinates; default forward is -Z and up is +Y.
      virtual void SetListener(AudioVector position, AudioVector forward, AudioVector up) = 0;
   };

   struct AudioSource : virtual Part {
      using CTTI_Bases = Part;
      using CTTI_Producer = AudioModule;
      AudioSource() : Downcastable {this} {}

      virtual void Play(Sound const&, PlaybackMode = PlaybackMode::Buffered, bool loop = false) = 0;
      virtual void Pause() = 0;
      virtual void Resume() = 0;
      virtual void Stop() = 0;
      virtual PlaybackState GetState() const = 0;
      /// Set a world-space position (mono sounds only); defaults to listener-relative.
      virtual void SetPosition(AudioVector) = 0;
      virtual void SetListenerRelative() = 0;
      virtual void SetGain(float) = 0;
   };
}
