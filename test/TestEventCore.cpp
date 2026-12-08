#include <Langulus/CppAPI/Input.hpp>
#include <Langulus/EventCore.hpp>
#include <Langulus/SerializeText.hpp>
#include <Langulus/Testing.hpp>

LANGULUS_DEFINE_TAG(CoreEventProbe, "Generic event test");

TEST_CASE("Generic input event without built-in keys") {
   using namespace Langulus;
   const auto type = MetaTagOf<Tags::CoreEventProbe>();
   const auto event = Event::From(type, EventState::Begin, 42);
   REQUIRE(event.GetEvent() == type);
   REQUIRE(event.GetEventState() == EventState::Begin);
   REQUIRE(event.GetPayload().As<int>() == 42);
   Text serialized;
   REQUIRE(Serialize(event, serialized));
   REQUIRE(serialized == "coreeventprobe(EventState::Begin, 42)");
}
