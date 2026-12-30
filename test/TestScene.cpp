/// SPDX-License-Identifier: GPL-3.0-or-later
#include "Common.hpp"
#include <Langulus/Scene.hpp>

TEST_CASE("Scene bindings select a named Thing, not the first Thing with a name") {
   Ref<Thing> icon, button, second, assets, panel;
   TestUnit1 previous;
   auto root = Thing::Root();
   assets = root.CreateChild();
   icon = assets->CreateChild(Tags::Name{Text{"icon"}});
   panel = root.CreateChild(Tags::Name{Text{"panel"}});
   button = panel->CreateChild(Tags::Name{Text{"button"}});
   Things::Populate(**icon, Many {Recipe::For<TestUnit1>()});
   auto image = icon->GetPartMeta(MetaDataOf<TestUnit1>());
   REQUIRE(image);
   button->AddPart(&previous);
   using Things::ExecuteIn;
   REQUIRE(ExecuteIn(root, Code{"#button"}).As<Thing*>() == *button);
   REQUIRE(ExecuteIn(**panel, Code{"#icon.TestUnit1"}).As<Part*>() == image);
   ExecuteIn(root, Code{"#button = #icon.TestUnit1"});
   CHECK(button->GetPartMeta(MetaDataOf<TestUnit1>()) == image);
   CHECK(button->GetParts().GetCount() == 1);
   ExecuteIn(root, Code{"#panel = count(7)"});
   REQUIRE(panel->HasTags(MetaTagOf<Tags::Count>()) == 1);
   ExecuteIn(root, Code{"#panel ~ count(7)"});
   CHECK(panel->HasTags(MetaTagOf<Tags::Count>()) == 0);
   REQUIRE_THROWS(ExecuteIn(root, Code{"#absent.TestUnit1"}));
   auto prototype = Code{"Thing(data(Thing({#icon.TestUnit1})))"}.Parse();
   Things::Populate(**button, prototype.As<Recipe>().GetDescriptor());
   ExecuteIn(root, Code{"#panel create*2 (#button.data)"});
   REQUIRE(panel->GetChildren().GetCount() == 3);
   CHECK(ExecuteIn(root, Code{"#panel.Thing"}).GetCount() == 3);
   CHECK(panel->GetChild(1) != panel->GetChild(2));
   CHECK(panel->GetChild(1)->GetPartMeta(MetaDataOf<TestUnit1>()) == image);
   CHECK(panel->GetChild(2)->GetPartMeta(MetaDataOf<TestUnit1>()) == image);
   REQUIRE(icon->RemovePart(image) == 1);
   CHECK(image->Is<TestUnit1>());
   CHECK(image->GetOwners().GetCount() == 3);
   second = assets->CreateChild(Tags::Name{Text{"icon"}});
   REQUIRE_THROWS(ExecuteIn(root, Code{"#icon"}));
}
