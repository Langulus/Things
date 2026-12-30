///                                                                           
/// Langulus::Things                                                          
/// Copyright (c) 2013 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include <Langulus/Thing.hpp>
#include <Langulus/Part.hpp>
#include <Langulus/Neat.hpp>
#include <Langulus/Things/Hierarchy-Seek.inl>
#include <Langulus/Things/Hierarchy-Gather.inl>


namespace Langulus::Things
{
   /// Create a root thing (convenience function)                             
   ///   @tparam CREATE_FLOW should a temporal flow be created in the root?   
   ///   @param modules... names of modules to load                           
   ///   @return a root thing, with a runtime, a flow, and a name "ROOT"      
   /*template<bool CREATE_FLOW>
   Thing Thing::Root(CT::Text auto&&...modules) {
      Thing root;
      root.SetName("ROOT");
      root.CreateRuntime();
      if constexpr (CREATE_FLOW)
         root.CreateFlow();
      (root.LoadMod(modules), ...);
      root.Reference(-1);
      return Abandon(root);
   }*/

   /// Create a child Thing with the provided arguments                       
   ///   @param arguments instructions for the thing's creation               
   ///   @return the new child instance                                       
   /*template<class...T>
   Ref<Thing> Thing::CreateChild(T&&...arguments) {
      THINGS_VERBOSE_SELF_TAB(
         "Producing child (at ", GetReferences(), " references): ");
      Ref<Thing> newThing;
      newThing.New(this, Many {LglsFwd(arguments)...});
      return Abandon(newThing);
   }*/

   /// Inner creation routine                                                 
   ///   @tparam T type of instructions for creation                          
   ///   @param output will contain references to all created stuff           
   ///   @param stuff creation instructions                                   
   template<class T>
   void Thing::CreateInner(Many& output, T const& stuff) {
      //TODO temporary solution, figure out why a simple output << CreateData(Recipe{stuff}) isn't working
      auto appendData = [this, &output](Recipe const& recipe) {
         auto created = CreateData(recipe);
         #if LANGULUS_FEATURE(MANAGED_MEMORY)
         if (recipe.GetTarget().CastsTo(MetaDataOf<Part>()) and not created.IsSparse()) {
            const auto partType = created.GetType();
            const auto referencer = partType.GetReferencer();
            LglsAssert(referencer, "Part creation result is not referencable");
            auto parts = static_cast<char*>(created.GetRawVoid());
            const auto stride = partType.GetSize();
            for (size_t i = 0; i < created.GetCount(); ++i)
               referencer(parts + i * stride, -1);
         }
         #endif
         output.Compose(Abandon(created));
      };

      auto appendChild = [&output](Ref<Thing>&& child) {
         #if LANGULUS_FEATURE(MANAGED_MEMORY)
            output << *child;
         #else
            output.Compose(Refer(child.GetHandle()));
         #endif
      };

      if constexpr (CT::Deep<T>) {
         // Nest if deep                                                
         LglsVerboseThingScoped("Nesting descriptor: ", stuff);
         stuff.ForEachDeep(
            [this, &output](Tag const& tag) {
               output << AddTag(tag);
               LglsVerboseThing(Logger::Purple, "Output is now: ", output);
            },
            [this, &output](Recipe const& recipe) {
               CreateInner(output, recipe);
               LglsVerboseThing(Logger::Purple, "Output is now: ", output);
            }/*,
            [this, &output](DMeta const& type) {
               CreateInner(output, type);
            }*/
         );
      }
      else if constexpr (Exact<T, DMeta>) {
         // Instantiate a type without any arguments                    
         if (stuff.Is(MetaDataOf<Thing>())) {
            // Instantiate a child Thing                                
            appendChild(CreateChild());
            LglsVerboseThing(Logger::Purple, "Output is now: ", output);
         }
         else if (stuff.Is(MetaDataOf<Runtime>())) {
            // Instantiate a runtime                                    
            output << CreateRuntime();
            LglsVerboseThing(Logger::Purple, "Output is now: ", output);
         }
         else if (stuff.Is(MetaDataOf<Temporal>())) {
            // Instantiate a temporal flow                              
            output << CreateFlow();
            LglsVerboseThing(Logger::Purple, "Output is now: ", output);
         }
         else if (stuff.CastsTo(MetaDataOf<Module>())) {
            // Instantiate a module from the runtime                    
            auto dependency = mRuntime->GetDependency(stuff);
            output << mRuntime->InstantiateModule(dependency);
            LglsVerboseThing(Logger::Purple, "Output is now: ", output);
         }
         else {
            // Instantiate anything else                                
            appendData(Recipe {stuff});
            LglsVerboseThing(Logger::Purple, "Output is now: ", output);
         }
      }
      else if constexpr (CT::Recipe<T>) {
         // Instantiate a type, with charge and arguments               
         const auto target = stuff.GetTarget();
         const auto count = static_cast<int>(std::ceil(stuff.GetCharge().mass));
         const Neat tidy {stuff.GetDescriptor()};
         LglsVerboseThingScoped(Logger::Yellow, 
            "Creation ", count, " ", target.GetShortestUnambiguousToken(), "(s)");

         for (int i = 0; i < count; ++i) {
            if (count != 1)
               LglsVerboseThing(Logger::Yellow, "Creating ", i + 1, " of ", count);

            if (target.Is(MetaDataOf<Thing>())) {
               // Instantiate a child Thing                             
               appendChild(CreateChild(tidy));
               LglsVerboseThing(Logger::Purple, "Output is now: ", output);
            }
            else if (target.Is(MetaDataOf<Runtime>())) {
               // Instantiate a runtime                                 
               output << CreateRuntime();
               LglsVerboseThing(Logger::Purple, "Output is now: ", output);
            }
            else if (target.Is(MetaDataOf<Temporal>())) {
               // Instantiate a temporal flow                           
               output << CreateFlow();
               LglsVerboseThing(Logger::Purple, "Output is now: ", output);
            }
            else if (target.CastsTo(MetaDataOf<Module>())) {
               // Instantiate a module from the runtime                 
               auto dependency = mRuntime->GetDependency(target);
               output << mRuntime->InstantiateModule(dependency, tidy);
               LglsVerboseThing(Logger::Purple, "Output is now: ", output);
            }
            else {
               // Instantiate anything else                             
               appendData(stuff);
               LglsVerboseThing(Logger::Purple, "Output is now: ", output);
            }
         }
      }
      else static_assert(false, "Unsupported descriptor");
   }

   /// Add a child                                                            
   ///   @attention assumes entity is a valid pointer                         
   ///   @tparam TWOSIDED true to also set the entity's owner;                
   ///      used mainly internally to avoid endless loops                     
   ///   @param entity instance to add as child                               
   ///   @return the number of added children                                 
   template<bool TWOSIDED>
   size_t Thing::AddChild(Thing* entity) {
      LglsAssumeUser(entity, "Bad entity pointer");

      const auto added = [&] {
         if constexpr (TWOSIDED and not LANGULUS_FEATURE(MANAGED_MEMORY)) {
            if (entity->mOwner and entity->mOwner != this) {
               if (mChildren.Find(entity))
                  return size_t {0};
               const auto existing = entity->mOwner->mChildren.Find(entity);
               LglsAssert(existing, "Child missing from its parent's hierarchy");
               return mChildren.Insert(Refer(existing));
            }
         }
         return mChildren.Merge(entity);
      }();
      if constexpr (TWOSIDED) {
         if (added) {
            if (entity->mOwner != this) {
               if (entity->mOwner)
                  entity->mOwner->RemoveChild<false>(entity);

               entity->mOwner = this;
               #if not LANGULUS_FEATURE(MANAGED_MEMORY)
                  entity->ResetRuntime(GetRuntime());
                  entity->ResetFlow(GetFlow());
               #endif
               entity->mRefreshRequired = true;
               LglsVerboseThing(entity, "'s owner overwritten");
            }

            LglsVerboseThing(entity, " added as child");
         }
      }

      return added;
   }
      
   /// Remove a child that matches pointer                                    
   ///   @attention assumes entity is a valid pointer                         
   ///   @tparam TWOSIDED true to also remove entity's owner;                 
   ///      used mainly internally to avoid endless loops                     
   ///   @param entity instance to remove from children                       
   ///   @return the number of removed children                               
   template<bool TWOSIDED>
   size_t Thing::RemoveChild(Thing* entity) {
      LglsAssumeUser(entity, "Bad entity pointer");

      if constexpr (TWOSIDED) {
         const auto found = mChildren.Find(entity);
         if (not found)
            return 0;

         if (entity->mOwner == this) {
            entity->mOwner = nullptr;
            #if not LANGULUS_FEATURE(MANAGED_MEMORY)
               entity->ResetRuntime(nullptr);
               entity->ResetFlow(nullptr);
            #endif
            entity->mRefreshRequired = true;
         }
         LglsVerboseThing(entity, " removed from children");
         return mChildren.EraseAt(found - mChildren.GetHandle());
      }
      else
         return mChildren.Erase(entity);
   }

   /// Execute verb in this thing only, scanning parts for required abilities 
   ///   @param verb the verb to execute                                      
   ///   @return verb output                                                  
   /*template<CT::Executable V>
   V& Thing::Run(V& verb) {
   }*/
   
   /// Register part by all its bases in mPartsAmbiguous                      
   ///   @param part the part instance to register                            
   ///   @param type type to register the part as                             
   inline void Thing::AddPartBases(Part* part, DMeta type) {
      auto found = mPartsAmbiguous.Find(type);
      if (found)
         found.GetVal() << part;
      else
         mPartsAmbiguous.Merge(type, TMany {part});

      const auto abstract_part = MetaDataOf<Part>();
      for (auto& base : type.GetBases()) {
         if (base.type == abstract_part)
            break;

         AddPartBases(part, base.type);
      }
   }

   /// Unregister part by all its bases in mPartsAmbiguous                    
   ///   @param part the part instance to unregister                          
   ///   @param type the type to unregister the part as                       
   inline void Thing::RemovePartBases(Part* part, DMeta type) {
      auto found = mPartsAmbiguous.Find(type);
      if (found) {
         auto& set = found.GetVal();
         if (set.Erase(part) and not set)
            (void) mPartsAmbiguous.Erase(found);
      }

      const auto abstract_part = MetaDataOf<Part>();
      for (auto& base : type.GetBases()) {
         if (base.type == abstract_part)
            break;

         RemovePartBases(part, base.type);
      }
   }

   /// Add a new part to the thing.                                           
   /// Adding parts coupled with different runtimes is not allowed.           
   /// You can only duplicate parts, if they're unique instances memorywise.  
   ///   @tparam TWOSIDED if true, will both add part to thing, and add       
   ///      the thing as an owner for the part; used mainly internally to     
   ///      avoid endless loops                                               
   ///   @param part part to add                                              
   ///   @return 1 if part has been added                                     
   template<bool TWOSIDED>
   size_t Thing::AddPart(Part* part) {
      // Check if the part instance is already registered here          
      const auto meta = part->GetType();
      const auto found = mPartsAmbiguous.Find(meta);
      if (found and found.GetVal().Find(part))
         return 0;

      // We must guarantee, that no part is coupled to entities with    
      // different runtimes!                                            
      #if not LANGULUS_FEATURE(MANAGED_MEMORY)
         AllocationPtr allocation = nullptr;
      #endif
      for (auto owner : part->mOwners) {
         LglsAssert(owner->GetRuntime() == GetRuntime(),
            "Coupling a part to multiple runtimes is not allowed"
         );
         #if not LANGULUS_FEATURE(MANAGED_MEMORY)
            if (not allocation) {
               if (const auto index = owner->mPartsList.Find(part))
                  allocation = *index.GetEntries();
            }
         #endif
      }

      // Log self before part being added, it might change name         
      LglsVerboseThing("");

      if constexpr (TWOSIDED) {
         #if LANGULUS(SAFE)
            part->mOwners <<= this;
         #else
            part->mOwners << this;
         #endif
      }

      mPartsList << part;
      AddPartBases(part, meta);
      #if not LANGULUS_FEATURE(MANAGED_MEMORY)
         if (allocation)
            KeepPartAllocation(part, allocation);
      #endif
      mRefreshRequired = true;

      LglsVerboseThing(
         part, " added as part (now at ", GetReferences(), " references)");
      return 1;
   }

   /// Remove part instance from the thing                                    
   ///   @tparam TWOSIDED if true, will both remove part from thing, and      
   ///      then remove the thing from part's owners; used mainly internally  
   ///      to avoid endless loops                                            
   ///   @param part part to remove from the entity                           
   ///   @return 1 if part has been removed                                   
   template<bool TWOSIDED>
   size_t Thing::RemovePart(Part* part) {
      if (not part)
         return 0;

      const auto meta = part->GetType();
      const auto foundType = mPartsAmbiguous.Find(meta);
      if (not foundType)
         return 0;

      const auto partIndex = foundType.GetVal().Find(part);
      if (partIndex) {
         // Decouple before part is destroyed                           
         if constexpr (TWOSIDED)
            part->mOwners.Erase(this);

         // Notify all other parts about the environment change         
         mRefreshRequired = true;
         LglsVerboseThing(part, " removed from parts");

         // Dereference (and eventually destroy) part                   
         RemovePartBases(part, meta);
         mPartsList.Erase(part);
         return 1;
      }

      return 0;
   }

   /// Remove all parts that are derived from the provided type               
   ///   @tparam T the type of parts to remove, use Part for all              
   ///   @tparam TWOSIDED if true, will both remove part from thing, and      
   ///      then remove the thing from part's owners; used mainly internally  
   ///      to avoid endless loops                                            
   ///   @return the number of removed parts                                  
   template<CT::Part T, bool TWOSIDED>
   size_t Thing::RemoveParts() {
      if constexpr (Same<T, Part>) {
         // Remove all parts                                            
         const auto removed = mPartsList.GetCount();
         if constexpr (TWOSIDED) {
            // Decouple before parts are (potentially) destroyed        
            for (auto part : mPartsList)
               part->mOwners.Erase(this);
         }

         mPartsList.Reset();
         mPartsAmbiguous.Reset();
         mRefreshRequired = true;
         LglsVerboseThing("All ", removed, " parts were removed");
         return removed;
      }
      else {
         // Remove parts of a specific type                             
         const auto meta = MetaOf<Decay<T>>();
         const auto found = mPartsAmbiguous.Find(meta);
         if (not found)
            return 0;

         // List intentionally shallow-copied, its memory will diverge  
         // upon RemovePart                                             
         auto list = found.GetVal();
         size_t removed = 0;
         for (auto& part : list)
            removed += RemovePart(part);
         return removed;
      }
   }

   /// Count the number of matching parts in this entity                      
   ///   @tparam T the type of parts to seach for, use Part for all           
   ///   @return the number of matching parts                                 
   template<CT::Part T>
   size_t Thing::HasParts() const {
      return HasParts(MetaOf<Decay<T>>());
   }

   /// Get the list of parts, in order of addition                            
   ///   @return a reference to the list of parts                             
   inline auto Thing::GetParts() const noexcept -> PartList const& {
      return mPartsList;
   }

   /// Get the ambiguous map of parts                                         
   ///   @return a reference to the map of parts                              
   inline auto Thing::GetPartsMap() const noexcept -> PartMap const& {
      return mPartsAmbiguous;
   }

   /// Create a part by static type and arguments, relying on producers       
   /// in the hierarchy                                                       
   ///   @tparam T the part to create                                         
   ///   @tparam A... arguments for the part's creation                       
   ///   @param arguments... the arguments to provide for recipe              
   ///   @return the created part(s)                                          
   /*template<CT::Part T, class...A>
   Many Thing::CreatePart(A&&...arguments) {
      return CreateData(Recipe::For<Decay<T>>(LglsFwd(arguments)...));
   }*/

   /// Create default-initialized instances of each part type                 
   ///   @tparam T... the part types to instantiate                           
   ///   @return the created part(s)                                          
   /*template<CT::Part...T>
   Many Thing::CreateParts() {
      Many result;
      (result.Compose(CreatePart<T>()), ...);
      return result;
   }*/

#if LANGULUS_FEATURE(MANAGED_REFLECTION)
   /// Create a part by type token and arguments, relying on producers        
   /// in the hierarchy                                                       
   ///   @tparam A... arguments for the part's creation                       
   ///   @param token the part type token                                     
   ///   @param arguments... the arguments to provide for recipe              
   ///   @return the created part(s)                                          
   /*template<class...A>
   Many Thing::CreatePartToken(Token const& token, A&&...arguments) {
      return CreateData(Recipe::Of(token, LglsFwd(arguments)...));
   }*/
#endif

   /// Get a part by a static type and an optional offset                     
   ///   @tparam T the type of part we're searching for                       
   ///   @param offset optional offset (Nth match)                            
   ///   @return the part if found, or nullptr if not                         
   template<CT::Part T, class SELF> requires CT::Decayed<T>
   auto Thing::GetPart(this SELF&& self, CT::Index auto&& offset)
   -> LglsMutIf(SELF, T*) {
      if constexpr (not Same<T, Part>)
         return self.GetPartMeta(MetaOf<T>(), LglsFwd(offset));
      else
         return self.GetPartMeta(DMeta {}, LglsFwd(offset));
   }

   #if LANGULUS_FEATURE(MANAGED_REFLECTION)
      /// Get a part by a token, and an optional offset (const)               
      /// This is available only if managed reflection feature is enabled     
      ///   @param token part type token                                      
      ///   @param offset optional offset (Nth match)                         
      ///   @return the part if found, or nullptr if not                      
      inline auto Thing::GetPartMeta(Token const& token, size_t offset) const -> Part const* {
         return const_cast<Thing*>(this)->GetPartMeta(token, LglsFwd(offset));
      }

      /// Get a part by a token, and an optional offset, then dynamic_cast it 
      /// This is available only if managed reflection feature is enabled     
      ///   @tparam T the type of part we're casting to                       
      ///   @param token part type token                                      
      ///   @param offset optional offset (Nth match)                         
      ///   @return the part if found, or nullptr if not                      
      template<CT::Part T, class SELF> requires CT::Decayed<T>
      auto Thing::GetPartAs(this SELF&& self, Token const& token, CT::Index auto&& offset)
      -> LglsMutIf(SELF, T*) {
         return dynamic_cast<LglsMutIf(SELF, T*)>(
            self.GetPartMeta(token, LglsFwd(offset))
         );
      }
   #endif

   template<CT::DefineTag T>
   auto Thing::GetTag(this auto&& self, CT::Index auto&& offset) -> Tag {
      return self.GetTag(MetaTagOf<T>(), offset);
   }

   /// Get local tag by static type and offset                                
   ///   @tparam T the tag to search for                                      
   ///   @param offset the offset of the tag to return (optional)             
   ///   @return the tag or nullptr if none found                             
   template<CT::DefineTag T, class SELF>
   auto Thing::GetLocalTag(this SELF&& self, size_t offset) -> LglsMutIf(SELF, Tag*) {
      return self.GetLocalTag(MetaTagOf<T>(), offset);
   }

   /// Produce recipes (including parts) from the hierarchy                   
   ///   @attention assumes recipe has a valid type                           
   ///   @tparam SEEK what part of the hierarchy to use for the creation      
   ///   @param recipe instructions for the creation of the data              
   ///   @return created data                                                 
   template<Seek SEEK>
   Many Thing::CreateData(Recipe const& recipe) {
      LglsAssumeUser(recipe.GetTarget(), "Invalid recipe type");
      const DMeta type = recipe.GetTarget();
      const DMeta producer = type.GetProducer();
      Recipe descriptor = recipe;
      auto takeOutput = [](auto& creator) -> Many {
         Many result {Abandon(creator.GetOutput())};
         #if not LANGULUS_FEATURE(MANAGED_MEMORY)
            KeepCreatedParts(result);
         #endif
         return result;
      };

      LglsVerboseThing(
         "Acting as producer context for making `", 
         type, "` (at ", GetReferences(), " references)"
      );

      // Implicitly add a parent tag to descriptor if one isn't         
      // already added - it will be stripped later, when normalizing    
      // the descriptor while producing the item in a factory.          
      Tags::Parent parent;
      if (not descriptor.ExtractTag<Tags::Parent>(parent)) {
         parent.Assign(this).EnablePast();
         descriptor << parent;
         LglsVerboseThing(
            "Referenced as Tags::Parent (now at ",
            GetReferences(), " references)"
         );
      }
      else if (parent.IsMissing())
         parent << this;

      // LOCAL (not upstream): inserting the parent tag into a recipe that
      // already holds data of another type (e.g. Mesh(Box2)) deepens it and
      // drops the recipe target ("nodata"), so producers ignore it.
      if (not descriptor.GetTarget())
         descriptor.SetTarget(type);

      if (producer) {
         // Data has a specific producer, we can narrow the required    
         // contexts for creation a lot                                 
         if (producer.CastsTo(MetaDataOf<Part>())) {
            // Data is producible from a part                           
            auto producers = GatherParts<SEEK>(producer);
            LglsAssert(producers, 
               "No producers", " (of part type `", producer, "`) available "
               "in hierarchy for recipe: ", recipe
            );

            // Potential part producers found, attempt creation         
            producers.EnableOr();
            auto creator = Verbs::Create{descriptor}.In(producers);
            if (creator.Run())
               return takeOutput(creator);

            Logger::Error(
               "Failed to create `", Logger::PushDarkYellow, type, Logger::Pop,
               "` in part(s) ", Logger::PushDarkYellow, producers, Logger::Pop,
               ": ", descriptor
            );
         }
         else if (producer.CastsTo(MetaDataOf<Module>())) {
            // Data is producible from a module                         
            auto producers = GetRuntime()->GetModules(producer);
            LglsAssert(producers,
               "No producers", " (of module type `", producer, "`) available "
               "in hierarchy for recipe: ", recipe
            );

            // Potential module producers found, attempt creation       
            producers.EnableOr();
            auto creator = Verbs::Create{descriptor}.In(producers);
            if (creator.Run())
               return takeOutput(creator);

            Logger::Error(
               "Failed to create `", Logger::PushDarkYellow, type, Logger::Pop,
               "` in module(s) ", Logger::PushDarkYellow, producers, Logger::Pop,
               ": ", descriptor
            );
         }
         else if (producer.CastsTo(MetaDataOf<Thing>())) {
            // Data is producible from a thing                          
            TODO();
         }
      }
      else if (type.IsAbstract() and not type.GetConcrete()) {
         // Data doesn't have a specific producer, but it is abstract   
         // so we know that only a module/part can concretize it.       
         // Gather all parts in the desired part of the hierarchy.      
         auto producers = GatherParts<Part, SEEK>();
         if (producers) {
            // Potential part producers found, attempt creation there   
            producers.EnableOr();
            auto creator = Verbs::Create{descriptor}.In(producers);
            if (creator.Run())
               return takeOutput(creator);

            Logger::Error(
               "Failed to create abstract `", Logger::PushDarkYellow, type, Logger::Pop,
               "` in part(s) ", Logger::PushDarkYellow, producers, Logger::Pop,
               ": ", descriptor
            );
         }

         //TODO try modules too?
         TODO();
      }
      else {
         // Data is not abstract, nor has a producer, so just make it   
         // right here if possible, passing the descriptor over, if     
         // such constructor is reflected. If it's a part, its          
         // constructor and descriptor are resposible for registering   
         // it with the parent via the Tags::Parent tag.                
         #if not LANGULUS_FEATURE(MANAGED_MEMORY)
            if (type.CastsTo(MetaDataOf<Part>()))
               return CreateLocalParts(descriptor);
         #endif
         auto creator = Verbs::Create{descriptor};
         if (creator.Run())
            return takeOutput(creator);
      }

      throw Exception("Unable to create data");
      return {};
   }

   /// Execute verb in all owners, seeking valid context in the specified     
   /// seek direction                                                         
   ///   @tparam SEEK - direction to seek valid execution context in          
   ///   @param verb - the verb to execute                                    
   ///   @return the verb output                                              
   /*template<Seek SEEK, CT::VerbBased V>
   V& Part::RunIn(V& verb) {
      if (not mOwners) {
         Logger::Warning(this, ": No owners available for executing: ", verb);
         return verb;
      }

      // Dispatch to all owner, accumulate outputs                      
      for (auto& owner : mOwners) {
         V local = verb;
         local.ShortCircuit(false);
         verb << Abandon(owner->template RunIn<SEEK>(local).GetOutput());
      }

      return verb;
   }*/
}