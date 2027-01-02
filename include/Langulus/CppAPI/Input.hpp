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

   inline void QueueInputEvent(EventQueue& queue, Event const& event) {
      const auto signature = EventSignature {event.GetEvent(), event.GetEventState()};
      if (auto found = queue.Find(signature)) {
         found.GetVal().Concat(event.GetPayload());
         if ((event.GetEventState().IsBegin() or event.GetEventState().IsEnd())
         and event.GetTimestamp() > found.GetVal().GetTimestamp())
            found.GetVal().SetTimestamp(event.GetTimestamp());
      }
      else queue.Merge(signature, event);
   }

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
         QueueInputEvent(mEventQueue, e);
      }
   };

   ///                                                                        
   ///   Abstract input listener                                              
   struct InputListener : virtual Input {
      using CTTI_Bases = Input;
      using CTTI_Producer = InputGatherer;

   protected:
      std::function<void(EventQueue const&)> mEventHandler;
      TMany<Event> mPendingEmits;

   public:
      
      InputListener() : Downcastable {this} {}

      /// Register a native reaction to a batch of input events.              
      void SetEventHandler(std::function<void(EventQueue const&)> handler) {
         mEventHandler = std::move(handler);
      }

      /// Queue one scoped event without merging repeated signatures.         
      void QueueEmit(Event const& event) {
         mPendingEmits << event;
      }
   };
}
