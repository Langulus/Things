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
#include <Langulus/Verbs/Emit.hpp>
#include <Langulus/Testing/Dumping.hpp>


SCENARIO("Testing Event") {
   static MemoryState memoryState;

   (void) MetaDataOf<Event>();
   (void) MetaDataOf<EventState>();
   (void) MetaTagOf<Keys::A>();
   (void) MetaTagOf<Keys::D>();
   (void) MetaTagOf<Tags::X>();
   (void) MetaTagOf<Tags::Y>();
   (void) MetaVerbOf<Verbs::Add>();
   (void) MetaVerbOf<Verbs::Emit>();

   GIVEN("A script emitting independently tagged events") {
      const Code code = "? emit ("
         " Keys::A(EventState::Begin, Data(X(666), Y(999))),"
         " Keys::D(EventState::End, Data(X(667), Y(1000)))"
      ")";

      Many const required = Verbs::Emit {
         Keys::A {EventState::Begin, Tags::Data {Tags::X {666_real}, Tags::Y {999_real}}},
         Keys::D {EventState::End,   Tags::Data {Tags::X {667_real}, Tags::Y {1000_real}}}
      }.In(Many::Past());

      WHEN("Parsed") {
         const auto parsed = code.Parse();
         DumpResults(code, parsed, required);
         REQUIRE(parsed == required);
      }
   }

   REQUIRE(memoryState.Assert());
   REQUIRE_FALSE(Allocator::CollectGarbage());
}

TEST_CASE("Tagged event conversion") {
   Event event {Keys::A {EventState::Begin, Tags::X {666_real}}};
   REQUIRE(event.GetEvent() == MetaTagOf<Keys::A>());
   REQUIRE(event.GetEvent() != MetaTagOf<Keys::D>());
   REQUIRE(event.GetEventState() == EventState::Begin);
   REQUIRE(event.GetPayload() == Many {Tags::X {666_real}});
}