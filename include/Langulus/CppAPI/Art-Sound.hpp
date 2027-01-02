///                                                                           
/// Langulus::Things                                                          
/// Copyright (c) 2013 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include "Art.hpp"
#include <Langulus/TRef.hpp>
#include <cstdint>
#include <span>

namespace Langulus::Things
{
   struct SoundFormat {
      uint32_t sampleRate;
      uint32_t channels;
      uint64_t frames;
   };

   /// Reads interleaved, signed 16-bit PCM. Each stream has its own cursor.  
   struct SoundStream {
      virtual ~SoundStream() = default;

      /// Destination must hold one or more whole frames. Size is in samples. 
      /// Reads up to the requested count. Zero means end of stream.          
      virtual size_t Read(std::span<int16_t> destination) = 0;
      virtual void Rewind() = 0;
   };

   ///                                                                        
   ///   Abstract sound content                                               
   struct Sound : Art {
      using CTTI_Bases = Art;
      Sound() : Downcastable {this} {}

      virtual auto GetFormat() const noexcept -> SoundFormat = 0;
      virtual auto OpenStream() const -> Ref<SoundStream> = 0;
   };
}
