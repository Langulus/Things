///                                                                           
/// Langulus::Things                                                          
/// Copyright (c) 2013 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include <Langulus/Thing.hpp>
#include <Langulus/Scene.hpp>
#include <Langulus/Temporal.hpp>
#include <Langulus/Verbs/Conjunct.hpp>
#include <Langulus/Verbs/Interpret.hpp>
#include <Langulus/CppAPI/AI.hpp>
#include <Langulus/CppAPI/Input.hpp>
#include <Langulus/Things/Hierarchy-Gather.inl>
#include <unordered_set>

#define LglsVerboseEnabled 0
#include <Langulus/Logger/ToggleVerbose.hpp>

#define LglsVerboseThing(...) \
   LglsVerbose(Verbose, *this, ": ", __VA_ARGS__)

#define LglsVerboseThingScoped(...) \
   LglsVerboseScoped(Verbose, *this, ": ", __VA_ARGS__)


namespace Langulus::Things
{
   static void EmitScoped(auto& origin, Verb& verb) {
      if (verb.GetMass() < 0)
         return;

      TMany<Event> events;
      const auto args = verb.GetRHS();
      args.ForEachDeep([&](Many const& group) {
         if (group.IsDeep())
            return;

         if (group.Is<Event>() and not group.IsSparse())
            group.ForEach([&](Event const& event) { events << event; });
         else if (group.Is<Tag>() and not group.IsSparse())
            group.ForEach([&](Tag const& tag) { events << Event {tag}; });
         else
            LglsError("Emit expects events or event tags: ", group);
      });
      LglsAssert(events, "Emit requires at least one event");
      for (Event const& event : events)
         LglsAssert(event.GetEvent() and event.GetEventState().mState >= EventState::Point
            and event.GetEventState().mState <= EventState::Hold, "Invalid event for emit");

      std::unordered_set<InputListener*> delivered;
      origin.template GatherParts<InputListener, Seek::HereAndBelow>().ForEach([&](InputListener* listener) {
         if (delivered.insert(listener).second) {
            for (Event const& event : events)
               listener->QueueEmit(event);
         }
      });
      verb.Done();
   }

   void Thing::Emit(Verb& verb) {
      EmitScoped(*this, verb);
   }

   void Part::Emit(Verb& verb) {
      EmitScoped(*this, verb);
   }

   /// Interpret and execute a natural language prompt wherever possible in   
   /// the current context.                                                   
   ///   @param text text to execute                                          
   ///   @return the results of the execution                                 
   Many Thing::Say(Text const& text) {
      if (not text)
         return {};

      // Get minds from the current context                             
      auto minds = GatherParts<Things::Mind, Seek::HereAndAbove>();
      if (not minds) {
         Logger::Error(this, ": No minds - can't interpret prompt: ", text);
         return {};
      }

      // Get a flow for executing the interpreted messages              
      auto flow = GetFlow();
      if (not flow) {
         Logger::Error(this, ": No flow - can't execute prompt: ", text);
         return {};
      }

      // Interpret by each mind and then execute in flow                
      auto converted = Verbs::Interpret(text).In(minds);
      converted.Run();
      return Abandon(converted.GetOutput());
   }
   
   /// Executes a piece of code in the current context                        
   ///   @param code code to execute                                          
   ///   @return the results of the execution, if any                         
   Many Thing::Run(Code const& code) {
      if (not code)
         return {};

      // Parse the code                                                 
      auto parsed = code.Parse();
      if (not parsed)
         return {};

      // Push and execute in the active flow                            
      auto flow = GetFlow();
      if (not flow) {
         Logger::Error(this, ": No flow - can't Run code: ", code);
         return {};
      }

      // LOCAL (not upstream): a single Many argument is an "ambiguous   
      // construction" (asserts) - the parsed flow is the verb's argument
      return flow->Push(Verbs::Do(Langulus::Piecewise, Abandon(parsed)).In(this));
   }

   /// Custom dispatcher.                                                     
   /// Entity is a composite type, and its behavior depends on its parts,     
   /// so the custom dispatcher forwards verbs to these parts                 
   ///   @param verb any verb                                                 
   void Thing::Do(Verb& verb) {
      // Execute in the thing itself first. This will satisfy tag       
      // selection, part selection, etc.                                
      bool unusedSkipVerbs = false;
      Many flow = verb.GetRHS();
      Many output;
      if (Flow::Execute(flow, this, output, false, unusedSkipVerbs)) {
         verb.SetOutput(Abandon(output));
         verb.Done();
         return;
      }

      // If verb is still not satisfied, dispatch to ALL parts.         
      for (auto part : mPartsList) {
         const Many concrete_part {Absorb, part->Downcast()};
         if (Flow::Execute(flow, concrete_part, output, false, unusedSkipVerbs)) {
            // The execution may or may not have an output, but a       
            // success should always be carried over                    
            verb << Move(output);
            verb.Done();
         }
      }
   }

   /// Execute verb in the hierarchy, searching for valid context in the      
   /// given direction                                                        
   ///   @tparam SEEK the direction in which to seek a valid context          
   ///   @param verb the verb to execute                                      
   ///   @return verb output                                                  
   /*template<Seek SEEK>
   void Thing::DoIn(Verb& verb) {
      if constexpr (SEEK & Seek::Here) {
         // Execute here                                                
         Do(verb);

         if (verb.IsDone())
            return;
      }

      if constexpr (SEEK & Seek::Above) {
         // Execute in parents up to root, if requested                 
         if (mOwner) { 
            mOwner->template DoIn<Seek::HereAndAbove>(verb);
            if (verb.IsDone())
               return verb;
         }
      }

      if constexpr (SEEK & Seek::Below) {
         // Execute in children, if requested                           
         for (auto& child : mChildren) {
            auto local = verb;
            child->template RunIn<Seek::HereAndBelow>(local);

            if (local.IsDone()) {
               verb << Abandon(local.GetOutput());

               // Some verbs are short-circuited                        
               if (local.IsShortCircuited())
                  return;
            }
         }
      }
   }*/

   /// Create/Destroy stuff inside entity's context                           
   ///   @param verb creation verb                                            
   void Thing::Create(Verb& verb) {
      if (verb.GetCount() == 1 and verb.Is<Tag>()) {
         const auto& tag = verb.As<Tag>();
         if (tag.IsTag<Tags::Data>() and tag.GetCount() == 1 and tag.Is<Recipe>()) {
            const auto& prototype = tag.As<Recipe>();
            if (prototype.GetTarget() == MetaDataOf<Thing>()) {
               const auto n = verb.GetMass();
               LglsAssert(n >= 1
                  and n <= static_cast<double>(std::numeric_limits<int>::max())
                  and n == std::floor(n),
                  "Expected a positive whole number of scene instances");
               const auto count = static_cast<int>(n);
               for (int i = 0; i < count; ++i) {
                  auto child = CreateChild();
                  Populate(**child, prototype.GetDescriptor());
                  verb << Refer(child.GetHandle());
               }
               return;
            }
         }
      }
      if (verb)
         CreateInner(verb.GetOutput(), verb.GetRHS());
      // LOCAL (not upstream): CreateInner fills the output directly, but 
      // the verb was never marked done, so the executor reported a failure
      if (verb.GetOutput())
         verb.Done();
   }

   /// Pick something from the entity - children, tags, parts, modules        
   /// If this entity doesn't satisfy the query, a search will be performed   
   /// in all parents, climbing the hierarchy                                 
   ///   @param verb selection verb                                           
   void Thing::Select(Verb& verb) {
      if (verb.GetCount() == 1 and verb.Is<DMeta>() and verb.As<DMeta>() == MetaDataOf<Thing>()) {
         for (auto child : mChildren)
            verb << Refer(child);
         return;
      }
      if (verb.GetCount() == 1 and verb.Is<Recipe>()) {
         const auto& recipe = verb.As<Recipe>();
         const auto descriptor = recipe.GetDescriptor();
         if (recipe.GetTarget() == MetaDataOf<Thing>() and descriptor.IsExact<Text>() and descriptor.GetCount() == 1) {
            const auto& name = descriptor.As<Text>();
            Thing* match = nullptr;
            auto search = [&](auto& recurse, Thing& node, Thing* skip) -> void {
               if (auto* tag = node.GetLocalTag(MetaTagOf<Tags::Name>()); tag and tag->Is<Text>() and tag->As<Text>() == name) {
                  LglsAssert(not match, "Ambiguous Thing name", ": ", name);
                  match = &node;
               }
               for (size_t i = 0; i < node.GetChildren().GetCount(); ++i)
                  if (auto* child = node.GetChild(i); child != skip) recurse(recurse, *child, nullptr);
            };
            Thing* skip = nullptr;
            for (auto* scope = this; scope and not match; scope = *scope->mOwner) {
               search(search, *scope, skip);
               skip = scope;
            }
            if (match) {
               #if not LANGULUS_FEATURE(MANAGED_MEMORY)
                  if (match->mOwner) {
                     if (const auto selected = match->mOwner->mChildren.Find(match)) {
                        verb << Refer(selected);
                        return;
                     }
                  }
               #endif
               verb << match;
            }
            return;
         }
      }
      // Probe every part of the argument and check if it matches       
      TMany<Tag>    selectedTags;
      TMany<Part*>  selectedParts;
      TMany<Thing*> selectedThings;
      bool mismatch = false;

      const auto selectTag = [this,&mismatch,&selectedTags](TMeta const& tag) {
         auto found = GetTag(tag);
         if (not found) {
            mismatch = true;
            return Loop::Break;
         }

         selectedTags << Abandon(found);
         return Loop::Continue;
      };

      const auto selectPart = [this,&mismatch,&selectedParts](DMeta const& type) {
         if (type.Is(MetaDataOf<Thing>()))
            return Loop::Continue;

         auto* parts = &mPartsList;
         if (type) {
            auto found = mPartsAmbiguous.Find(type);
            parts = found ? &found.GetVal() : nullptr;
         }
         if (not parts or parts->IsEmpty()) {
            mismatch = true;
            return Loop::Break;
         }

         selectedParts << Refer(parts->GetHandle());
         return Loop::Continue;
      };

      const auto selectRecipe = [&](Recipe const& recipe) {
         if (recipe.GetTarget().Is(MetaDataOf<Thing>())) {
            // Find a thing containing recipe arguments.                
            // Start with this one:                                     
            Verbs::Select selector {recipe.GetDescriptor()};
            Select(selector);
            if (selector.GetOutput()) {
               selectedThings << this;
               return Loop::Continue;
            }
         }
         else if (recipe.GetTarget().CastsTo(MetaDataOf<Part>())) {
            // Find a part containing recipe arguments                  
            if (not selectPart(recipe.GetTarget()))
               return Loop::Break;

            // selectedComponents has been populated with results       
            // Filter them additionally by recipe arguments             
            TMany<Part*> filteredSelectedComponents;
            for (auto part : selectedParts) {
               bool localMismatch = false;
               Many resolved_part {Absorb, part->Downcast()};
               
               recipe.ForEach([&resolved_part,&localMismatch](Many const& d) {
                  for (size_t i = 0; i < d.GetCount(); ++i) {
                     Many resolved_scope {Absorb, d.GetResolvedAt(i)};
                     auto selector = Verbs::Select{resolved_scope}.In(resolved_part);
                     if (not selector.Run()) {
                        // Abort on first failure                       
                        localMismatch = true;
                        return Loop::Break;
                     }
                  }

                  return Loop::Continue;
               });

               if (not localMismatch) {
                  // The part passes the test                           
                  filteredSelectedComponents << Refer(part);
               }
            }

            // Substitute the selected parts with the filtered ones     
            selectedParts = Move(filteredSelectedComponents);
         }

         else if (const auto producer = recipe.GetTarget().GetProducer();
                  producer and producer.CastsTo(MetaDataOf<Part>())) {
            auto producers = GatherParts<Seek::HereAndAbove>(producer);
            producers.EnableOr();
            auto selector = Verbs::Select::From(verb, recipe).In(producers);
            if (producers and selector.Run())
               verb << Abandon(selector.GetOutput());
         }

         return Loop::Break;
      };

      verb.ForEachDeep(
         [&](Recipe const& recipe) { return selectRecipe(recipe);    },
         [&](Tag    const& tag)    { return selectTag(tag.GetTag()); },
         [&](TMeta  const& tag)    { return selectTag(tag);          },
         [&](DMeta  const& type)   { return selectPart(type);        }
      );

      if (not mismatch) {
         // We're not seeking an entity, but components/tags          
         if (selectedTags) {
            LglsVerboseThing(Logger::Green,
               "Tag(s) selected: ", selectedTags);
            verb << selectedTags;
         }

         if (selectedParts) {
            LglsVerboseThing(Logger::Green,
               "Part(s) selected: ", selectedParts);
            verb << selectedParts;
         }

         if (selectedThings) {
            LglsVerboseThing(Logger::Green,
               "Entity(s) selected: ", selectedThings);
            verb << selectedThings;
         }
      }

      // Climb the hierarchy                                            
      if (not verb.IsDone() and mOwner)
         mOwner->Select(verb);
   }

   void Thing::Associate(Verb& verb) {
      if (verb.GetCount() != 1) return;
      if (verb.Is<Tag>()) {
         const auto& tag = verb.As<Tag>();
         RemoveTag(tag.GetTag());
         if (verb.GetMass() > 0) AddTag(tag);
         verb.Done();
      }
      else if (verb.Is<Part*>()) {
         auto* part = verb.As<Part*>();
         if (verb.GetMass() > 0) {
            auto* previous = GetPartMeta(part->GetType());
            if (part != previous) {
               if (previous) RemovePart(previous);
               AddPart(part);
            }
         }
         else RemovePart(part);
         verb.Done();
      }
   }
}
