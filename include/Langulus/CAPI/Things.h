/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef LANGULUS_CAPI_THINGS_H
#define LANGULUS_CAPI_THINGS_H

#include <stdbool.h>
#include <stddef.h>
#include <Langulus/CAPI/Export.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize before using this API. Handles borrow framework objects and
   must not be freed by the caller. Exit invalidates the hierarchy handles. */
LANGULUS_CAPI void* LangulusInit(void);
LANGULUS_CAPI void* LangulusRoot(void);
LANGULUS_CAPI void LangulusExit(void);

/* A null Thing selects the root. Delta time is in units of
   10^(3 * time_level) seconds; accepted levels are -3 through 0. */
LANGULUS_CAPI bool LangulusUpdate(void* thing, int delta_time, int time_level);
LANGULUS_CAPI void LangulusDumpHierarchy(void);

/* Names and descriptors are byte spans. To omit a descriptor pass NULL, 0. */
LANGULUS_CAPI void* LangulusLoadMod(void* thing, const void* name, int name_size, const void* desc, int desc_size);
LANGULUS_CAPI void* LangulusCreateThing(void* thing, const void* desc, int desc_size);
LANGULUS_CAPI void* LangulusCreatePart(void* thing, const void* name, int name_size, const void* desc, int desc_size);

/* A null economy selects the first economy module in the root runtime. */
LANGULUS_CAPI void* LangulusEconomy(void);
LANGULUS_CAPI void* LangulusResource(void* economy, const void* name, int name_size);
LANGULUS_CAPI void* LangulusConverter(void* economy, const void* name, int name_size);

LANGULUS_CAPI int LangulusResourceQuantity(void* resource);
LANGULUS_CAPI int LangulusResourceQuantityLocal(void* resource, float x, float y, float radius);
LANGULUS_CAPI int LangulusResourceInstanceCount(void* resource);
LANGULUS_CAPI int LangulusResourceInstanceCountLocal(void* resource, float x, float y, float radius);
LANGULUS_CAPI float LangulusResourceSupply(void* resource);
LANGULUS_CAPI float LangulusResourceSupplyLocal(void* resource, float x, float y, float radius);
LANGULUS_CAPI float LangulusResourceDemand(void* resource);
LANGULUS_CAPI float LangulusResourceDemandLocal(void* resource, float x, float y, float radius);
LANGULUS_CAPI float LangulusResourceConsumption(void* resource);
LANGULUS_CAPI float LangulusResourceConsumptionLocal(void* resource, float x, float y, float radius);
LANGULUS_CAPI void* LangulusResourceInstance(void* resource, float x, float y);
LANGULUS_CAPI void* LangulusConverterInstance(void* converter, float x, float y);

/* Reserved exports: local instance enumeration is not yet implemented. */
LANGULUS_CAPI void** LangulusResourceInstancesLocalBegin(void* resource, float x, float y, float radius);
LANGULUS_CAPI void LangulusResourceInstancesLocalEnd(void** instances);
LANGULUS_CAPI void** LangulusConverterInstancesLocalBegin(void* converter, float x, float y, float radius);
LANGULUS_CAPI void LangulusConverterInstancesLocalEnd(void** instances);

#ifdef __cplusplus
}
#endif

#endif
