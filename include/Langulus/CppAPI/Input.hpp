///                                                                           
/// Langulus::Things                                                          
/// Copyright (c) 2013 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include "../Thing.hpp"
#include "../Part.hpp"
#include "../EventCore.hpp"
#include <Langulus/TMap.hpp>
#include <functional>
#include <utility>


namespace Langulus::Things
{
   ///                                                                        
   ///   Abstract input module                                                
   struct InputModule : virtual Module {
      using CTTI_Bases = Module;
      InputModule() : Downcastable {this}
                    , Module {nullptr} {}
   };

   ///                                                                        
   ///   Abstract input part                                                  
   struct Input : virtual Part {
      using CTTI_Bases = Part;
      Input() : Downcastable {this} {}
   };

   using EventSignature = ::std::pair<RTTI::TMeta, EventState>;
   using EventQueue = TMapUnsorted<EventSignature, Event>;

   ///                                                                        
   ///   Abstract input gatherer                                              
   struct InputGatherer : virtual Input {
      using CTTI_Bases = Input;
      using CTTI_Producer = InputModule;

   protected:
      // Accumulated events, dispatched on each Update() to listeners   
      EventQueue mEventQueue;

   public:
      InputGatherer() : Downcastable {this} {}

      /// Push an event to the queue                                          
      void PushEvent(Event const& e) {
         const auto signature = EventSignature {e.GetEvent(), e.GetEventState()};
         auto found = mEventQueue.Find(signature);
         if (found) {
            // Event-state pair already exists, merge payload           
            found.GetVal().Concat(e.GetPayload());
         }
         else {
            // Event-state pair doesn't exist yet                       
            mEventQueue.Merge(signature, e);
         }
      }
   };

   ///                                                                        
   ///   Abstract input listener                                              
   struct InputListener : virtual Input {
      using CTTI_Bases = Input;
      using CTTI_Producer = InputGatherer;

   protected:
      std::function<void(EventQueue const&)> mEventHandler;

   public:
      
      InputListener() : Downcastable {this} {}

      /// Register a native reaction to a batch of input events.
      void SetEventHandler(std::function<void(EventQueue const&)> handler) {
         mEventHandler = std::move(handler);
      }
   };
}
