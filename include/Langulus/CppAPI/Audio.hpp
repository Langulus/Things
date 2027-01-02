///                                                                           
/// Langulus::Things                                                          
/// Copyright (c) 2013 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include "Art-Sound.hpp"
#include <Langulus/Math/Vector.hpp>

namespace Langulus::Things
{
   enum class PlaybackMode {
      Buffered,
      Streamed
   };
   
   enum class PlaybackState {
      Stopped,
      Playing,
      Paused
   };

   ///                                                                        
   ///   Abstract audio module                                                
   struct AudioModule : virtual Module {
      using CTTI_Bases = Module;
      AudioModule() : Downcastable {this}, Module {nullptr} {}

      virtual void SetListener(Math::Vec3 position, Math::Vec3 forward, Math::Vec3 up) = 0;
   };

   struct AudioSource : virtual Part {
      using CTTI_Bases = Part;
      using CTTI_Producer = AudioModule;
      AudioSource() : Downcastable {this} {}

      virtual void Play(Sound const&, PlaybackMode = PlaybackMode::Buffered, bool loop = false) = 0;
      virtual void Pause() = 0;
      virtual void Resume() = 0;
      virtual void Stop() = 0;
      virtual auto GetState() const -> PlaybackState = 0;
      virtual void SetListenerRelative() = 0;
      virtual void SetGain(float) = 0;

      /// Set a world-space position (mono sounds only)                       
      /// Defaults to listener-relative.                                      
      virtual void SetPosition(Math::Vec3) = 0;
   };
}
