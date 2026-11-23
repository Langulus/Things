///                                                                           
/// Langulus::Things                                                          
/// Copyright (c) 2013 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "Common.hpp"
#include <Langulus/Event.hpp>
#include <Langulus/Math/Vector.hpp>
#include <Langulus/Verbs/Add.hpp>
#include <Langulus/Testing/Dumping.hpp>


SCENARIO("Testing Event") {
   static MemoryState memoryState;

   (void) MetaDataOf<Event>();
   (void) MetaDataOf<EventState>();
   (void) MetaTagOf<Tags::X>();
   (void) MetaTagOf<Tags::Y>();
   (void) MetaVerbOf<Verbs::Add>();

   GIVEN("The script: Create Event(Keys::A, EventState::Begin, Data(X(666), Y(999))),"
                           " Event(Keys::D, EventState::Begin, Data(X(666), Y(999)))"
   ) {
      const Code code = "Create("
         " Event(Keys::A, EventState::Begin, Data(X(666),   Y(999))),"
         " Event(Keys::D, EventState::End,   Data(X(666+1), Y(999+1))))";

      Many const required = Verbs::Create {
         Keys::A {EventState::Begin, Tags::X {666_real}, Tags::Y { 999_real}},
         Keys::D {EventState::End,   Tags::X {667_real}, Tags::Y {1000_real}}
      };

      WHEN("Parsed") {
         const auto parsed = code.Parse();
         DumpResults(code, parsed, required);
         REQUIRE(parsed == required);
      }
   }

   GIVEN("The script: Create A(EventState::Begin, Data(X(666), Y(999))),"
                           " D(EventState::Begin, Data(X(666), Y(999)))"
   ) {
      const Code code = "Create("
         " A(EventState::Begin, Data(X(666),   Y(999))),"
         " D(EventState::End,   Data(X(666+1), Y(999+1))))";

      Many const required = Verbs::Create {
         Keys::A {EventState::Begin, Tags::X {666_real}, Tags::Y { 999_real}},
         Keys::D {EventState::End,   Tags::X {667_real}, Tags::Y {1000_real}}
      };

      WHEN("Parsed") {
         const auto parsed = code.Parse();
         DumpResults(code, parsed, required);
         REQUIRE(parsed == required);
      }
   }

   REQUIRE(memoryState.Assert());
   REQUIRE_FALSE(Allocator::CollectGarbage());
}