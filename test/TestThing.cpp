///                                                                           
/// Langulus::Things                                                          
/// Copyright (c) 2013 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "Common.hpp"
#include <Langulus/SerializeText.hpp>


#if LANGULUS_FEATURE(MANAGED_MEMORY)
TEST_CASE("Creating nested Things returns serializable child pointers") {
   Thing root;
   Verbs::Create create {Recipe::For<Thing>(
      Tags::Name {"Child"_txt},
      Recipe::For<Thing>(Tags::Name {"Grandchild"_txt})
   )};

   root.Create(create);

   REQUIRE(create.IsDone());
   REQUIRE(create.GetOutput().IsExact<Thing*>());
   REQUIRE(create.GetOutput().GetCount() == 1);
   auto child = create.GetOutput().As<Thing*>();
   REQUIRE(child == root.GetChild());
   REQUIRE(child->GetName() == "Child");
   REQUIRE(child->GetChild()->GetName() == "Grandchild");

   Text serialized;
   REQUIRE(Serialize(create.GetOutput(), serialized));
   REQUIRE(serialized == "#Child");
}
#endif


TEST_CASE_TEMPLATE("Testing Thing with different kinds of descriptors", TestType,
   /*Many,*/ Neat
) {
   static MemoryState memoryState;

   static_assert(CT::Complete<Things::Hierarchy>);
   static_assert(CT::Complete<Part>);
   static_assert(CT::Complete<Temporal>);
   static_assert(CT::Complete<Thing>);
   static_assert(CT::Complete<Runtime>);
   static_assert(CT::Deep<Things::Hierarchy>);

   WHEN("Creating a default Thing") {
      Thing root;

      REQUIRE(root.GetOwner() == nullptr);
      REQUIRE(root.GetRuntime() == nullptr);
      //REQUIRE(root.GetRuntime().IsPinned() == false);
      REQUIRE(root.GetFlow() == nullptr);
      //REQUIRE(root.GetFlow().IsPinned() == false);
      REQUIRE(root.RequiresRefresh() == false);
      REQUIRE(not root.GetChildren());
      REQUIRE(not root.GetParts());
      REQUIRE(not root.GetPartsMap());
      REQUIRE(not root.GetTags());
      REQUIRE(root.GetReferences() == 1);
   }

   WHEN("Creating a Thing with a parent") {
      Thing root;
      Thing child {&root};

      REQUIRE(root.GetOwner() == nullptr);
      REQUIRE(root.GetRuntime() == nullptr);
      //REQUIRE(root.GetRuntime().IsPinned() == false);
      REQUIRE(root.GetFlow() == nullptr);
      //REQUIRE(root.GetFlow().IsPinned() == false);
      REQUIRE(root.RequiresRefresh() == false);
      REQUIRE(root.GetChildren().GetCount() == 1);
      REQUIRE(root.GetChildren()[0] == &child);
      REQUIRE(not root.GetParts());
      REQUIRE(not root.GetPartsMap());
      REQUIRE(not root.GetTags());
      REQUIRE(root.GetReferences() == 2); // Owned once because it's on the stack, and once being referred as a parent from child

      REQUIRE(child.GetOwner() == &root);
      REQUIRE(child.GetRuntime() == nullptr);
      //REQUIRE(child.GetRuntime().IsPinned() == false);
      REQUIRE(child.GetFlow() == nullptr);
      //REQUIRE(child.GetFlow().IsPinned() == false);
      REQUIRE(child.RequiresRefresh() == false);
      REQUIRE(not child.GetChildren());
      REQUIRE(not child.GetParts());
      REQUIRE(not child.GetPartsMap());
      REQUIRE(not child.GetTags());
      REQUIRE(child.GetReferences() == 2); // Owned once because it's on the stack, and once being referred as a child from root
   }
   
   GIVEN("A root Thing") {
      // The hierarchy must be torn down before the allocation owners.
      Ref<Thing> child;
      Many part;
      Thing root;

      WHEN("Creating a runtime") {
         auto runtime = root.CreateRuntime();

         REQUIRE(root.GetRuntime() == runtime);
         //REQUIRE(root.GetRuntime().IsPinned() == true);
      }

      WHEN("Creating a temporal flow") {
         auto flow = root.CreateFlow();

         REQUIRE(root.GetFlow() == flow);
         //REQUIRE(root.GetFlow().IsPinned() == true);
      }

      WHEN("Creating an empty child") {
         child = root.CreateChild();

         REQUIRE(root.GetOwner() == nullptr);
         REQUIRE(root.GetRuntime() == nullptr);
         //REQUIRE(root.GetRuntime().IsPinned() == false);
         REQUIRE(root.GetFlow() == nullptr);
         //REQUIRE(root.GetFlow().IsPinned() == false);
         REQUIRE(root.RequiresRefresh() == false);
         REQUIRE(root.GetChildren().GetCount() == 1);
         REQUIRE(not root.GetParts());
         REQUIRE(not root.GetTags());
         REQUIRE(root.GetReferences() == 2); // Owned once because it's on the stack, and once being referred as a parent from child
         REQUIRE(child->GetReferences() == 2); // Owned once because it's in ref, and once being referred as a child from root

         auto child1 = root.GetChildren()[0];
         REQUIRE(child1 == child);
         REQUIRE(child1->GetOwner() == &root);
         REQUIRE(child1->GetRuntime() == root.GetRuntime());
         //REQUIRE(child1->GetRuntime().IsPinned() == false);
         REQUIRE(child1->GetFlow() == root.GetFlow());
         //REQUIRE(child1->GetFlow().IsPinned() == false);
         REQUIRE(child1->RequiresRefresh() == false);
         REQUIRE(not child1->GetChildren());
         REQUIRE(not child1->GetParts());
         REQUIRE(not child1->GetTags());
         REQUIRE(child1->GetReferences() == 2); // Owned once because it's in ref, and once being referred as a child from root

         REQUIRE(root.RemoveChild(*child) == 1);
         REQUIRE(not root.GetChildren());
         REQUIRE(not child->GetOwner());
         REQUIRE(child->GetReferences() == 1);
         REQUIRE(root.GetReferences() == 1);
      }

      WHEN("Adding an existing part") {
         TestUnit1 testUnit;
         auto added = root.AddPart(&testUnit);

         REQUIRE(added == 1);
         REQUIRE(root.GetOwner() == nullptr);
         REQUIRE(root.GetRuntime() == nullptr);
         //REQUIRE(root.GetRuntime().IsPinned() == false);
         REQUIRE(root.GetFlow() == nullptr);
         //REQUIRE(root.GetFlow().IsPinned() == false);
         REQUIRE(root.RequiresRefresh() == true);
         REQUIRE(root.GetChildren().IsEmpty());
         REQUIRE(root.GetParts().GetCount() == 1);
         REQUIRE(root.GetTags().IsEmpty());
         REQUIRE(root.GetReferences() == 2); // Owned once because it's on the stack, and once being referred as an owner of testUnit

         auto it = root.GetParts().begin();
         REQUIRE(it->GetType() == MetaOf<TestUnit1>());
         REQUIRE(*it == &testUnit);
         REQUIRE(it->GetOwners().GetCount() == 1);
         REQUIRE(it->GetOwners()[0] == &root);
         REQUIRE(it->GetReferences() == 3); // Owned once because it's on the stack, and TWICE being referred as a part of root, in its two internal maps mPartsList and mPartsAmbiguous
      }

      WHEN("Creating a new part") {
         part = root.CreatePart<TestUnit1>();

         REQUIRE(root.GetOwner() == nullptr);
         REQUIRE(root.GetRuntime() == nullptr);
         //REQUIRE(root.GetRuntime().IsPinned() == false);
         REQUIRE(root.GetFlow() == nullptr);
         //REQUIRE(root.GetFlow().IsPinned() == false);
         REQUIRE(root.RequiresRefresh() == true);
         REQUIRE(root.GetChildren().IsEmpty());
         REQUIRE(root.GetParts().GetCount() == 1);
         REQUIRE(root.GetTags().IsEmpty());
         REQUIRE(root.GetReferences() == 2); // Owned once because it's on the stack, and once being referred as an owner of part

         auto it = root.GetParts().begin();
         REQUIRE(it->GetType() == MetaOf<TestUnit1>());
         REQUIRE(*it == part.As<TestUnit1*>());

         // The result and the two root indexes each reference the part.
         REQUIRE(part.As<TestUnit1*>()->GetReferences() == 3);
         #if LANGULUS_FEATURE(MANAGED_MEMORY)
            REQUIRE(part.GetUses() == 3);
            auto allocation = Allocator::Find(part.As<TestUnit1*>());
            REQUIRE(allocation);
            REQUIRE(allocation->GetUses() == 3);
         #else
            // Only the result owns the allocation; the indexes reference the object.
            REQUIRE(part.GetUses() == 1);
         #endif
         REQUIRE(it->GetOwners().GetCount() == 1);
         REQUIRE(it->GetOwners()[0] == &root);
         REQUIRE(it->GetReferences() == 3);
      }

      WHEN("Adding a tag") {
         auto tag = root.AddTag(Tags::Count {666});

         REQUIRE(tag != nullptr);

         REQUIRE(root.GetOwner() == nullptr);
         REQUIRE(root.GetRuntime() == nullptr);
         //REQUIRE(root.GetRuntime().IsPinned() == false);
         REQUIRE(root.GetFlow() == nullptr);
         //REQUIRE(root.GetFlow().IsPinned() == false);
         REQUIRE(root.RequiresRefresh() == true);
         REQUIRE(not root.GetChildren());
         REQUIRE(not root.GetParts());
         REQUIRE(not root.GetPartsMap());
         REQUIRE(root.GetTags().GetCount() == 1);
         REQUIRE(root.GetReferences() == 1);

         auto it = root.GetTags().begin();
         REQUIRE(it->GetKey() == MetaTagOf<Tags::Count>());
         REQUIRE(it->GetVal().GetCount() == 1);
         REQUIRE(it->GetVal()[0] == Tags::Count {666});
         REQUIRE(&(it->GetVal()[0]) == tag);
      }

      WHEN("Set a name tag") {
         auto tag = root.AddTag(Tags::Name {"Dimo"_txt});

         REQUIRE(tag != nullptr);

         REQUIRE(root.GetOwner() == nullptr);
         REQUIRE(root.GetRuntime() == nullptr);
         //REQUIRE(root.GetRuntime().IsPinned() == false);
         REQUIRE(root.GetFlow() == nullptr);
         //REQUIRE(root.GetFlow().IsPinned() == false);
         REQUIRE(root.RequiresRefresh() == true);
         REQUIRE(not root.GetChildren());
         REQUIRE(not root.GetParts());
         REQUIRE(not root.GetPartsMap());
         REQUIRE(root.GetTags().GetCount() == 1);
         REQUIRE(root.GetName() == "Dimo");
         REQUIRE(root.GetReferences() == 1);

         auto it = root.GetTags().begin();
         REQUIRE(it->GetKey() == MetaOf<Tags::Name>());
         REQUIRE(it->GetVal().GetCount() == 1);
         REQUIRE(it->GetVal()[0] == Tags::Name {"Dimo"_txt});
         REQUIRE(&(it->GetVal()[0]) == tag);
      }
   }

   WHEN("Creating a Thing hierarchy repeatedly") {
      for (int repeat = 0; repeat != 10; ++repeat) {
         #if LANGULUS_FEATURE(MANAGED_MEMORY)
         TestType descriptor {
            Tags::Name {"Root"_txt},
            Recipe::For<Runtime>(),
            Recipe::For<Temporal>(),
            Recipe::For<TestUnit1>(),
            Recipe::For<TestUnit2>(),
            Recipe::For<Thing>(
               Tags::Name {"Child1"_txt},
               Recipe::For<TestUnit1>(),
               Recipe::For<TestUnit2>(),
               Recipe::For<Thing>(Tags::Name {"GrandChild1"_txt}),
               Recipe::For<Thing>(Tags::Name {"GrandChild2"_txt})
            ),
            Recipe::For<Thing>(Tags::Name {"Child2"_txt})
         };

         Thing root {Describe(descriptor)};
         #else
         // Declare owners before root, and descendants before their parents.
         Many rootPart1, rootPart2, childPart1, childPart2;
         Ref<Thing> grandchild1Owner, grandchild2Owner, child1Owner, child2Owner;
         Thing root {Describe(TestType {
            Tags::Name {"Root"_txt},
            Recipe::For<Runtime>(),
            Recipe::For<Temporal>()
         })};
         rootPart1 = root.CreatePart<TestUnit1>();
         rootPart2 = root.CreatePart<TestUnit2>();
         child1Owner = root.CreateChild(Tags::Name {"Child1"_txt});
         child2Owner = root.CreateChild(Tags::Name {"Child2"_txt});
         childPart1 = child1Owner->CreatePart<TestUnit1>();
         childPart2 = child1Owner->CreatePart<TestUnit2>();
         grandchild1Owner = child1Owner->CreateChild(Tags::Name {"GrandChild1"_txt});
         grandchild2Owner = child1Owner->CreateChild(Tags::Name {"GrandChild2"_txt});
         #endif

         REQUIRE(root.GetOwner() == nullptr);
         REQUIRE(root.GetRuntime() != nullptr);
         //REQUIRE(root.GetRuntime().IsPinned() == true);
         REQUIRE(root.GetFlow() != nullptr);
         //REQUIRE(root.GetFlow().IsPinned() == true);
         REQUIRE(root.RequiresRefresh() == true);
         REQUIRE(root.GetChildren().GetCount() == 2);
         REQUIRE(root.GetParts().GetCount() == 2);
         REQUIRE(root.GetTags().GetCount() == 1);
         REQUIRE(root.GetName() == "Root");
         // The stack root, its two children, and its two parts.
         REQUIRE(root.GetReferences() == 5);

         constexpr int extraChildReference = LANGULUS_FEATURE(MANAGED_MEMORY) ? 0 : 1;

         auto child1 = root.GetChildren()[0];
         REQUIRE(child1->GetOwner() == &root);
         REQUIRE(child1->GetRuntime() == root.GetRuntime());
         //REQUIRE(child1->GetRuntime().IsPinned() == false);
         REQUIRE(child1->GetFlow() == root.GetFlow());
         //REQUIRE(child1->GetFlow().IsPinned() == false);
         REQUIRE(child1->RequiresRefresh() == true);
         REQUIRE(child1->GetChildren().GetCount() == 2);
         REQUIRE(child1->GetParts().GetCount() == 2);
         REQUIRE(child1->GetTags().GetCount() == 1);
         REQUIRE(child1->GetName() == "Child1");

         // The parent's index, two parts, two children, and the unmanaged handle.
         REQUIRE(child1->GetReferences() == 5 + extraChildReference);

         auto child2 = root.GetChildren()[1];
         REQUIRE(child2->GetOwner() == &root);
         REQUIRE(child2->GetRuntime() == root.GetRuntime());
         //REQUIRE(child2->GetRuntime().IsPinned() == false);
         REQUIRE(child2->GetFlow() == root.GetFlow());
         //REQUIRE(child2->GetFlow().IsPinned() == false);
         REQUIRE(child2->RequiresRefresh() == true);
         REQUIRE(not child2->GetChildren());
         REQUIRE(not child2->GetParts());
         REQUIRE(child2->GetTags().GetCount() == 1);
         REQUIRE(child2->GetName() == "Child2");
         REQUIRE(child2->GetReferences() == 1 + extraChildReference);

         auto grandchild1 = child1->GetChildren()[0];
         REQUIRE(grandchild1->GetOwner() == child1);
         REQUIRE(grandchild1->GetRuntime() == root.GetRuntime());
         //REQUIRE(grandchild1->GetRuntime().IsPinned() == false);
         REQUIRE(grandchild1->GetFlow() == root.GetFlow());
         //REQUIRE(grandchild1->GetFlow().IsPinned() == false);
         REQUIRE(grandchild1->RequiresRefresh() == true);
         REQUIRE(not grandchild1->GetChildren());
         REQUIRE(not grandchild1->GetParts());
         REQUIRE(grandchild1->GetTags().GetCount() == 1);
         REQUIRE(grandchild1->GetName() == "GrandChild1");
         REQUIRE(grandchild1->GetReferences() == 1 + extraChildReference);

         auto grandchild2 = child1->GetChildren()[1];
         REQUIRE(grandchild2->GetOwner() == child1);
         REQUIRE(grandchild2->GetRuntime() == root.GetRuntime());
         //REQUIRE(grandchild2->GetRuntime().IsPinned() == false);
         REQUIRE(grandchild2->GetFlow() == root.GetFlow());
         //REQUIRE(grandchild2->GetFlow().IsPinned() == false);
         REQUIRE(grandchild2->RequiresRefresh() == true);
         REQUIRE(not grandchild2->GetChildren());
         REQUIRE(not grandchild2->GetParts());
         REQUIRE(grandchild2->GetTags().GetCount() == 1);
         REQUIRE(grandchild2->GetName() == "GrandChild2");
         REQUIRE(grandchild2->GetReferences() == 1 + extraChildReference);
      }
   }

   GIVEN("A complex hierarchy with runtime, flow, parts, and tags") {
      #if LANGULUS_FEATURE(MANAGED_MEMORY)
      TestType descriptor {
         Tags::Name {"Root"_txt},
         Recipe::For<Runtime>(),
         Recipe::For<Temporal>(),
         Recipe::For<TestUnit1>(),
         Recipe::For<TestUnit2>(),
         Recipe::For<Thing>(
            Tags::Name {"Child1"_txt},
            Recipe::For<TestUnit1>(),
            Recipe::For<TestUnit2>(),
            Recipe::For<Thing>(
               Tags::Name {"GrandChild1"_txt}
            ),
            Recipe::For<Thing>(
               Tags::Name {"GrandChild2"_txt}
            )
         ),
         Recipe::For<Thing>(
            Tags::Name {"Child2"_txt}
         ),
         Recipe::For<Thing>(
            Tags::Name {"Child2"_txt}
         )
      };

      Thing root {Describe(descriptor)};
      #else
      Many part1, part2;
      Ref<Thing> child1, child2, child3;
      Thing root {Describe(TestType {
         Tags::Name {"Root"_txt},
         Recipe::For<Runtime>(),
         Recipe::For<Temporal>()
      })};
      part1 = root.CreatePart<TestUnit1>();
      part2 = root.CreatePart<TestUnit2>();
      child1 = root.CreateChild(Tags::Name {"Child1"_txt});
      child2 = root.CreateChild(Tags::Name {"Child2"_txt});
      child3 = root.CreateChild(Tags::Name {"Child2"_txt});
      #endif

      WHEN("Getting a local child by index") {
         auto child = root.GetChild(0);
         auto child1 = root.GetChildren()[0];
         REQUIRE(child1 == child);
      }

      WHEN("Getting a local child by name tag") {
         auto child = root.GetNamedChild("Child2");
         auto child2 = root.GetChildren()[1];
         REQUIRE(child2 == child);
      }

      WHEN("Getting a local child by index and name tag") {
         auto child = root.GetNamedChild("Child2", 1);
         auto child3 = root.GetChildren()[2];
         REQUIRE(child3 == child);
      }

      WHEN("Get a local part by index") {
         // Hash algorithm changes might swap the order of these two    
         auto unit0 = root.GetPart(0);
         auto unit1 = root.GetPart(1);

         REQUIRE(unit0);
         REQUIRE(unit0->Is<TestUnit1>());
         REQUIRE(unit0 == root.GetPartsMap()[MetaOf<TestUnit1>()][0]);
         REQUIRE(unit1);
         REQUIRE(unit1->Is<TestUnit2>());
         REQUIRE(unit1 == root.GetPartsMap()[MetaOf<TestUnit2>()][0]);
      }

      WHEN("Get a local part by type and index") {
         auto part = root.GetPartMeta(MetaOf<TestUnit1>());

         REQUIRE(part);
         REQUIRE(part->Is<TestUnit1>());
         REQUIRE(part == root.GetPartsMap()[MetaOf<TestUnit1>()][0]);
      }

      WHEN("Removing a specific local part") {
         REQUIRE(MetaOf<TestUnit1>().GetReferencer());
         REQUIRE(root.GetParts().GetCount() == 2);
         auto unitmemory = root.GetPart(0);
         REQUIRE(unitmemory);
         #if LANGULUS_FEATURE(MANAGED_MEMORY)
            REQUIRE(unitmemory->GetReferences() == 2);
            auto allocation = Allocator::Find(unitmemory);
            REQUIRE(allocation);
            REQUIRE(allocation->GetUses() == 2); // Owned twice by Thing
         #else
            REQUIRE(unitmemory->GetReferences() == 3);
         #endif
         auto removed = root.RemovePart(unitmemory);
         REQUIRE(removed == 1);
         REQUIRE(root.GetParts().GetCount() == 1);
         #if LANGULUS_FEATURE(MANAGED_MEMORY)
            REQUIRE(nullptr == Allocator::Find(unitmemory));
         #else
            REQUIRE(unitmemory == part1.As<TestUnit1*>());
            REQUIRE_FALSE(unitmemory->GetOwners());
            REQUIRE(unitmemory->GetReferences() == 1);
         #endif
      }

      WHEN("Removing all local parts") {
         #if LANGULUS_FEATURE(MANAGED_MEMORY)
            auto unitmemory1 = root.GetPart(0);
            auto unitmemory2 = root.GetPart(1);
         #endif
         auto removed = root.RemoveParts();

         REQUIRE(removed == 2);
         REQUIRE(not root.GetParts());
         #if LANGULUS_FEATURE(MANAGED_MEMORY)
            REQUIRE(nullptr == Allocator::Find(unitmemory1));
            REQUIRE(nullptr == Allocator::Find(unitmemory2));
         #else
            REQUIRE(part1.As<TestUnit1*>()->GetReferences() == 1);
            REQUIRE(part2.As<TestUnit2*>()->GetReferences() == 1);
         #endif
      }

      /*WHEN("Replace local parts") {
         TestUnit2 replacement;
         auto replaced = root.ReplaceUnit(root.GetPart<TestUnit1>(), &replacement);

         REQUIRE(replaced == 1);
         REQUIRE(root.mPartsList.GetCount() == 2);
         REQUIRE(root.mPartsAmbiguous[MetaOf<TestUnit2>()].GetCount() == 2);
         REQUIRE(root.mPartsAmbiguous[MetaOf<TestUnit2>()].Contains(&replacement));
      }*/

      WHEN("Count available parts") {
         auto found = root.HasParts<TestUnit1>();

         REQUIRE(found == 1);
      }

      WHEN("Gather parts of a specific type") {
         auto found1 = root.GatherParts<TestUnit1>();

         REQUIRE(found1.GetCount() == 1);
      }

      /*WHEN("Seek a part by index") {
         auto part = root.SeekPart(0);
      }

      WHEN("Seek a part by type and index") {
         auto part = root.SeekPart<Part>(0);
      }

      WHEN("Get a static/part/dynamic tag by index") {
         auto child = root.GetTag(0);
      }

      WHEN("Get a static/part/dynamic tag by type and index") {
         auto child = root.GetTag<Tags::Name>();
      }

      WHEN("Seek a tag in the hierarchy by index") {
         auto tag = root.SeekTag(0);
      }

      WHEN("Seek a tag in the hierarchy by type index") {
         auto child = root.SeekTag<Tags::Name>();
      }*/
   }

   REQUIRE(memoryState.Assert());
   REQUIRE_FALSE(Allocator::CollectGarbage());
}