///
/// LOCAL (not upstream) - bridge from member-function verbs to CTTI::Ability
///
/// On wip, abilities are only gathered from CTTI::Ability<T, N> specializations
/// (see CT/Able.hpp). The `using CTTI_Ability = ...` + member `Verb(Verb&)`
/// convention, which all modules still use, is no longer reflected, so e.g.
/// GLFW::Platform reports "No ability to create". These conceptual abilities
/// forward a verb to a member function of the same name, when present.
/// Include this before the module's types are reflected (Export.hpp).
///
#pragma once
#include <Langulus/Verbs/Create.hpp>
#include <Langulus/Verbs/Do.hpp>
#include <Langulus/Verbs/Compare.hpp>
#include <Langulus/Verbs/Equal.hpp>
#include <Langulus/Verbs/Associate.hpp>
#include <Langulus/Verbs/Interpret.hpp>
#include <Langulus/Verbs/Select.hpp>
#include <Langulus/Verbs/Move.hpp>
#include <Langulus/Verbs/Emit.hpp>

#define LOCAL_LANGULUS_MEMBER_ABILITY_CONCEPT(VERB) \
   namespace Langulus::CTTI::LocalBridge { \
      template<class T> \
      concept HasMember##VERB = requires (T& t, ::Langulus::Annies::Verb& v) { \
         { t.VERB(v) } -> ::std::same_as<void>; \
      }; \
   }

#define LOCAL_LANGULUS_MEMBER_ABILITY_BODY(VERB) \
      using Can = ::Langulus::Verbs::VERB; \
      static bool Default(OF& self, ::Langulus::Verbs::VERB& verb) { \
         auto& v = reinterpret_cast<::Langulus::Annies::Verb&>(verb); \
         self.VERB(v); \
         return v.IsDone(); \
      }

LOCAL_LANGULUS_MEMBER_ABILITY_CONCEPT(Create)
LOCAL_LANGULUS_MEMBER_ABILITY_CONCEPT(Do)
LOCAL_LANGULUS_MEMBER_ABILITY_CONCEPT(Compare)
LOCAL_LANGULUS_MEMBER_ABILITY_CONCEPT(Equal)
LOCAL_LANGULUS_MEMBER_ABILITY_CONCEPT(Associate)
LOCAL_LANGULUS_MEMBER_ABILITY_CONCEPT(Interpret)
LOCAL_LANGULUS_MEMBER_ABILITY_CONCEPT(Select)
LOCAL_LANGULUS_MEMBER_ABILITY_CONCEPT(Move)
LOCAL_LANGULUS_MEMBER_ABILITY_CONCEPT(Emit)

// Each specialization must be on its own line: the ability index is derived
// from the source location (HERE()) inside LglsImplementAbilitiesForConcept.
namespace Langulus::CTTI
{
   LglsImplementAbilitiesForConcept(LocalBridge::HasMemberCreate, OF) {
      LOCAL_LANGULUS_MEMBER_ABILITY_BODY(Create)
   };

   LglsImplementAbilitiesForConcept(LocalBridge::HasMemberDo, OF) {
      LOCAL_LANGULUS_MEMBER_ABILITY_BODY(Do)
   };

   LglsImplementAbilitiesForConcept(LocalBridge::HasMemberCompare, OF) {
      LOCAL_LANGULUS_MEMBER_ABILITY_BODY(Compare)
   };

   LglsImplementAbilitiesForConcept(LocalBridge::HasMemberEqual, OF) {
      LOCAL_LANGULUS_MEMBER_ABILITY_BODY(Equal)
   };

   LglsImplementAbilitiesForConcept(LocalBridge::HasMemberAssociate, OF) {
      LOCAL_LANGULUS_MEMBER_ABILITY_BODY(Associate)
   };

   LglsImplementAbilitiesForConcept(LocalBridge::HasMemberInterpret, OF) {
      LOCAL_LANGULUS_MEMBER_ABILITY_BODY(Interpret)
   };

   LglsImplementAbilitiesForConcept(LocalBridge::HasMemberSelect, OF) {
      LOCAL_LANGULUS_MEMBER_ABILITY_BODY(Select)
   };

   LglsImplementAbilitiesForConcept(LocalBridge::HasMemberMove, OF) {
      LOCAL_LANGULUS_MEMBER_ABILITY_BODY(Move)
   };

   LglsImplementAbilitiesForConcept(LocalBridge::HasMemberEmit, OF) {
      LOCAL_LANGULUS_MEMBER_ABILITY_BODY(Emit)
   };
}
