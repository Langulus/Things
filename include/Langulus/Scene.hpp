/// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Thing.hpp"

namespace Langulus::Things {
   LANGULUS_API(THINGS) Many ExecuteIn(Thing&, const Flow::Code&);
   LANGULUS_API(THINGS) void Populate(Thing&, const Many& members);
   LANGULUS_API(THINGS) void LoadScene(Thing&, const Path&);
}
