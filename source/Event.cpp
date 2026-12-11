///                                                                           
/// Langulus::Things                                                          
/// Copyright (c) 2013 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include <Langulus/SerializeText.hpp>
#include <Langulus/Flow/Export.hpp>
#include <Langulus/Annies/Functional/Compare.hpp>
#include <Langulus/Annies/Functional/Describe.hpp>
#include <Langulus/Annies/Functional/Deepen.hpp>
#include <Langulus/Annies/Functional/Insert.hpp>
#include <Langulus/Annies/Functional/Assign.hpp>
#include <Langulus/Annies/Functional/ForEach.hpp>
#include <Langulus/Annies/Components/Stack.hpp>
#include <Langulus/Event.hpp>


namespace Langulus
{
   /// Descriptor-construction                                                
   Event::Event(Describe&& describe) : Event {} {
      const auto tags = describe->GetData<TMeta>();
      LglsAssert(tags and tags->GetCount(), "Invalid event");
      SetEvent((*tags)[0].As<TMeta>());
      describe->ExtractData(StackRef<EventState, 2>());
      describe->ExtractTag<Tags::Data>(*this);
      SetTimestamp(SteadyClock::Now());
   }

   Event::Event(Tag const& tag) : Event {} {
      SetEvent(tag.GetTag());
      tag.GetData().ForEachDeep([&](Many const& group) {
         if (group.Is<EventState>())
            group.ExtractData(StackRef<EventState, 2>());
         else if (group.Is<Tag>() and group.As<Tag>().GetTag() == MetaTagOf<Tags::Data>())
            Concat(group.As<Tag>().GetData());
         else
            Concat(group);
      });
   }

   bool Event::operator == (Event const& other) const noexcept {
      return this->CompareEqual(other);
   }

   /// Log an event                                                           
   /*Event::operator Text() const {
      if (mState) {
         if (mPayload)
            return Text::Text::Format("{}({}, {})", mType, mState, Tags::Data {mPayload});
         else
            return Text::Text::Format("{}({})", mType, mState);
      }
      else {
         if (mPayload)
            return Text::Text::Format("{}({})", mType, Tags::Data {mPayload});
         else
            return Text::Text::Format("{}()", mType);
      }
   }*/

   /// Register all commonly used event types                                 
   void RegisterEvents() {
      (void) MetaDataOf<Event>();
      (void) MetaDataOf<EventState>();

      (void) MetaTagOf<Events::WindowClose>();
      (void) MetaTagOf<Events::WindowFileDrop>();
      (void) MetaTagOf<Events::WindowMouseHoverIn>();
      (void) MetaTagOf<Events::WindowMouseHoverOut>();
      (void) MetaTagOf<Events::WindowResolutionChange>();
      (void) MetaTagOf<Events::WindowMinimize>();
      (void) MetaTagOf<Events::WindowMaximize>();
      (void) MetaTagOf<Events::WindowFocus>();
      (void) MetaTagOf<Events::WindowUnfocus>();
      (void) MetaTagOf<Events::WindowResize>();
      (void) MetaTagOf<Events::WindowMove>();
      (void) MetaTagOf<Events::WindowText>();

      (void) MetaTagOf<Events::MouseMove>();
      (void) MetaTagOf<Events::MouseScroll>();

      (void) MetaTagOf<Keys::Space>();
      (void) MetaTagOf<Keys::Apostrophe>();
      (void) MetaTagOf<Keys::Comma>();
      (void) MetaTagOf<Keys::Minus>();
      (void) MetaTagOf<Keys::Period>();
      (void) MetaTagOf<Keys::Slash>();
      (void) MetaTagOf<Keys::Hack>();
      (void) MetaTagOf<Keys::Semicolon>();
      (void) MetaTagOf<Keys::LeftBracket>();
      (void) MetaTagOf<Keys::RightBracket>();
      (void) MetaTagOf<Keys::Tilde>();

      (void) MetaTagOf<Keys::Main0>();
      (void) MetaTagOf<Keys::Main1>();
      (void) MetaTagOf<Keys::Main2>();
      (void) MetaTagOf<Keys::Main3>();
      (void) MetaTagOf<Keys::Main4>();
      (void) MetaTagOf<Keys::Main5>();
      (void) MetaTagOf<Keys::Main6>();
      (void) MetaTagOf<Keys::Main7>();
      (void) MetaTagOf<Keys::Main8>();
      (void) MetaTagOf<Keys::Main9>();

      (void) MetaTagOf<Keys::A>();
      (void) MetaTagOf<Keys::B>();
      (void) MetaTagOf<Keys::C>();
      (void) MetaTagOf<Keys::D>();
      (void) MetaTagOf<Keys::E>();
      (void) MetaTagOf<Keys::F>();
      (void) MetaTagOf<Keys::G>();
      (void) MetaTagOf<Keys::H>();
      (void) MetaTagOf<Keys::I>();
      (void) MetaTagOf<Keys::J>();
      (void) MetaTagOf<Keys::K>();
      (void) MetaTagOf<Keys::L>();
      (void) MetaTagOf<Keys::M>();
      (void) MetaTagOf<Keys::N>();
      (void) MetaTagOf<Keys::O>();
      (void) MetaTagOf<Keys::P>();
      (void) MetaTagOf<Keys::Q>();
      (void) MetaTagOf<Keys::R>();
      (void) MetaTagOf<Keys::S>();
      (void) MetaTagOf<Keys::T>();
      (void) MetaTagOf<Keys::U>();
      (void) MetaTagOf<Keys::V>();
      (void) MetaTagOf<Keys::W>();
      (void) MetaTagOf<Keys::X>();
      (void) MetaTagOf<Keys::Y>();
      (void) MetaTagOf<Keys::Z>();

      (void) MetaTagOf<Keys::Escape>();
      (void) MetaTagOf<Keys::Enter>();
      (void) MetaTagOf<Keys::Tab>();
      (void) MetaTagOf<Keys::Back>();
      (void) MetaTagOf<Keys::Insert>();
      (void) MetaTagOf<Keys::Delete>();
      (void) MetaTagOf<Keys::PageUp>();
      (void) MetaTagOf<Keys::PageDown>();
      (void) MetaTagOf<Keys::Home>();
      (void) MetaTagOf<Keys::End>();

      (void) MetaTagOf<Keys::Left>();
      (void) MetaTagOf<Keys::Right>();
      (void) MetaTagOf<Keys::Up>();
      (void) MetaTagOf<Keys::Down>();

      (void) MetaTagOf<Keys::CapsLock>();
      (void) MetaTagOf<Keys::ScrollLock>();
      (void) MetaTagOf<Keys::NumLock>();
      (void) MetaTagOf<Keys::Print>();
      (void) MetaTagOf<Keys::Pause>();
             
      (void) MetaTagOf<Keys::F1>();
      (void) MetaTagOf<Keys::F2>();
      (void) MetaTagOf<Keys::F3>();
      (void) MetaTagOf<Keys::F4>();
      (void) MetaTagOf<Keys::F5>();
      (void) MetaTagOf<Keys::F6>();
      (void) MetaTagOf<Keys::F7>();
      (void) MetaTagOf<Keys::F8>();
      (void) MetaTagOf<Keys::F9>();
      (void) MetaTagOf<Keys::F10>();
      (void) MetaTagOf<Keys::F11>();
      (void) MetaTagOf<Keys::F12>();
      (void) MetaTagOf<Keys::F13>();
      (void) MetaTagOf<Keys::F14>();
      (void) MetaTagOf<Keys::F15>();
      (void) MetaTagOf<Keys::F16>();
      (void) MetaTagOf<Keys::F17>();
      (void) MetaTagOf<Keys::F18>();
      (void) MetaTagOf<Keys::F19>();
      (void) MetaTagOf<Keys::F20>();
      (void) MetaTagOf<Keys::F21>();
      (void) MetaTagOf<Keys::F22>();
      (void) MetaTagOf<Keys::F23>();
      (void) MetaTagOf<Keys::F24>();

      (void) MetaTagOf<Keys::Numpad0>();
      (void) MetaTagOf<Keys::Numpad1>();
      (void) MetaTagOf<Keys::Numpad2>();
      (void) MetaTagOf<Keys::Numpad3>();
      (void) MetaTagOf<Keys::Numpad4>();
      (void) MetaTagOf<Keys::Numpad5>();
      (void) MetaTagOf<Keys::Numpad6>();
      (void) MetaTagOf<Keys::Numpad7>();
      (void) MetaTagOf<Keys::Numpad8>();
      (void) MetaTagOf<Keys::Numpad9>();

      (void) MetaTagOf<Keys::NumpadEqual>();
      (void) MetaTagOf<Keys::NumpadDecimal>();
      (void) MetaTagOf<Keys::NumpadDivide>();
      (void) MetaTagOf<Keys::NumpadMultiply>();
      (void) MetaTagOf<Keys::NumpadSubtract>();
      (void) MetaTagOf<Keys::NumpadAdd>();
      (void) MetaTagOf<Keys::NumpadEnter>();

      (void) MetaTagOf<Keys::LeftShift>();
      (void) MetaTagOf<Keys::RightShift>();

      (void) MetaTagOf<Keys::LeftControl>();
      (void) MetaTagOf<Keys::RightControl>();

      (void) MetaTagOf<Keys::LeftAlt>();
      (void) MetaTagOf<Keys::RightAlt>();

      (void) MetaTagOf<Keys::LeftMouse>();
      (void) MetaTagOf<Keys::MiddleMouse>();
      (void) MetaTagOf<Keys::RightMouse>();
      (void) MetaTagOf<Keys::Mouse4>();
      (void) MetaTagOf<Keys::Mouse5>();
      (void) MetaTagOf<Keys::Mouse6>();
      (void) MetaTagOf<Keys::Mouse7>();
      (void) MetaTagOf<Keys::Mouse8>();

      (void) MetaTagOf<Keys::Joystick1>();
      (void) MetaTagOf<Keys::Joystick2>();
      (void) MetaTagOf<Keys::Joystick3>();
      (void) MetaTagOf<Keys::Joystick4>();
      (void) MetaTagOf<Keys::Joystick5>();
      (void) MetaTagOf<Keys::Joystick6>();
      (void) MetaTagOf<Keys::Joystick7>();
      (void) MetaTagOf<Keys::Joystick8>();
      (void) MetaTagOf<Keys::Joystick9>();
      (void) MetaTagOf<Keys::Joystick10>();
      (void) MetaTagOf<Keys::Joystick11>();
      (void) MetaTagOf<Keys::Joystick12>();
      (void) MetaTagOf<Keys::Joystick13>();
      (void) MetaTagOf<Keys::Joystick14>();
      (void) MetaTagOf<Keys::Joystick15>();
      (void) MetaTagOf<Keys::Joystick16>();
   }
}

/// MARK: Events                                                              
LANGULUS_DEFINE_EVENT(WindowClose)
LANGULUS_DEFINE_EVENT(WindowFileDrop)
LANGULUS_DEFINE_EVENT(WindowMouseHoverIn)
LANGULUS_DEFINE_EVENT(WindowMouseHoverOut)
LANGULUS_DEFINE_EVENT(WindowResolutionChange)
LANGULUS_DEFINE_EVENT(WindowMinimize)
LANGULUS_DEFINE_EVENT(WindowMaximize)
LANGULUS_DEFINE_EVENT(WindowFocus)
LANGULUS_DEFINE_EVENT(WindowUnfocus)
LANGULUS_DEFINE_EVENT(WindowResize)
LANGULUS_DEFINE_EVENT(WindowMove)
LANGULUS_DEFINE_EVENT(WindowText)

LANGULUS_DEFINE_EVENT(MouseMove)
LANGULUS_DEFINE_EVENT(MouseScroll)

/// MARK: Keys                                                                
LANGULUS_DEFINE_KEY(Space)
LANGULUS_DEFINE_KEY(Apostrophe)
LANGULUS_DEFINE_KEY(Comma)
LANGULUS_DEFINE_KEY(Minus)
LANGULUS_DEFINE_KEY(Period)
LANGULUS_DEFINE_KEY(Slash)
LANGULUS_DEFINE_KEY(Hack)
LANGULUS_DEFINE_KEY(Semicolon)
LANGULUS_DEFINE_KEY(LeftBracket)
LANGULUS_DEFINE_KEY(RightBracket)
LANGULUS_DEFINE_KEY(Tilde)

LANGULUS_DEFINE_KEY(Main0)
LANGULUS_DEFINE_KEY(Main1)
LANGULUS_DEFINE_KEY(Main2)
LANGULUS_DEFINE_KEY(Main3)
LANGULUS_DEFINE_KEY(Main4)
LANGULUS_DEFINE_KEY(Main5)
LANGULUS_DEFINE_KEY(Main6)
LANGULUS_DEFINE_KEY(Main7)
LANGULUS_DEFINE_KEY(Main8)
LANGULUS_DEFINE_KEY(Main9)

LANGULUS_DEFINE_KEY(A)
LANGULUS_DEFINE_KEY(B)
LANGULUS_DEFINE_KEY(C)
LANGULUS_DEFINE_KEY(D)
LANGULUS_DEFINE_KEY(E)
LANGULUS_DEFINE_KEY(F)
LANGULUS_DEFINE_KEY(G)
LANGULUS_DEFINE_KEY(H)
LANGULUS_DEFINE_KEY(I)
LANGULUS_DEFINE_KEY(J)
LANGULUS_DEFINE_KEY(K)
LANGULUS_DEFINE_KEY(L)
LANGULUS_DEFINE_KEY(M)
LANGULUS_DEFINE_KEY(N)
LANGULUS_DEFINE_KEY(O)
LANGULUS_DEFINE_KEY(P)
LANGULUS_DEFINE_KEY(Q)
LANGULUS_DEFINE_KEY(R)
LANGULUS_DEFINE_KEY(S)
LANGULUS_DEFINE_KEY(T)
LANGULUS_DEFINE_KEY(U)
LANGULUS_DEFINE_KEY(V)
LANGULUS_DEFINE_KEY(W)
LANGULUS_DEFINE_KEY(X)
LANGULUS_DEFINE_KEY(Y)
LANGULUS_DEFINE_KEY(Z)

LANGULUS_DEFINE_KEY(Escape)
LANGULUS_DEFINE_KEY(Enter)
LANGULUS_DEFINE_KEY(Tab)
LANGULUS_DEFINE_KEY(Back)
LANGULUS_DEFINE_KEY(Insert)
LANGULUS_DEFINE_KEY(Delete)
LANGULUS_DEFINE_KEY(PageUp)
LANGULUS_DEFINE_KEY(PageDown)
LANGULUS_DEFINE_KEY(Home)
LANGULUS_DEFINE_KEY(End)

LANGULUS_DEFINE_KEY(Left)
LANGULUS_DEFINE_KEY(Right)
LANGULUS_DEFINE_KEY(Up)
LANGULUS_DEFINE_KEY(Down)

LANGULUS_DEFINE_KEY(CapsLock)
LANGULUS_DEFINE_KEY(ScrollLock)
LANGULUS_DEFINE_KEY(NumLock)
LANGULUS_DEFINE_KEY(Print)
LANGULUS_DEFINE_KEY(Pause)

LANGULUS_DEFINE_KEY(F1)
LANGULUS_DEFINE_KEY(F2)
LANGULUS_DEFINE_KEY(F3)
LANGULUS_DEFINE_KEY(F4)
LANGULUS_DEFINE_KEY(F5)
LANGULUS_DEFINE_KEY(F6)
LANGULUS_DEFINE_KEY(F7)
LANGULUS_DEFINE_KEY(F8)
LANGULUS_DEFINE_KEY(F9)
LANGULUS_DEFINE_KEY(F10)
LANGULUS_DEFINE_KEY(F11)
LANGULUS_DEFINE_KEY(F12)
LANGULUS_DEFINE_KEY(F13)
LANGULUS_DEFINE_KEY(F14)
LANGULUS_DEFINE_KEY(F15)
LANGULUS_DEFINE_KEY(F16)
LANGULUS_DEFINE_KEY(F17)
LANGULUS_DEFINE_KEY(F18)
LANGULUS_DEFINE_KEY(F19)
LANGULUS_DEFINE_KEY(F20)
LANGULUS_DEFINE_KEY(F21)
LANGULUS_DEFINE_KEY(F22)
LANGULUS_DEFINE_KEY(F23)
LANGULUS_DEFINE_KEY(F24)

LANGULUS_DEFINE_KEY(Numpad0)
LANGULUS_DEFINE_KEY(Numpad1)
LANGULUS_DEFINE_KEY(Numpad2)
LANGULUS_DEFINE_KEY(Numpad3)
LANGULUS_DEFINE_KEY(Numpad4)
LANGULUS_DEFINE_KEY(Numpad5)
LANGULUS_DEFINE_KEY(Numpad6)
LANGULUS_DEFINE_KEY(Numpad7)
LANGULUS_DEFINE_KEY(Numpad8)
LANGULUS_DEFINE_KEY(Numpad9)

LANGULUS_DEFINE_KEY(NumpadEqual)
LANGULUS_DEFINE_KEY(NumpadDecimal)
LANGULUS_DEFINE_KEY(NumpadDivide)
LANGULUS_DEFINE_KEY(NumpadMultiply)
LANGULUS_DEFINE_KEY(NumpadSubtract)
LANGULUS_DEFINE_KEY(NumpadAdd)
LANGULUS_DEFINE_KEY(NumpadEnter)

LANGULUS_DEFINE_KEY(LeftShift)
LANGULUS_DEFINE_KEY(RightShift)

LANGULUS_DEFINE_KEY(LeftControl)
LANGULUS_DEFINE_KEY(RightControl)

LANGULUS_DEFINE_KEY(LeftAlt)
LANGULUS_DEFINE_KEY(RightAlt)

LANGULUS_DEFINE_KEY(LeftGUI)
LANGULUS_DEFINE_KEY(RightGUI)

LANGULUS_DEFINE_KEY(LeftMouse)
LANGULUS_DEFINE_KEY(MiddleMouse)
LANGULUS_DEFINE_KEY(RightMouse)
LANGULUS_DEFINE_KEY(Mouse4)
LANGULUS_DEFINE_KEY(Mouse5)
LANGULUS_DEFINE_KEY(Mouse6)
LANGULUS_DEFINE_KEY(Mouse7)
LANGULUS_DEFINE_KEY(Mouse8)

LANGULUS_DEFINE_KEY(Joystick1)
LANGULUS_DEFINE_KEY(Joystick2)
LANGULUS_DEFINE_KEY(Joystick3)
LANGULUS_DEFINE_KEY(Joystick4)
LANGULUS_DEFINE_KEY(Joystick5)
LANGULUS_DEFINE_KEY(Joystick6)
LANGULUS_DEFINE_KEY(Joystick7)
LANGULUS_DEFINE_KEY(Joystick8)
LANGULUS_DEFINE_KEY(Joystick9)
LANGULUS_DEFINE_KEY(Joystick10)
LANGULUS_DEFINE_KEY(Joystick11)
LANGULUS_DEFINE_KEY(Joystick12)
LANGULUS_DEFINE_KEY(Joystick13)
LANGULUS_DEFINE_KEY(Joystick14)
LANGULUS_DEFINE_KEY(Joystick15)
LANGULUS_DEFINE_KEY(Joystick16)
