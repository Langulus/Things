///                                                                           
/// Langulus::Things                                                          
/// Copyright (c) 2013 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include <Langulus/EventCore.hpp>

namespace Langulus
{
   /// MARK: Macros                                                           
   /// Define an event specialization in ::Langulus::Events namespace         
   ///   @param EVENT name of the event type                                  
   ///   @param INFOSTRING info string for the event                          
   #define LANGULUS_DECLARE_EVENT(EVENT, INFOSTRING) \
      namespace Langulus::Events { \
         struct EVENT : Annies::TTag<EVENT> { \
            using CTTI_Info = Yes<INFOSTRING>; \
            using CTTI_DefineTag = NamedTag<"Events::" #EVENT>; \
            EVENT() = default; \
            EVENT(EventState state, auto&&...a) \
               : Annies::TTag<EVENT> {state} { \
               if constexpr (sizeof...(a)) static_cast<Annies::TTag<EVENT>&>(*this).Insert(LglsFwd(a)...); \
            } \
         }; \
      }

   #define LANGULUS_DEFINE_EVENT(EVENT)

   /// Define an event specialization in ::Langulus::Keys namespace           
   ///   @param EVENT name of the key type                                    
   ///   @param INFOSTRING info string for the key                            
   #define LANGULUS_DECLARE_KEY(EVENT, INFOSTRING) \
      namespace Langulus::Keys { \
         struct EVENT : Annies::TTag<EVENT> { \
            using CTTI_Info = Yes<INFOSTRING>; \
            using CTTI_DefineTag = NamedTag<"Keys::" #EVENT>; \
            EVENT() = default; \
            EVENT(EventState state, auto&&...a) \
               : Annies::TTag<EVENT> {state} { \
               if constexpr (sizeof...(a)) static_cast<Annies::TTag<EVENT>&>(*this).Insert(LglsFwd(a)...); \
            } \
         }; \
      }

   #define LANGULUS_DEFINE_KEY(EVENT)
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
