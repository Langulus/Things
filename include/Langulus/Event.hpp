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
#include <Langulus/Many.hpp>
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

      using CTTI_Values = Values<Enum::Point, Enum::Begin, Enum::End>;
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
      Com::Stack<DMeta, 1>,         // Add the event type               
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
      static Event From(DMeta event, EventState state, auto&&...arguments) {
         Event result {LglsFwd(arguments)...};
         result.SetEvent(event);
         result.SetEventState(state);
         return Abandon(result);
      }
   
      static Event Like(Event const& event, auto&&...arguments) {
         Event result {LglsFwd(arguments)...};
         result.SetEvent(event.GetType());
         return Abandon(result);
      }

      /// Set what this event is                                              
      void SetEvent(DMeta event) noexcept {
         StackRef<DMeta, 1>() = event;
      }

      /// What is happening in that event?                                    
      DMeta GetEvent() const noexcept {
         return StackRef<DMeta, 1>();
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

   /// MARK: Macros                                                           
   /// Define an event specialization in ::Langulus::Events namespace         
   ///   @param EVENT name of the event type                                  
   ///   @param INFOSTRING info string for the event                          
   #define LANGULUS_DECLARE_EVENT(EVENT, INFOSTRING) \
      namespace Langulus::Events { \
         struct EVENT : Event { \
            using CTTI_ReflectAs    = Event; \
            using CTTI_Info         = Yes<INFOSTRING>; \
            using CTTI_Bases        = Event; \
            using CTTI_DefineEvent  = Yes<#EVENT>; \
            EVENT() { SetEvent(MetaDataOf<EVENT>()); } \
            LANGULUS_API(THINGS) EVENT(Describe&&); \
            EVENT(EventState state, auto&&...a) : Event {LglsFwd(a)...} { \
               SetEvent(MetaDataOf<EVENT>()); \
               SetEventState(state); \
            } \
         }; \
      }

   #define LANGULUS_DEFINE_EVENT(EVENT) \
      namespace Langulus::Events { \
         EVENT::EVENT(Describe&& descriptor) { \
            SetEvent(MetaDataOf<EVENT>()); \
            descriptor->ExtractData(StackRef<EventState, 2>()); \
            descriptor->ExtractTag<Tags::Data>(*this); \
         } \
      }

   /// Define an event specialization in ::Langulus::Keys namespace           
   ///   @param EVENT name of the key type                                    
   ///   @param INFOSTRING info string for the key                            
   #define LANGULUS_DECLARE_KEY(EVENT, INFOSTRING) \
      namespace Langulus::Keys { \
         struct EVENT : Event { \
            using CTTI_ReflectAs    = Event; \
            using CTTI_Info         = Yes<INFOSTRING>; \
            using CTTI_Bases        = Event; \
            using CTTI_DefineEvent  = Yes<#EVENT>; \
            EVENT() { SetEvent(MetaDataOf<EVENT>()); } \
            LANGULUS_API(THINGS) EVENT(Describe&&); \
            EVENT(EventState state, auto&&...a) : Event {LglsFwd(a)...} { \
               SetEvent(MetaDataOf<EVENT>()); \
               SetEventState(state); \
            } \
         }; \
      }

   #define LANGULUS_DEFINE_KEY(EVENT) \
      namespace Langulus::Keys { \
         EVENT::EVENT(Describe&& descriptor) { \
            SetEvent(MetaDataOf<EVENT>()); \
            descriptor->ExtractData(StackRef<EventState, 2>()); \
            descriptor->ExtractTag<Tags::Data>(*this); \
         } \
      }
}

/// MARK: Events                                                              
LANGULUS_DECLARE_EVENT(WindowClose,
   "An event that occurs when native window closes")
LANGULUS_DECLARE_EVENT(WindowFileDrop,
   "An event that occurs when a file is dropped on a native window")
LANGULUS_DECLARE_EVENT(WindowMouseHoverIn,
   "An event that occurs when mouse hovers in a native window")
LANGULUS_DECLARE_EVENT(WindowMouseHoverOut,
   "An event that occurs when mouse hovers out of a native window")
LANGULUS_DECLARE_EVENT(WindowResolutionChange,
   "An event that occurs when native system resolution changes")
LANGULUS_DECLARE_EVENT(WindowMinimize,
   "An event that occurs when native window is minimized")
LANGULUS_DECLARE_EVENT(WindowMaximize,
   "An event that occurs when native window is maximized")
LANGULUS_DECLARE_EVENT(WindowFocus,
   "An event that occurs when native window gains focus")
LANGULUS_DECLARE_EVENT(WindowUnfocus,
   "An event that occurs when native window loses focus")
LANGULUS_DECLARE_EVENT(WindowResize,
   "An event that occurs when native window is resized")
LANGULUS_DECLARE_EVENT(WindowMove,
   "An event that occurs when native window is moved")
LANGULUS_DECLARE_EVENT(WindowText,
   "An event that occurs when a text input is queried for a window")

LANGULUS_DECLARE_EVENT(MouseMove,
   "An event that occurs when mouse moves in any direction inside the window")
LANGULUS_DECLARE_EVENT(MouseScroll,
   "An event that occurs when mouse scrolls in any direction inside the window")

/// MARK: Keys                                                                
LANGULUS_DECLARE_KEY(Space,
   "The event of pressing/releasing the space bar")
LANGULUS_DECLARE_KEY(Apostrophe,
   "The event of pressing/releasing the ' (apostrophe) key")
LANGULUS_DECLARE_KEY(Comma,
   "The event of pressing/releasing the , (comma) key")
LANGULUS_DECLARE_KEY(Minus,
   "The event of pressing/releasing the - (minus) key")
LANGULUS_DECLARE_KEY(Period,
   "The event of pressing/releasing the . (period) key")
LANGULUS_DECLARE_KEY(Slash,
   "The event of pressing/releasing the / (forward slash) key")
LANGULUS_DECLARE_KEY(Hack,
   "The event of pressing/releasing the \\ (backward slash) key")
LANGULUS_DECLARE_KEY(Semicolon,
   "The event of pressing/releasing the ; (semicolon) key")
LANGULUS_DECLARE_KEY(LeftBracket,
   "The event of pressing/releasing the [ (left bracket) key")
LANGULUS_DECLARE_KEY(RightBracket,
   "The event of pressing/releasing the ] (right bracket) key")
LANGULUS_DECLARE_KEY(Tilde,
   "The event of pressing/releasing the ~ (tilde) key")

LANGULUS_DECLARE_KEY(Main0,
   "The event of pressing/releasing the main keyboard 0 (zero) key")
LANGULUS_DECLARE_KEY(Main1,
   "The event of pressing/releasing the main keyboard 1 (one) key")
LANGULUS_DECLARE_KEY(Main2,
   "The event of pressing/releasing the main keyboard 2 (two) key")
LANGULUS_DECLARE_KEY(Main3,
   "The event of pressing/releasing the main keyboard 3 (three) key")
LANGULUS_DECLARE_KEY(Main4,
   "The event of pressing/releasing the main keyboard 4 (four) key")
LANGULUS_DECLARE_KEY(Main5,
   "The event of pressing/releasing the main keyboard 5 (five) key")
LANGULUS_DECLARE_KEY(Main6,
   "The event of pressing/releasing the main keyboard 6 (six) key")
LANGULUS_DECLARE_KEY(Main7,
   "The event of pressing/releasing the main keyboard 7 (seven) key")
LANGULUS_DECLARE_KEY(Main8,
   "The event of pressing/releasing the main keyboard 8 (eight) key")
LANGULUS_DECLARE_KEY(Main9,
   "The event of pressing/releasing the main keyboard 9 (nine) key")

LANGULUS_DECLARE_KEY(A,
   "The event of pressing/releasing the A key")
LANGULUS_DECLARE_KEY(B,
   "The event of pressing/releasing the B key")
LANGULUS_DECLARE_KEY(C,
   "The event of pressing/releasing the C key")
LANGULUS_DECLARE_KEY(D,
   "The event of pressing/releasing the D key")
LANGULUS_DECLARE_KEY(E,
   "The event of pressing/releasing the E key")
LANGULUS_DECLARE_KEY(F,
   "The event of pressing/releasing the F key")
LANGULUS_DECLARE_KEY(G,
   "The event of pressing/releasing the G key")
LANGULUS_DECLARE_KEY(H,
   "The event of pressing/releasing the H key")
LANGULUS_DECLARE_KEY(I,
   "The event of pressing/releasing the I key")
LANGULUS_DECLARE_KEY(J,
   "The event of pressing/releasing the J key")
LANGULUS_DECLARE_KEY(K,
   "The event of pressing/releasing the K key")
LANGULUS_DECLARE_KEY(L,
   "The event of pressing/releasing the L key")
LANGULUS_DECLARE_KEY(M,
   "The event of pressing/releasing the M key")
LANGULUS_DECLARE_KEY(N,
   "The event of pressing/releasing the N key")
LANGULUS_DECLARE_KEY(O,
   "The event of pressing/releasing the O key")
LANGULUS_DECLARE_KEY(P,
   "The event of pressing/releasing the P key")
LANGULUS_DECLARE_KEY(Q,
   "The event of pressing/releasing the Q key")
LANGULUS_DECLARE_KEY(R,
   "The event of pressing/releasing the R key")
LANGULUS_DECLARE_KEY(S,
   "The event of pressing/releasing the S key")
LANGULUS_DECLARE_KEY(T,
   "The event of pressing/releasing the T key")
LANGULUS_DECLARE_KEY(U,
   "The event of pressing/releasing the U key")
LANGULUS_DECLARE_KEY(V,
   "The event of pressing/releasing the V key")
LANGULUS_DECLARE_KEY(W,
   "The event of pressing/releasing the W key")
LANGULUS_DECLARE_KEY(X,
   "The event of pressing/releasing the X key")
LANGULUS_DECLARE_KEY(Y,
   "The event of pressing/releasing the Y key")
LANGULUS_DECLARE_KEY(Z,
   "The event of pressing/releasing the Z key")

LANGULUS_DECLARE_KEY(Escape,
   "The event of pressing/releasing the escape key")
LANGULUS_DECLARE_KEY(Enter,
   "The event of pressing/releasing the enter (return) key")
LANGULUS_DECLARE_KEY(Tab,
   "The event of pressing/releasing the tab key")
LANGULUS_DECLARE_KEY(Back,
   "The event of pressing/releasing the backspace key")
LANGULUS_DECLARE_KEY(Insert,
   "The event of pressing/releasing the insert key")
LANGULUS_DECLARE_KEY(Delete,
   "The event of pressing/releasing the delete key")
LANGULUS_DECLARE_KEY(PageUp,
   "The event of pressing/releasing the page-up key")
LANGULUS_DECLARE_KEY(PageDown,
   "The event of pressing/releasing the page-down key")
LANGULUS_DECLARE_KEY(Home,
   "The event of pressing/releasing the home key")
LANGULUS_DECLARE_KEY(End,
   "The event of pressing/releasing the end key")

LANGULUS_DECLARE_KEY(Left,
   "The event of pressing/releasing the left arrow key")
LANGULUS_DECLARE_KEY(Right,
   "The event of pressing/releasing the right arrow key")
LANGULUS_DECLARE_KEY(Up,
   "The event of pressing/releasing the up arrow key")
LANGULUS_DECLARE_KEY(Down,
   "The event of pressing/releasing the down arrow key")

LANGULUS_DECLARE_KEY(CapsLock,
   "The event of pressing/releasing the caps-lock key")
LANGULUS_DECLARE_KEY(ScrollLock,
   "The event of pressing/releasing the scroll-lock key")
LANGULUS_DECLARE_KEY(NumLock,
   "The event of pressing/releasing the num-lock key")
LANGULUS_DECLARE_KEY(Print,
   "The event of pressing/releasing the print key")
LANGULUS_DECLARE_KEY(Pause,
   "The event of pressing/releasing the pause key")

LANGULUS_DECLARE_KEY(F1,
   "The event of pressing/releasing the F1 (function 1) key")
LANGULUS_DECLARE_KEY(F2,
   "The event of pressing/releasing the F2 (function 2) key")
LANGULUS_DECLARE_KEY(F3,
   "The event of pressing/releasing the F3 (function 3) key")
LANGULUS_DECLARE_KEY(F4,
   "The event of pressing/releasing the F4 (function 4) key")
LANGULUS_DECLARE_KEY(F5,
   "The event of pressing/releasing the F5 (function 5) key")
LANGULUS_DECLARE_KEY(F6,
   "The event of pressing/releasing the F6 (function 6) key")
LANGULUS_DECLARE_KEY(F7,
   "The event of pressing/releasing the F7 (function 7) key")
LANGULUS_DECLARE_KEY(F8,
   "The event of pressing/releasing the F8 (function 8) key")
LANGULUS_DECLARE_KEY(F9,
   "The event of pressing/releasing the F9 (function 9) key")
LANGULUS_DECLARE_KEY(F10,
   "The event of pressing/releasing the F10 (function 10) key")
LANGULUS_DECLARE_KEY(F11,
   "The event of pressing/releasing the F11 (function 11) key")
LANGULUS_DECLARE_KEY(F12,
   "The event of pressing/releasing the F12 (function 12) key")
LANGULUS_DECLARE_KEY(F13,
   "The event of pressing/releasing the F13 (function 13) key")
LANGULUS_DECLARE_KEY(F14,
   "The event of pressing/releasing the F14 (function 14) key")
LANGULUS_DECLARE_KEY(F15,
   "The event of pressing/releasing the F15 (function 15) key")
LANGULUS_DECLARE_KEY(F16,
   "The event of pressing/releasing the F16 (function 16) key")
LANGULUS_DECLARE_KEY(F17,
   "The event of pressing/releasing the F17 (function 17) key")
LANGULUS_DECLARE_KEY(F18,
   "The event of pressing/releasing the F18 (function 18) key")
LANGULUS_DECLARE_KEY(F19,
   "The event of pressing/releasing the F19 (function 19) key")
LANGULUS_DECLARE_KEY(F20,
   "The event of pressing/releasing the F20 (function 20) key")
LANGULUS_DECLARE_KEY(F21,
   "The event of pressing/releasing the F21 (function 21) key")
LANGULUS_DECLARE_KEY(F22,
   "The event of pressing/releasing the F22 (function 22) key")
LANGULUS_DECLARE_KEY(F23,
   "The event of pressing/releasing the F23 (function 23) key")
LANGULUS_DECLARE_KEY(F24,
   "The event of pressing/releasing the F24 (function 24) key")

LANGULUS_DECLARE_KEY(Numpad0,
   "The event of pressing/releasing the numpad 0 key")
LANGULUS_DECLARE_KEY(Numpad1,
   "The event of pressing/releasing the numpad 1 key")
LANGULUS_DECLARE_KEY(Numpad2,
   "The event of pressing/releasing the numpad 2 key")
LANGULUS_DECLARE_KEY(Numpad3,
   "The event of pressing/releasing the numpad 3 key")
LANGULUS_DECLARE_KEY(Numpad4,
   "The event of pressing/releasing the numpad 4 key")
LANGULUS_DECLARE_KEY(Numpad5,
   "The event of pressing/releasing the numpad 5 key")
LANGULUS_DECLARE_KEY(Numpad6,
   "The event of pressing/releasing the numpad 6 key")
LANGULUS_DECLARE_KEY(Numpad7,
   "The event of pressing/releasing the numpad 7 key")
LANGULUS_DECLARE_KEY(Numpad8,
   "The event of pressing/releasing the numpad 8 key")
LANGULUS_DECLARE_KEY(Numpad9,
   "The event of pressing/releasing the numpad 9 key")

LANGULUS_DECLARE_KEY(NumpadEqual,
   "The event of pressing/releasing the numpad = (equal) key")
LANGULUS_DECLARE_KEY(NumpadDecimal,
   "The event of pressing/releasing the numpad . (decimal) key")
LANGULUS_DECLARE_KEY(NumpadDivide,
   "The event of pressing/releasing the numpad / (divide) key")
LANGULUS_DECLARE_KEY(NumpadMultiply,
   "The event of pressing/releasing the numpad * (multiply) key")
LANGULUS_DECLARE_KEY(NumpadSubtract,
   "The event of pressing/releasing the numpad - (subtract) key")
LANGULUS_DECLARE_KEY(NumpadAdd,
   "The event of pressing/releasing the numpad + (add) key")
LANGULUS_DECLARE_KEY(NumpadEnter,
   "The event of pressing/releasing the numpad enter key")

LANGULUS_DECLARE_KEY(LeftShift,
   "The event of pressing/releasing the left shift key")
LANGULUS_DECLARE_KEY(RightShift,
   "The event of pressing/releasing the right shift key")

LANGULUS_DECLARE_KEY(LeftControl,
   "The event of pressing/releasing the left control key")
LANGULUS_DECLARE_KEY(RightControl,
   "The event of pressing/releasing the right control key")

LANGULUS_DECLARE_KEY(LeftAlt,
   "The event of pressing/releasing the left alt key")
LANGULUS_DECLARE_KEY(RightAlt,
   "The event of pressing/releasing the right alt key")

LANGULUS_DECLARE_KEY(LeftGUI,
   "The event of pressing/releasing the left GUI key")
LANGULUS_DECLARE_KEY(RightGUI,
   "The event of pressing/releasing the right GUI key")

LANGULUS_DECLARE_KEY(LeftMouse,
   "The event of pressing/releasing the left mouse key")
LANGULUS_DECLARE_KEY(MiddleMouse,
   "The event of pressing/releasing the middle mouse key")
LANGULUS_DECLARE_KEY(RightMouse,
   "The event of pressing/releasing the right mouse key")
LANGULUS_DECLARE_KEY(Mouse4,
   "The event of pressing/releasing the mouse #4 key")
LANGULUS_DECLARE_KEY(Mouse5,
   "The event of pressing/releasing the mouse #5 key")
LANGULUS_DECLARE_KEY(Mouse6,
   "The event of pressing/releasing the mouse #6 key")
LANGULUS_DECLARE_KEY(Mouse7,
   "The event of pressing/releasing the mouse #7 key")
LANGULUS_DECLARE_KEY(Mouse8,
   "The event of pressing/releasing the mouse #8 key")

LANGULUS_DECLARE_KEY(Joystick1,
   "The event of pressing/releasing the joystick #1 key")
LANGULUS_DECLARE_KEY(Joystick2,
   "The event of pressing/releasing the joystick #2 key")
LANGULUS_DECLARE_KEY(Joystick3,
   "The event of pressing/releasing the joystick #3 key")
LANGULUS_DECLARE_KEY(Joystick4,
   "The event of pressing/releasing the joystick #4 key")
LANGULUS_DECLARE_KEY(Joystick5,
   "The event of pressing/releasing the joystick #5 key")
LANGULUS_DECLARE_KEY(Joystick6,
   "The event of pressing/releasing the joystick #6 key")
LANGULUS_DECLARE_KEY(Joystick7,
   "The event of pressing/releasing the joystick #7 key")
LANGULUS_DECLARE_KEY(Joystick8,
   "The event of pressing/releasing the joystick #8 key")
LANGULUS_DECLARE_KEY(Joystick9,
   "The event of pressing/releasing the joystick #9 key")
LANGULUS_DECLARE_KEY(Joystick10,
   "The event of pressing/releasing the joystick #10 key")
LANGULUS_DECLARE_KEY(Joystick11,
   "The event of pressing/releasing the joystick #11 key")
LANGULUS_DECLARE_KEY(Joystick12,
   "The event of pressing/releasing the joystick #12 key")
LANGULUS_DECLARE_KEY(Joystick13,
   "The event of pressing/releasing the joystick #13 key")
LANGULUS_DECLARE_KEY(Joystick14,
   "The event of pressing/releasing the joystick #14 key")
LANGULUS_DECLARE_KEY(Joystick15,
   "The event of pressing/releasing the joystick #15 key")
LANGULUS_DECLARE_KEY(Joystick16,
   "The event of pressing/releasing the joystick #16 key")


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
