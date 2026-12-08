///
/// Langulus::Things
/// Copyright (c) 2013 Dimo Markov <team@langulus.com>
/// Part of the Langulus framework, see https://langulus.com
///
/// SPDX-License-Identifier: GPL-3.0-or-later
///
#pragma once
#include "Langulus/MetaOf.hpp"
#include "Langulus/CT/Convertible.hpp"
#include "Langulus/CT/Event.hpp"
//#include "Langulus/RTTI/Definition.hpp"
#include <Langulus/Time.hpp>
#include <Langulus/TTag.hpp>
#include "Things/Export.hpp"

#include <Langulus/Annies/Components/Multiprovider.hpp>


namespace Langulus
{
   ///
   /// MARK: Event state
   struct EventState {
      using CTTI_POD       = Yup;
      using CTTI_Nullable  = Yup;

      enum Enum : int {
         Point = 0,  // Default event state - a point event, that
                     // does not have a beginning or end, it happens
                     // once, immediately
         Begin = 1,  // The beginning of an event, such as key press
         End   = 2,  // The end of an event, such as key release

         // Hold event, generated inbetween Begin and End events
         Hold  = Begin|End
      };

      using CTTI_Values = Types<
         NamedValue<Enum::Point, "EventState::Point">,
         NamedValue<Enum::Begin, "EventState::Begin">,
         NamedValue<Enum::End, "EventState::End">,
         NamedValue<Enum::Hold, "EventState::Hold">
      >;
      using CTTI_Typed  = ::std::underlying_type_t<Enum>;
      using Type        = CTTI_Typed;

      Type mState = Enum::Point;

      constexpr EventState() noexcept = default;

      /// Construct from internal type
      constexpr EventState(const Type& state) noexcept
         : mState {state} {}

      /// Checks if the event isn't default (isn't immediate)
      explicit constexpr operator bool() const noexcept {
         return mState != Enum::Point;
      }

      constexpr bool operator == (const EventState&) const noexcept = default;

      /// Operator for combining states (nondestructively)
      constexpr EventState operator + (const EventState& state) const noexcept {
         return {mState | state.mState};
      }

      /// Operator for excluding states (nondestructively)
      constexpr EventState operator - (const EventState& state) const noexcept {
         return {mState & (~state.mState)};
      }

      /// Operator for adding (destructively) states to this one
      constexpr EventState& operator += (const EventState& state) noexcept {
         mState |= state.mState;
         return *this;
      }

      /// Operator for removing (destructively) states from this one
      constexpr EventState& operator -= (const EventState& state) noexcept {
         mState &= ~state.mState;
         return *this;
      }

      /// Operator for checking if a combination of states is enabled
      ///   @param state the state combination to check
      ///   @return true if all the provided states are enabled
      constexpr bool operator & (const EventState& state) const noexcept {
         return state == (mState & state.mState);
      }

      /// Operator for checking if a combination of states is disabled
      ///   @param state the state combination to check
      ///   @return true if all the provided states are disabled
      constexpr bool operator % (const EventState& state) const noexcept {
         return 0 == (mState & state.mState);
      }

      /// Is this event immediate (has no beginning and end)?
      constexpr bool IsPoint() const noexcept {
         return mState == Enum::Point;
      }

      /// Is this the beginning of an event?
      constexpr bool IsBegin() const noexcept {
         return mState == Enum::Begin;
      }

      /// Is this the end of a started event?
      constexpr bool IsEnd() const noexcept {
         return mState == Enum::End;
      }

      /// Reset the state
      constexpr void Reset() noexcept {
         mState = 0;
      }
   };
}

namespace Langulus::Annies::Inner
{
   /// Event extends the usual type-erased Many, by adding charge and
   /// type as members.
   using EventBase = typename ManyBase::template Include<
      Com::Stack<TMeta, 1>,         // Add the event type
      Com::Stack<EventState, 2>,    // Add the event state
      Com::Stack<TimePoint, 3>      // Add the timestamp of creation
   >;
}

namespace Langulus
{
   ///
   /// MARK:  Event
   ///
   ///   Simply a named container, that has some of the conventional data
   /// associated with events, like event type, state and timestamp moved
   /// to the stack, for less allocations and faster runtime retrieval.
   ///   Events are often used as arguments for Verbs::Emit.
   struct Event : Annies::Inner::EventBase {
      using CTTI_ReflectAs = Event;
      using CTTI_Event     = Yup;
      using CTTI_Deep      = No;
      using Base           = Annies::Inner::EventBase;
      using DMeta          = RTTI::DMeta;
      using TMeta          = RTTI::TMeta;

      constexpr Event() noexcept {
         this->ConstructDefault();
         SetTimestamp(SteadyClock::Now());
      }
      constexpr Event(Event const& other) {
         this->Absorb(Refer(other));
      }
      constexpr Event(Event&& other) noexcept  {
         this->Absorb(Move(other));
      }

      /// Descriptor-construction
      LANGULUS_API(THINGS) Event(Describe&&);
      LANGULUS_API(THINGS) Event(Tag const&);

      template<CT::Tag T> requires (not Same<Decay<T>, Tag>)
      Event(T const& tag) : Event {Tag {Langulus::Absorb, tag}} {}

      /// LOCAL (not upstream): access the stack members (type, state, time)
      /// directly. Container's Get<T, N>() reads the payload's dimension
      /// instead, so any event with a payload (e.g. a window handle)
      /// asserted "Type mismatch" in SetEvent/SetTimestamp.
      template<class T, Annies::Cid ID>
      T& StackRef() noexcept {
         return this->Annies::Com::Stack<T, ID>::operator * ();
      }
      template<class T, Annies::Cid ID>
      T const& StackRef() const noexcept {
         return this->Annies::Com::Stack<T, ID>::operator * ();
      }

      constexpr ~Event() noexcept {
         this->Destroy();
      }

      /// Create an event of particular kind
      ///   @param event what is the event?
      ///   @param arguments... arguments for the descriptor
      ///   @return the new event instance
      static Event From(TMeta event, EventState state, auto&&...arguments) {
         Event result {LglsFwd(arguments)...};
         result.SetEvent(event);
         result.SetEventState(state);
         return Abandon(result);
      }

      static Event Like(Event const& event, auto&&...arguments) {
         Event result {LglsFwd(arguments)...};
         result.SetEvent(event.GetEvent());
         return Abandon(result);
      }

      /// Set what this event is
      void SetEvent(TMeta event) noexcept {
         StackRef<TMeta, 1>() = event;
      }

      /// What is happening in that event?
      TMeta GetEvent() const noexcept {
         return StackRef<TMeta, 1>();
      }

      /// Set event state
      void SetEventState(EventState state) noexcept {
         StackRef<EventState, 2>() = state;
      }

      /// What is this event's state?
      EventState GetEventState() const noexcept {
         return StackRef<EventState, 2>();
      }

      /// What is this a recipe for?
      TimePoint GetTimestamp() const noexcept {
         return StackRef<TimePoint, 3>();
      }

      /// Get the payload of the event
      Many GetPayload() const noexcept {
         return Many {Langulus::Absorb, *this};
      }

      /// Construction that either absorbs the provided containers, or
      /// emplaces all A in the container
      template<Annies::Disambiguate A1, class...AN>
      requires (not CT::Tag<Deint<A1>> or sizeof...(AN) != 0)
      constexpr Event(A1&& a1, AN&&...an) {
         if constexpr (sizeof...(AN) == 0) {
            if constexpr (CT::DeepDense<Deint<A1>> or CT::Event<A1>) {
               LglsAssumeUser(Same<Deint<A1>, Event>,
                  "Ambiguous use of construction "
                  "- you should use tag-dispatch with first argument either Absorb "
                  "(if you want to overwrite the container itself) or Piecewise "
                  "(if you want to overwrite the first item) in order to clearly "
                  "state your intent. Absorb will be used by default!"
               );
               this->Absorb(LglsFwd(a1));
            }
            else this->EmplaceConstruct(LglsFwd(a1));
         }
         else {
            this->ConstructDefault();
            this->Insert(LglsFwd(a1), LglsFwd(an)...);
         }
      }

      /// Construction that absorbs the provided containers
      template<class A1, class...AN>
      constexpr Event(Annies::Inner::Absorb, A1&& a1, AN&&...an) {
         if constexpr (sizeof...(AN) == 0)
            this->Absorb(LglsFwd(a1));
         else {
            this->ConstructDefault();
            this->Concat(LglsFwd(a1), LglsFwd(an)...);
         }
      }

      /// Construction that emplaces all arguments inside
      template<class A1, class...AN>
      constexpr Event(Annies::Inner::Piecewise, A1&& a1, AN&&...an) {
         if constexpr (sizeof...(AN) == 0)
            this->EmplaceConstruct(LglsFwd(a1));
         else {
            this->ConstructDefault();
            this->Insert(LglsFwd(a1), LglsFwd(an)...);
         }
      }

      /// Assignment
      constexpr Event& operator = (Event const& other) {
         return this->AssignAbsorb(Refer(other));
      }
      constexpr Event& operator = (Event&& other) noexcept {
         return this->AssignAbsorb(Move(other));
      }

      template<class A>
      constexpr Event& operator = (A&& argument) {
         if constexpr (CT::DeepDense<Deint<A>> or CT::Event<A>) {
            LglsAssumeUser(CT::Event<A>,
               "Ambiguous use of assignment "
               "- you should use either AssignAbsorb (if you want to overwrite "
               "the container itself) or Assign (if you want to overwrite the "
               "first item) in order to clearly state your intent. "
               "AssignAbsorb will be used by default!"
            );
            return this->AssignAbsorb(LglsFwd(argument));
         }
         else return this->Assign(LglsFwd(argument));
      }

      using Comparison<>::operator <=>;
      //using Comparison<>::operator ==;

      LANGULUS_API(THINGS) bool operator == (Event const& other) const noexcept;

      template<CT::Event C> requires (not Same<C, Event>)
      constexpr bool operator == (C const& other) const noexcept {
         return this->CompareEqual(other);
      }


   private:
      /// Set timestamp at which the event was generated
      void SetTimestamp(TimePoint t) noexcept {
         StackRef<TimePoint, 3>() = t;
      }
   };

}

/// MARK: Morphisms
namespace Langulus::CTTI
{
   /// Rule for serializing events to Text.
   //TODO events use real timestamps, but they should be produced by a flow, and use
   //TODO the flow's time units and relative timestamps. this will make flows much
   //TODO more deterministic when serialized as well. or maybe not - maybe just serialize events as recipes,
   //TODO so they are recreated at their own time, etc. etc,. lots to discuss here
   template<class E> requires Exact<Decay<E>, Langulus::Event>
   struct SerializationRule<Annies::Text, E> {
      using S = Serializer<Annies::Text>;
      using Context = typename S::Context;

      static void Serialize(ConstAll<E&> may_be_sparse, Annies::Text& out, Context*) {
         auto& event = DenseCast(may_be_sparse);

         out += event.GetEvent();
         out += Serial::OpenScope.Token;

         const bool state_depicted = static_cast<bool>(event.GetEventState());
         if (state_depicted)
            out += event.GetEventState();

         if (event.GetPayload()) {
            if (state_depicted)
               out += Serial::And.Token;
            out += event.GetPayload();//TODO this was wrapped in Tag::Data before
         }

         out += Serial::CloseScope.Token;
      }
   };
}

/// Convert EventState -> Text
LANGULUS_MORPHISM_CUSTOM(EventState,
   { return Annies::Text::Named(from); },
   Annies::Text
);

/// Convert Event -> Text
/*LANGULUS_MORPHISM_CUSTOM(Langulus::Event, {
   Annies::Text text;
   Langulus::Serialize(from, text);
   return text;
}, Annies::Text);*/
