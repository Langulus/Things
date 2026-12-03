/// SPDX-License-Identifier: GPL-3.0-or-later
#include <Langulus/Scene.hpp>
#include <Langulus/CppAPI/IO.hpp>

namespace Langulus::Things {
   static Many ExecuteParsed(Thing& owner, const Many& code) {
      Many output;
      bool skip = false;
      LglsAssert(Flow::Execute(code, &owner, output, false, skip), "Flow command failed", ": ", code);
      return output;
   }

   Many ExecuteIn(Thing& owner, const Flow::Code& script) {
      return ExecuteParsed(owner, script.Parse(false));
   }

   void Populate(Thing& owner, const Many& members) {
      if (members.IsDeep()) {
         members.ForEach([&](const Many& group) { Populate(owner, group); });
         return;
      }
      const auto count = members.ForEach(
         [&](const Tag& tag) { owner.AddTag(tag); },
         [&](const Recipe& recipe) {
            if (recipe.GetTarget() == MetaDataOf<Thing>())
               Populate(**owner.CreateChild(), recipe.GetDescriptor());
            else {
               auto parts = owner.CreatePartToken(recipe.GetTarget().GetName(), Absorb, recipe.GetDescriptor());
               LglsAssert(parts.GetCount() == 1, "Could not create scene part", ": ", recipe);
            }
         },
         [&](const Flow::Code& binding) {
            const auto code = binding.Parse(false);
            auto selected = ExecuteParsed(owner, code);
            if (code.Is<Verb>() and code.As<Verb>().IsVerb<Verbs::Select>()) {
               LglsAssert(selected.Is<Part*>() and selected.GetCount() == 1, "Expected one selected scene part");
               owner.AddPart(selected.As<Part*>());
            }
         });
      LglsAssert(count == members.GetCount(), "Unsupported scene member", ": ", members);
   }

   void LoadScene(Thing& owner, const Path& path) {
      auto file = owner.GetRuntime()->GetFile(path);
      LglsAssert(file and file->Exists(), "Scene file not found", ": ", path);
      std::string source(file->GetBytesize(), '\0');
      auto reader = file->NewReader();
      for (size_t read = 0; read < source.size();) {
         auto bytes = Bytes::FromBytes(source.data() + read, source.size() - read);
         const auto n = reader->Read(bytes);
         LglsAssert(n and n <= source.size() - read, "Incomplete scene file", ": ", path);
         read += n;
      }
      const auto parsed = Flow::Code{Text{source}}.Parse();
      LglsAssert(parsed.GetCount() == 1 and parsed.Is<Recipe>()
         and parsed.As<Recipe>().GetTarget() == MetaDataOf<Thing>(), "Expected a root Thing", ": ", path);
      Populate(owner, parsed.As<Recipe>().GetDescriptor());
   }
}
