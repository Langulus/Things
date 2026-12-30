///                                                                           
/// Langulus::Things                                                          
/// Copyright (c) 2013 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include <Langulus/Logger.hpp>
#include <Langulus/Thing.hpp>
#include <Langulus/Temporal.hpp>
#include <Langulus/Profiler.hpp>

#define LglsVerboseEnabled 0
#include <Langulus/Logger/ToggleVerbose.hpp>

#define LglsVerboseThing(...) \
   LglsVerbose(Verbose, *this, ": ", __VA_ARGS__)

#define LglsVerboseThingScoped(...) \
   LglsVerboseScoped(Verbose, *this, ": ", __VA_ARGS__)


namespace Langulus::Things
{
   /// Default-constructor, always creates a parentless root thing            
   Thing::Thing() {
      LglsVerboseThing("Created (root, ", GetReferences(), " references)");
   }
   
   /// Descriptor-constructor                                                 
   ///   @param describe instructions for creating the thing                  
   Thing::Thing(Describe&& describe) : Thing {} {
      if (describe) {
         LglsVerboseThingScoped("Creating from descriptor: ", describe.what);
         Many unused_sideeffects;
         CreateInner(unused_sideeffects, describe.what);
      }

      if (mOwner) {
         LglsVerboseThing(
            "Created as child to ", mOwner,
            " (", GetReferences(), " references; parent now has ",
            mOwner->GetReferences(), " references)"
         );
      }
      else {
         LglsVerboseThing(
            "Created (root, ", GetReferences(), " references)"
         );
      }
   }
   
   /// Construct as a child of another thing                                  
   ///   @param parent the thing that owns this thing                         
   ///   @param descriptor instructions for creating the thing                
   Thing::Thing(Thing* parent, Neat const& descriptor)
      : Thing {}
   {
      LglsVerboseThingScoped("Created manually");

      if (parent) {
         mOwner = parent;
         parent->AddChild<false>(this);
         mRuntime = parent->GetRuntime();
         mFlow = parent->GetFlow();
      }

      if (descriptor) {
         // Create any subthings/tags/part in this thing                
         Many unused_sideeffects;
         CreateInner(unused_sideeffects, descriptor);
      }

      if (mOwner) {
         LglsVerboseThing(
            "Created as child to ", mOwner,
            " (", GetReferences(), " references; parent now has ",
            mOwner->GetReferences(), " references)"
         );
      }
      else {
         LglsVerboseThing(
            "Created (root, ", GetReferences(), " references)"
         );
      }
   }

   #if not LANGULUS_FEATURE(MANAGED_MEMORY)
   namespace {
      void KeepAllocation(auto slot, AllocationPtr allocation) {
         auto& current = DecvqAllCast(*slot.GetEntries());
         if (not current) {
            DecvqAllCast(allocation)->AddRef(1);
            current = DecvqAllCast(allocation);
         }
         else
            LglsAssumeDev(current == allocation, "Conflicting allocation entries");
      }
   }

   void Thing::KeepCreatedChild(Ref<Thing> const& child) {
      const auto index = mChildren.Find(*child);
      LglsAssert(index, "Created child missing from its parent's hierarchy");
      KeepAllocation(index, *child.GetEntries());
   }

   void Thing::KeepPartAllocation(Part* part, AllocationPtr allocation) {
      const auto main = mPartsList.Find(part);
      if (not main)
         return;

      KeepAllocation(main, allocation);
      for (auto bucket : mPartsAmbiguous)
         if (const auto index = bucket.GetVal().Find(part))
            KeepAllocation(index, allocation);
   }

   void Thing::KeepCreatedPart(Annies::HandleMut slot) {
      const auto entries = slot.GetEntries();
      if (not entries or not *entries)
         return;

      auto part = slot.As<Part*>();
      for (auto owner : part->mOwners)
         owner->KeepPartAllocation(part, *entries);
   }

   void Thing::KeepCreatedParts(Many& result) {
      if (not result or not result.IsSparse()
      or not result.GetType().GetOrigin().CastsTo(MetaDataOf<Part>()))
         return;

      for (size_t i = 0; i != result.GetCount(); ++i)
         KeepCreatedPart(result.GetHandle() + i);
   }

   Many Thing::CreateLocalParts(Recipe const& recipe) {
      const auto type = recipe.GetTarget();
      LglsAssert(recipe.GetCharge().mass >= 0, "Part creation requires a nonnegative mass");
      const auto count = static_cast<size_t>(recipe.GetCharge().mass);
      if (not count)
         return {};

      const Neat descriptor {recipe.GetDescriptor()};
      const auto construct = type.GetDescribeConstructor();
      LglsAssert(construct, "Part is not describe-constructible: ", type);

      Many result;
      for (size_t i = 0; i != count; ++i) {
         auto allocation = Allocator::Allocate(type.GetAlignment(), pot_t(Roof2(type.GetSize())));
         LglsAssert(allocation, "Unable to allocate a part: ", type);
         auto data = allocation->GetBlockStart();
         try {
            construct(data, Describe(descriptor));
         }
         catch (...) {
            Allocator::Deallocate(allocation);
            throw;
         }

         if (i == 0) {
            try {
               result = Many::Typed(type.AddPtr());
               result.InsertDefault(count);
            }
            catch (...) {
               type.GetDestructor()(data);
               Allocator::Deallocate(allocation);
               throw;
            }
         }

         // Transfer the initial object and allocation references to the result.
         auto slot = result.GetHandle() + i;
         *static_cast<void**>(slot.GetRawVoid()) = data;
         *DecvqAllCast(slot.GetEntries()) = allocation;
         KeepCreatedPart(slot);
      }
      return result;
   }
   #endif

   /// Move constructor                                                       
   ///   @attention owner is never moved, you're moving only the hierarchy    
   ///      below the parent, however other's parent is notified of the move, 
   ///      because 'other' is removed from its children                      
   ///   @param other thing to move                                           
   Thing::Thing(Thing&& other) noexcept
      : mRuntime        {Move(other.mRuntime)}
      , mFlow           {Move(other.mFlow)}
      , mChildren       {Move(other.mChildren)}
      , mPartsList      {Move(other.mPartsList)}
      , mPartsAmbiguous {Move(other.mPartsAmbiguous)}
      , mTags           {Move(other.mTags)}
      , mRefreshRequired{true}
   {
      // Remap children                                                 
      for (auto child : mChildren)
         child->mOwner = this;

      // Remap parts                                                    
      for (auto part : mPartsList)
         part->ReplaceOwner(&other, this);

      // Make sure the losing parent is notified of the change          
      if (other.mOwner)
         other.mOwner->RemoveChild(&other);

      LglsVerboseThing("Moved from ", other);
   }
   
   /// Move constructor                                                       
   ///   @param other thing to move                                           
   Thing::Thing(Move<Thing>&& other)
      : mRuntime        {Move(other->mRuntime)}
      , mFlow           {Move(other->mFlow)}
      , mChildren       {Move(other->mChildren)}
      , mPartsList      {Move(other->mPartsList)}
      , mPartsAmbiguous {Move(other->mPartsAmbiguous)}
      , mTags           {Move(other->mTags)}
      , mRefreshRequired{true}
   {
      // Remap children                                                 
      for (auto child : mChildren)
         child->mOwner = this;

      // Remap parts                                                    
      for (auto part : mPartsList)
         part->ReplaceOwner(&other.what, this);

      // Make sure the losing parent is notified of the change          
      if (other->mOwner)
         other->mOwner->RemoveChild(&other.what);

      LglsVerboseThing("Moved from ", *other);
   }

   /// Abandon constructor                                                    
   ///   @param other thing to abandon                                        
   Thing::Thing(Abandon<Thing>&& other)
      : mRuntime        {Abandon(other->mRuntime)}
      , mFlow           {Abandon(other->mFlow)}
      , mChildren       {Abandon(other->mChildren)}
      , mPartsList      {Abandon(other->mPartsList)}
      , mPartsAmbiguous {Abandon(other->mPartsAmbiguous)}
      , mTags           {Abandon(other->mTags)}
      , mRefreshRequired{true}
   {
      // Remap children                                                 
      for (auto child : mChildren)
         child->mOwner = this;

      // Remap parts                                                    
      for (auto part : mPartsList)
         part->ReplaceOwner(&other.what, this);

      // Make sure the losing parent is notified of the change          
      if (other->mOwner)
         other->mOwner->RemoveChild(&other.what);

      LglsVerboseThing("Abandoned from ", *other);
   }

   /// Clone constructor                                                      
   ///   @param other thing to clone                                          
   Thing::Thing(Clone<Thing>&& other)
      : mChildren       {Clone(other->mChildren)}
      , mRefreshRequired{true}
   {
      TODO();
      //TODO clone flow and runtime if pinned, recreate modules if new runtime, 
      //TODO recreate parts and tags, then recreate children
      LglsVerboseThing("Cloned from ", *other);
   }

   /// Destroy the thing                                                      
   Thing::~Thing() {
      // It is quite possible that parent still holds a reference to    
      // this Thing at time of destruction, if this is on the stack.    
      // Essentially, we might be destroying a local Thing variable     
      // while going out of scope, but parent is still pointing to it.  
      // In those rare cases, make sure that we unregister from parent. 
      if (GetReferences() > 1 and mOwner)
         mOwner->template RemoveChild<false>(this);

      // First stage destruction that severs all connections.           
      // If Thing was on the stack, this will be the first time it's    
      // called. If it was on the managed heap, it would've been called 
      // from the Reference routine                                     
      Teardown();
      // The owned flow and module factories can still hold this root in
      // their contexts and descriptors. Destroy them before checking uses.
      mFlow.Reset();
      mRuntime.Reset();

      LglsAssumeDev(GetReferences() <= 1,
         "Can't teardown while this Thing is still used", " in ",
         GetReferences(), " places"
      );

      // Destroy the entire herarchy under this Thing                   
      LglsVerboseThingScoped("Destroying...");

      #if LglsVerboseEnabled
         for (auto& child : mChildren) {
            if (child->GetReferences() != 1) {
               Logger::Warning(
                  child, " can't be destroyed yet - has ",
                  child->GetReferences(), " uses instead of 1"
               );
            }
         }

         for (auto& part : mPartsList) {
            if (part->GetReferences() > 3) {
               Logger::Warning(
                  part, " can't be destroyed yet - has ",
                  part->GetReferences(), " uses instead of 3 (or less)" 
               );
            }
         }
      #endif
   }

   /// This is used for first-stage destruction, severing ties to avoid       
   /// circular dependencies. After this runs, there should be only one       
   /// hierarchical reference remaining for this Thing.                       
   void Thing::Teardown() {
      LglsVerboseThingScoped(
         "Teardown initiated at ", GetReferences(), " uses...");

      // Decouple from owner, and dereference it.                       
      // Note that we're not allowed to remove from parent list,        
      // because that might cause self-destruction and a plethora       
      // of other problems.                                             
      mOwner.Reset();

      // Tags might be exposing members in parts. Make sure we          
      // dereference those first, so that parts have as small number of 
      // references as possible.                                        
      LglsVerboseThing("Tearing down tags (name might change)");
      mTags.Reset();

      // Decouple all parts from this owner because parts might get     
      // destroyed upon destroying mPartsList and mPartsAmbiguous, if   
      // the Parts were created on the stack.                           
      // If they still have owners, they will attempt to Decouple in    
      // Part::~Part from already destroyed mPartsList/Ambiguous        
      for (auto part : mPartsList) {
         LglsVerboseThing(
            "Tearing off part ", part, " at ", part->GetReferences(), " uses...");
         part->mOwners.Erase(this);

         if (part->mOwners.IsEmpty())
            part->mOwners.Reset();
      }

      // Propagate Teardown through the hierarchy of Things             
      for (auto child : mChildren)
         child->Teardown();

      if (not mFlow.IsPinned())
         mFlow.Reset();

      // Release module-owned parts before the Runtime can unload their
      // defining libraries.
      mPartsList.Reset();
      mPartsAmbiguous.Reset();

      if (not mRuntime.IsPinned())
         mRuntime.Reset();

      LglsVerboseThing("Teardown complete: ", GetReferences(), " uses remain");
   }

   /// Compare two entities                                                   
   ///   @param other thing to compare with                                   
   ///   @return true if entities are functionally same, that is, they have   
   ///      the exact same behavior (actual state is ignored)                 
   bool Thing::operator == (Thing const& other) const {
      return mChildren == other.mChildren
         and mPartsList == other.mPartsList
         and mTags == other.mTags;
   }

   /// Dump the entity's hierarchy in log                                     
   void Thing::DumpHierarchy() const {
      const auto tab = Logger::VerboseScoped(
         Logger::White, Logger::Underline, *this
      );

      if (mTags) {
         const auto tab2 = Logger::Section(Logger::White, Logger::Underline,
            "Tags (", mTags.GetCount(), "):");
         for (auto tagpair : mTags) {
            for (auto& tag : tagpair.GetVal())
               Logger::Verbose(tag);
         }
      }

      if (mPartsList) {
         const auto tab2 = Logger::Section(Logger::White, Logger::Underline,
            "Parts (", mPartsList.GetCount(), "):");
         for (auto part : mPartsList)
            Logger::Verbose(*part);
      }

      if (mChildren) {
         const auto tab2 = Logger::Section(Logger::White, Logger::Underline,
            "Children (", mChildren.GetCount(), "):");
         for (auto child : mChildren)
            child->DumpHierarchy();
      }
   }

   /// Simulate the hierarchy of things for a given period of time, by        
   /// updating all runtimes and flows at and under this Thing                
   /// Also synchronizes changes between all parts, if mRefreshRequired       
   ///   @param deltaTime how much time passes for the simulation             
   ///   @return true if no exit was requested by any of the runtimes/flows   
   bool Thing::Update(Time deltaTime) {
      LglsProfile();

      // Refresh the hierarchy on any changes before updating anything  
      Refresh();

      if (mFlow.IsPinned()) {
         // This thing owns its flow, so we need to update it here      
         // This will execute any temporally based verbs and scripts    
         // Game logic basically happens in this flow                   
         Many unsusedSideeffects;
         if (not mFlow->Update(deltaTime, unsusedSideeffects))
            return false;
      }

      if (mRuntime.IsPinned()) {
         // This thing owns its runtime, so we need to update it here   
         // This is where modules are updated in parallel, physical     
         // simulations happen, images get rendered, etc.               
         if (not mRuntime->Update(deltaTime))
            return false;
      }

      // Cascade the update down the hierarchy                          
      for (auto child : mChildren) {
         if (not child->Update(deltaTime))
            return false;
      }

      return true;
   }

   /// Refresh all parts and children down the hierarchy                      
   ///   @param force true to force refresh, otherwise refresh will happen    
   ///      only if Thing's configuration changed.                            
   void Thing::Refresh(bool force) {
      LglsProfile();
      if (not force and not mRefreshRequired)
         return;

      mRefreshRequired = false;

      // Refresh all parts                                              
      for (auto part : mPartsList)
         part->Refresh();

      // And cascade down the hierarchy                                 
      for (auto child : mChildren)
         child->Refresh(true);
   }

   /// Reset the entity, clearing all children, parts, tags                   
   void Thing::Reset() {
      // Decouple all children from this parent                         
      for (auto child : mChildren) {
         child->mOwner.Reset();
         #if not LANGULUS_FEATURE(MANAGED_MEMORY)
            child->ResetRuntime(nullptr);
            child->ResetFlow(nullptr);
         #endif
      }

      // Decouple all parts from this owner                             
      for (auto part : mPartsList)
         part->mOwners.Erase(this);

      mChildren.Reset();
      mPartsList.Reset();
      mPartsAmbiguous.Reset();
      mTags.Reset();
   }

   /// Get a part by type and offset                                          
   /// If type is nullptr searches only by offset                             
   /// If type is not nullptr, gets the Nth matching part, if any             
   ///   @param id the type of the part                                       
   ///   @param index the part index to seek                                  
   ///   @return the part if found, or nullptr if not                         
   auto Thing::GetPartMeta(DMeta id, size_t index) -> Part* {
      if (id) {
         // Search a typed tag                                          
         auto found = mPartsAmbiguous.Find(id);
         return found ? found.GetVal()[index] : nullptr;
      }

      // Get part by index only                                         
      return mPartsList[index];
   }

   auto Thing::GetPartMeta(DMeta type, size_t offset) const -> Part const* {
      return const_cast<Thing*>(this)->GetPartMeta(type, offset);
   }
   
   /// Get a part by type, properties, and offset.                            
   /// If target type is nullptr, searches only by offset and properties.     
   /// Otherwise gets the Nth matching part, if any.                          
   ///   @param meta the type of the part                                     
   ///   @param what the desired properties of the part                       
   ///   @param index the Nth match to return                                 
   ///   @return the part if found, nullptr otherwise                         
   auto Thing::GetPartExt(DMeta meta, Neat const& what, size_t index) -> Part* {
      if (meta) {
         // Search a typed part                                         
         auto found = ::std::as_const(mPartsAmbiguous).Find(meta);
         if (found) {
            auto& bucket = found.GetVal();
            if (not what)
               return const_cast<Part*>(bucket[index]);

            // Check all parts in that bucket for required properties   
            for (auto part : bucket) {
               if (part->CompareDescriptor(what)) {
                  // Match found                                        
                  if (index == 0) return const_cast<Part*>(part);
                  else --index;
               }
            }
         }
      }
      else {
         // Search part by index and properties only                    
         for (auto part : ::std::as_const(mPartsList)) {
            if (part->CompareDescriptor(what)) {
               // Match found                                           
               if (index == 0) return const_cast<Part*>(part);
               else --index;
            }
         }
      }

      return nullptr;
   }

   auto Thing::GetPartExt(DMeta meta, Neat const& what, size_t index) const -> Part const* {
      return const_cast<Thing*>(this)->GetPartExt(meta, what, index);
   }

#if LANGULUS_FEATURE(MANAGED_REFLECTION)
   /// Get a part by token and offset                                         
   ///   @param token the type name of the part                               
   ///   @param offset the part index                                         
   ///   @return the part if found, or nullptr if not                         
   auto Thing::GetPartMeta(Token const& token, size_t offset) -> Part* {
      return GetPartMeta(RTTI::Registry::DisambiguateMeta(token), offset);
   }
#endif

   /// Get the owner                                                          
   ///   @return the owner                                                    
   auto Thing::GetOwner() const noexcept -> Ref<Thing> const& {
      return mOwner;
   }

   /// Get children hierarchy                                                 
   ///   @return the hierarchy                                                
   auto Thing::GetChildren() const noexcept -> Hierarchy const& {
      return mChildren;
   }

   /// Get a child by index                                                   
   ///   @param id the index to pick                                          
   ///   @return the child entity, or nullptr of none was found               
   auto Thing::GetChild(size_t offset) -> Thing* {
      return mChildren[offset];
   }

   auto Thing::GetChild(size_t offset) const -> Thing const* {
      return const_cast<Thing*>(this)->GetChild(offset);
   }

   /// Get child by name and offset (searches for Tags::Name in children)     
   ///   @param name name to seek                                             
   ///   @param offset offset to seek                                         
   ///   @return the child entity, or nullptr of none was found               
   auto Thing::GetNamedChild(Token const& name, size_t offset) -> Thing* {
      size_t matches = 0;
      for (auto child : ::std::as_const(mChildren)) {
         if (child->GetName() == name) {
            if (matches == offset)
               return const_cast<Thing*>(child);
            ++matches;
         }
      }

      return nullptr;
   }

   auto Thing::GetNamedChild(Token const& name, size_t offset) const -> Thing const* {
      return const_cast<Thing*>(this)->GetNamedChild(name, offset);
   }

   /// Do a cascading runtime reset - all children that do not have own       
   /// runtime, will incorporate the provided one                             
   ///   @param newrt the new runtime to set                                  
   void Thing::ResetRuntime(Runtime* newrt) {
      if (mRuntime.IsPinned())
         return;

      mRuntime = newrt;
      for (auto child : mChildren)
         child->ResetRuntime(newrt);
   }

   /// Do a cascading temporal flow reset - all children that do not have own 
   /// flow, will incorporate the provided one                                
   ///   @param newflow the new flow to set                                   
   void Thing::ResetFlow(Temporal* newflow) {
      if (mFlow.IsPinned())
         return;

      mFlow = newflow;
      for (auto child : mChildren)
         child->ResetFlow(newflow);
   }

   /// Count the number of matching parts in this entity                      
   ///   @param type the type of parts to search for                          
   ///   @return the number of matching parts                                 
   auto Thing::HasParts(DMeta type) const -> size_t {
      const auto found = mPartsAmbiguous.Find(type);
      return found ? found.GetVal().GetCount() : 0;
   }

   /// Check if all parts in the hierarchy require a Refresh() call           
   ///   @return true if the thing is dirty                                   
   bool Thing::RequiresRefresh() const noexcept {
      return mRefreshRequired;
   }

   /// Get the current runtime                                                
   ///   @return the pointer to the runtime                                   
   /*auto Thing::GetRuntime() const noexcept -> Pin<Runtime*> const& {
      return mRuntime;
   }

   /// Get the current temporal flow                                          
   ///   @return the pointer to the flow                                      
   auto Thing::GetFlow() const noexcept -> Pin<Temporal*> const& {
      return mFlow;
   }*/

   /// Create a local runtime for this thing                                  
   ///   @return the new runtime instance, or the old one if already created  
   auto Thing::CreateRuntime() -> Runtime* {
      if (mRuntime.IsPinned())
         return *mRuntime;

      mRuntime.New(this);
      mRuntime.Pin();

      // Dispatch the change to all children                            
      for (auto child : mChildren)
         child->ResetRuntime(*mRuntime);

      LglsVerboseThing("New runtime: ", *mRuntime);
      return *mRuntime;
   }

   /// Create a local flow for this thing                                     
   ///   @return the new flow instance, or the old one, if already created    
   auto Thing::CreateFlow() -> Temporal* {
      if (mFlow.IsPinned())
         return *mFlow;

      mFlow.New();
      mFlow.Pin();

      // Dispatch the change to all children                            
      for (auto child : mChildren)
         child->ResetFlow(*mFlow);

      LglsVerboseThing("New flow: ", *mFlow);
      return *mFlow;
   }

   /// Uses the current runtime to load a shared library module, and          
   /// instantiate it for use, if not yet instantiated                        
   ///   @attention assumes a runtime is available in the hierarchy           
   ///   @param module name of the module                                     
   ///   @param descriptor instructions for module setup                      
   ///   @return the instantiated module interface                            
   auto Thing::LoadMod(Token const& module, Neat const& descriptor) -> Things::Module* {
      LglsAssumeUser(mRuntime, "No runtime available for loading a module");
      const auto instance = mRuntime->InstantiateModule(module, descriptor);
      LglsAssert(instance, "Missing module");
      return instance;
   }
   
   /// Uses the current runtime to load a shared library module, and          
   /// instantiate it for use, if not yet instantiated                        
   ///   @attention assumes a runtime is available in the hierarchy           
   ///   @param path relative path to the module                              
   ///   @param descriptor instructions for module setup                      
   ///   @return the instantiated module interface                            
   auto Thing::LoadModPath(Path const& path, Neat const& descriptor) -> Things::Module* {
      LglsAssumeUser(mRuntime, "No runtime available for loading a module");
      const auto instance = mRuntime->InstantiateModulePath(path, descriptor);
      LglsAssert(instance, "Missing module");
      return instance;
   }

   /// Serialize temporal as debug string                                     
   Thing::operator Text() const {
      const auto name = GetName();
      if (name)
         return '#' + name;
      return Annies::Text::Mention(this);
   }
}

#include <Langulus/Things/Hierarchy-Gather.inl>
#include <Langulus/Things/Hierarchy-Seek.inl>

namespace Langulus::Things
{
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Below,         size_t, Thing>(this Thing&&, DMeta, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Above,         size_t, Thing>(this Thing&&, DMeta, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Duplex,        size_t, Thing>(this Thing&&, DMeta, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Here,          size_t, Thing>(this Thing&&, DMeta, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Everywhere,    size_t, Thing>(this Thing&&, DMeta, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::HereAndAbove,  size_t, Thing>(this Thing&&, DMeta, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::HereAndBelow,  size_t, Thing>(this Thing&&, DMeta, size_t&&) -> Part*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Below,         size_t, Thing const>(this Thing const&&, DMeta, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Above,         size_t, Thing const>(this Thing const&&, DMeta, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Duplex,        size_t, Thing const>(this Thing const&&, DMeta, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Here,          size_t, Thing const>(this Thing const&&, DMeta, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Everywhere,    size_t, Thing const>(this Thing const&&, DMeta, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, DMeta, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, DMeta, size_t&&) -> Part const*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::Below,         size_t, Thing>(this Thing&&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::Above,         size_t, Thing>(this Thing&&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::Duplex,        size_t, Thing>(this Thing&&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::Here,          size_t, Thing>(this Thing&&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::Everywhere,    size_t, Thing>(this Thing&&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::HereAndAbove,  size_t, Thing>(this Thing&&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::HereAndBelow,  size_t, Thing>(this Thing&&, size_t&&) -> Part*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::Below,         size_t, Thing const>(this Thing const&&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::Above,         size_t, Thing const>(this Thing const&&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::Duplex,        size_t, Thing const>(this Thing const&&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::Here,          size_t, Thing const>(this Thing const&&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::Everywhere,    size_t, Thing const>(this Thing const&&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Part, Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, size_t&&) -> Part const*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Below,         size_t, Thing>(this Thing&&, Neat const&, DMeta, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Above,         size_t, Thing>(this Thing&&, Neat const&, DMeta, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Duplex,        size_t, Thing>(this Thing&&, Neat const&, DMeta, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Here,          size_t, Thing>(this Thing&&, Neat const&, DMeta, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Everywhere,    size_t, Thing>(this Thing&&, Neat const&, DMeta, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::HereAndAbove,  size_t, Thing>(this Thing&&, Neat const&, DMeta, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::HereAndBelow,  size_t, Thing>(this Thing&&, Neat const&, DMeta, size_t&&) -> Part*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Below,         size_t, Thing const>(this Thing const&&, Neat const&, DMeta, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Above,         size_t, Thing const>(this Thing const&&, Neat const&, DMeta, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Duplex,        size_t, Thing const>(this Thing const&&, Neat const&, DMeta, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Here,          size_t, Thing const>(this Thing const&&, Neat const&, DMeta, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Everywhere,    size_t, Thing const>(this Thing const&&, Neat const&, DMeta, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, Neat const&, DMeta, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, Neat const&, DMeta, size_t&&) -> Part const*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::Below,         size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::Above,         size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::Duplex,        size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::Here,          size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::Everywhere,    size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::HereAndAbove,  size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::HereAndBelow,  size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::Below,         size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::Above,         size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::Duplex,        size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::Here,          size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::Everywhere,    size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Part, Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::Below,         size_t, Thing>(this Thing&&, DMeta, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::Above,         size_t, Thing>(this Thing&&, DMeta, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::Duplex,        size_t, Thing>(this Thing&&, DMeta, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::Here,          size_t, Thing>(this Thing&&, DMeta, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::Everywhere,    size_t, Thing>(this Thing&&, DMeta, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::HereAndAbove,  size_t, Thing>(this Thing&&, DMeta, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::HereAndBelow,  size_t, Thing>(this Thing&&, DMeta, Neat const&, size_t&&) -> Part*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::Below,         size_t, Thing const>(this Thing const&&, DMeta, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::Above,         size_t, Thing const>(this Thing const&&, DMeta, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::Duplex,        size_t, Thing const>(this Thing const&&, DMeta, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::Here,          size_t, Thing const>(this Thing const&&, DMeta, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::Everywhere,    size_t, Thing const>(this Thing const&&, DMeta, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, DMeta, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, DMeta, Neat const&, size_t&&) -> Part const*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::Below,         size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::Above,         size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::Duplex,        size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::Here,          size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::Everywhere,    size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::HereAndAbove,  size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::HereAndBelow,  size_t, Thing>(this Thing&&, Neat const&, size_t&&) -> Part*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::Below,         size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::Above,         size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::Duplex,        size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::Here,          size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::Everywhere,    size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartExt<Part, Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, Neat const&, size_t&&) -> Part const*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::Below,         size_t, Thing>(this Thing&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::Above,         size_t, Thing>(this Thing&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::Duplex,        size_t, Thing>(this Thing&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::Here,          size_t, Thing>(this Thing&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::Everywhere,    size_t, Thing>(this Thing&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::HereAndAbove,  size_t, Thing>(this Thing&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::HereAndBelow,  size_t, Thing>(this Thing&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::Below,         size_t, Thing const>(this Thing const&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::Above,         size_t, Thing const>(this Thing const&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::Duplex,        size_t, Thing const>(this Thing const&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::Here,          size_t, Thing const>(this Thing const&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::Everywhere,    size_t, Thing const>(this Thing const&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, DMeta, Neat const&, Neat const&, size_t&&) -> Part const*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::Below,         size_t, Thing>(this Thing&&, Neat const&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::Above,         size_t, Thing>(this Thing&&, Neat const&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::Duplex,        size_t, Thing>(this Thing&&, Neat const&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::Here,          size_t, Thing>(this Thing&&, Neat const&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::Everywhere,    size_t, Thing>(this Thing&&, Neat const&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::HereAndAbove,  size_t, Thing>(this Thing&&, Neat const&, Neat const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::HereAndBelow,  size_t, Thing>(this Thing&&, Neat const&, Neat const&, size_t&&) -> Part*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::Below,         size_t, Thing const>(this Thing const&&, Neat const&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::Above,         size_t, Thing const>(this Thing const&&, Neat const&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::Duplex,        size_t, Thing const>(this Thing const&&, Neat const&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::Here,          size_t, Thing const>(this Thing const&&, Neat const&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::Everywhere,    size_t, Thing const>(this Thing const&&, Neat const&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, Neat const&, Neat const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAuxExt<Part, Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, Neat const&, Neat const&, size_t&&) -> Part const*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Below,         size_t, Thing>(this Thing&&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Above,         size_t, Thing>(this Thing&&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Duplex,        size_t, Thing>(this Thing&&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Here,          size_t, Thing>(this Thing&&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Everywhere,    size_t, Thing>(this Thing&&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::HereAndAbove,  size_t, Thing>(this Thing&&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::HereAndBelow,  size_t, Thing>(this Thing&&, TMeta, size_t&&) -> Tag;

   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Below,         size_t, Thing const>(this Thing const&&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Above,         size_t, Thing const>(this Thing const&&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Duplex,        size_t, Thing const>(this Thing const&&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Here,          size_t, Thing const>(this Thing const&&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Everywhere,    size_t, Thing const>(this Thing const&&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, TMeta, size_t&&) -> Tag;

   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Below,         size_t, Thing>(this Thing&&, Neat const&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Above,         size_t, Thing>(this Thing&&, Neat const&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Duplex,        size_t, Thing>(this Thing&&, Neat const&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Here,          size_t, Thing>(this Thing&&, Neat const&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Everywhere,    size_t, Thing>(this Thing&&, Neat const&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::HereAndAbove,  size_t, Thing>(this Thing&&, Neat const&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::HereAndBelow,  size_t, Thing>(this Thing&&, Neat const&, TMeta, size_t&&) -> Tag;

   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Below,         size_t, Thing const>(this Thing const&&, Neat const&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Above,         size_t, Thing const>(this Thing const&&, Neat const&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Duplex,        size_t, Thing const>(this Thing const&&, Neat const&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Here,          size_t, Thing const>(this Thing const&&, Neat const&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Everywhere,    size_t, Thing const>(this Thing const&&, Neat const&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, Neat const&, TMeta, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, Neat const&, TMeta, size_t&&) -> Tag;

   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Below,         Thing>(this Thing&&, DMeta) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Above,         Thing>(this Thing&&, DMeta) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Duplex,        Thing>(this Thing&&, DMeta) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Here,          Thing>(this Thing&&, DMeta) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Everywhere,    Thing>(this Thing&&, DMeta) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::HereAndAbove,  Thing>(this Thing&&, DMeta) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::HereAndBelow,  Thing>(this Thing&&, DMeta) -> TMany<Part*>;

   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Below,         Thing const>(this Thing const&&, DMeta) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Above,         Thing const>(this Thing const&&, DMeta) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Duplex,        Thing const>(this Thing const&&, DMeta) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Here,          Thing const>(this Thing const&&, DMeta) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Everywhere,    Thing const>(this Thing const&&, DMeta) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::HereAndAbove,  Thing const>(this Thing const&&, DMeta) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::HereAndBelow,  Thing const>(this Thing const&&, DMeta) -> TMany<Part const*>;

   /*
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::Below,         Thing>(this Thing&&, DMeta, Many const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::Above,         Thing>(this Thing&&, DMeta, Many const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::Duplex,        Thing>(this Thing&&, DMeta, Many const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::Here,          Thing>(this Thing&&, DMeta, Many const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::Everywhere,    Thing>(this Thing&&, DMeta, Many const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::HereAndAbove,  Thing>(this Thing&&, DMeta, Many const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::HereAndBelow,  Thing>(this Thing&&, DMeta, Many const&) -> TMany<Part*>;

   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::Below,         Thing const>(this Thing const&&, DMeta, Many const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::Above,         Thing const>(this Thing const&&, DMeta, Many const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::Duplex,        Thing const>(this Thing const&&, DMeta, Many const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::Here,          Thing const>(this Thing const&&, DMeta, Many const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::Everywhere,    Thing const>(this Thing const&&, DMeta, Many const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::HereAndAbove,  Thing const>(this Thing const&&, DMeta, Many const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Seek::HereAndBelow,  Thing const>(this Thing const&&, DMeta, Many const&) -> TMany<Part const*>;

   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::Below,         Thing>(this Thing&&, Many const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::Above,         Thing>(this Thing&&, Many const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::Duplex,        Thing>(this Thing&&, Many const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::Here,          Thing>(this Thing&&, Many const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::Everywhere,    Thing>(this Thing&&, Many const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::HereAndAbove,  Thing>(this Thing&&, Many const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::HereAndBelow,  Thing>(this Thing&&, Many const&) -> TMany<Part*>;

   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::Below,         Thing const>(this Thing const&&, Many const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::Above,         Thing const>(this Thing const&&, Many const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::Duplex,        Thing const>(this Thing const&&, Many const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::Here,          Thing const>(this Thing const&&, Many const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::Everywhere,    Thing const>(this Thing const&&, Many const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::HereAndAbove,  Thing const>(this Thing const&&, Many const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherPartsExt<Part, Seek::HereAndBelow,  Thing const>(this Thing const&&, Many const&) -> TMany<Part const*>;
*/
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Below,         Thing>(this Thing&&, TMeta) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Above,         Thing>(this Thing&&, TMeta) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Duplex,        Thing>(this Thing&&, TMeta) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Here,          Thing>(this Thing&&, TMeta) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Everywhere,    Thing>(this Thing&&, TMeta) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::HereAndAbove,  Thing>(this Thing&&, TMeta) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::HereAndBelow,  Thing>(this Thing&&, TMeta) -> TagList;

   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Below,         Thing const>(this Thing const&&, TMeta) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Above,         Thing const>(this Thing const&&, TMeta) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Duplex,        Thing const>(this Thing const&&, TMeta) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Here,          Thing const>(this Thing const&&, TMeta) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Everywhere,    Thing const>(this Thing const&&, TMeta) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::HereAndAbove,  Thing const>(this Thing const&&, TMeta) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::HereAndBelow,  Thing const>(this Thing const&&, TMeta) -> TagList;

#if LANGULUS_FEATURE(MANAGED_REFLECTION)
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Below,         size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Above,         size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Duplex,        size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Here,          size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Everywhere,    size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::HereAndAbove,  size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::HereAndBelow,  size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Part*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Below,         size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Above,         size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Duplex,        size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Here,          size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::Everywhere,    size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPart<Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Part const*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Below,         size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Above,         size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Duplex,        size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Here,          size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Everywhere,    size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::HereAndAbove,  size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Part*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::HereAndBelow,  size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Part*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Below,         size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Above,         size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Duplex,        size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Here,          size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::Everywhere,    size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Part const*;
   template LANGULUS_EXPORT() auto SeekInterface::SeekPartAux<Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Part const*;

   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Below,         size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Above,         size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Duplex,        size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Here,          size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Everywhere,    size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::HereAndAbove,  size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::HereAndBelow,  size_t, Thing>(this Thing&&, Token const&, size_t&&) -> Tag;

   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Below,         size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Above,         size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Duplex,        size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Here,          size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::Everywhere,    size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTag<Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, Token const&, size_t&&) -> Tag;

   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Below,         size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Above,         size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Duplex,        size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Here,          size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Everywhere,    size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::HereAndAbove,  size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::HereAndBelow,  size_t, Thing>(this Thing&&, Neat const&, Token const&, size_t&&) -> Tag;

   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Below,         size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Above,         size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Duplex,        size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Here,          size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::Everywhere,    size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::HereAndAbove,  size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Tag;
   template LANGULUS_EXPORT() auto SeekInterface::SeekTagAux<Seek::HereAndBelow,  size_t, Thing const>(this Thing const&&, Neat const&, Token const&, size_t&&) -> Tag;

   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Below,         Thing>(this Thing&&, Token const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Above,         Thing>(this Thing&&, Token const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Duplex,        Thing>(this Thing&&, Token const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Here,          Thing>(this Thing&&, Token const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Everywhere,    Thing>(this Thing&&, Token const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::HereAndAbove,  Thing>(this Thing&&, Token const&) -> TMany<Part*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::HereAndBelow,  Thing>(this Thing&&, Token const&) -> TMany<Part*>;

   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Below,         Thing const>(this Thing const&&, Token const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Above,         Thing const>(this Thing const&&, Token const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Duplex,        Thing const>(this Thing const&&, Token const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Here,          Thing const>(this Thing const&&, Token const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::Everywhere,    Thing const>(this Thing const&&, Token const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::HereAndAbove,  Thing const>(this Thing const&&, Token const&) -> TMany<Part const*>;
   template LANGULUS_EXPORT() auto SeekInterface::GatherParts<Seek::HereAndBelow,  Thing const>(this Thing const&&, Token const&) -> TMany<Part const*>;

   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Below,         Thing>(this Thing&&, Token const&) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Above,         Thing>(this Thing&&, Token const&) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Duplex,        Thing>(this Thing&&, Token const&) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Here,          Thing>(this Thing&&, Token const&) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Everywhere,    Thing>(this Thing&&, Token const&) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::HereAndAbove,  Thing>(this Thing&&, Token const&) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::HereAndBelow,  Thing>(this Thing&&, Token const&) -> TagList;

   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Below,         Thing const>(this Thing const&&, Token const&) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Above,         Thing const>(this Thing const&&, Token const&) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Duplex,        Thing const>(this Thing const&&, Token const&) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Here,          Thing const>(this Thing const&&, Token const&) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::Everywhere,    Thing const>(this Thing const&&, Token const&) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::HereAndAbove,  Thing const>(this Thing const&&, Token const&) -> TagList;
   template LANGULUS_EXPORT() auto SeekInterface::GatherTags<Seek::HereAndBelow,  Thing const>(this Thing const&&, Token const&) -> TagList;
#endif
}