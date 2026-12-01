/*
 * Copyright (C) 2025 PINGGY TECHNOLOGY PRIVATE LIMITED
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "SharedPtr.hh"


namespace pinggy {

tUint64              SharedObject::gAllocationCount = 0;
tUint64              SharedObject::gDeallocationCount = 0;
tUint8               SharedObject::gCurrentVisitId = INITIAL_MEMORY_DUMP_VISIT_ID;
SharedObject        *SharedObject::gRegistryHead = nullptr;

void
SharedObject::incrementAllocationCount()
{
    gAllocationCount++;
}

void
SharedObject::incrementDeallocationCount()
{
    gDeallocationCount++;
}

void
SharedObject::registryInsert(SharedObject *obj)
{
    obj->mRegPrev = nullptr;
    obj->mRegNext = gRegistryHead;
    if (gRegistryHead)
        gRegistryHead->mRegPrev = obj;
    gRegistryHead = obj;
}

void
SharedObject::registryRemove(SharedObject *obj)
{
    if (obj->mRegPrev)
        obj->mRegPrev->mRegNext = obj->mRegNext;
    else
        gRegistryHead = obj->mRegNext;
    if (obj->mRegNext)
        obj->mRegNext->mRegPrev = obj->mRegPrev;
    obj->mRegPrev = nullptr;
    obj->mRegNext = nullptr;
}

tUint64
SharedObject::GetLiveObjectCount()
{
    tUint64 count = 0;
    for (SharedObject *obj = gRegistryHead; obj != nullptr; obj = obj->mRegNext)
        ++count;
    return count;
}

void
SharedObject::DumpAllocationRegistry(std::ostream &os)
{
    tUint64 totalLive = 0;
    os << "{\"objects\":[";
    for (SharedObject *obj = gRegistryHead; obj != nullptr; obj = obj->mRegNext) {
        if (totalLive)
            os << ",";
        if (!obj->IsMemoryDumpingAllowed()) {
            os << "\"<already accounted (" << static_cast<const void*>(obj) << ")>\"";
        } else {
            os << "{\"type\":\"shared_ptr<" << obj->MemberClsName()
               << "(" << static_cast<const void*>(obj) << ")>\",\"content\":";
            obj->DumpMemory(os);
            os << "}";
        }
        ++totalLive;
    }
    os << "],\"totalLive\":" << totalLive << "}";
}

bool
SharedObject::IsMemoryDumpingAllowed()
{
    if (gCurrentVisitId == mDumpId)
        return false;
    mDumpId = gCurrentVisitId;
    return true;
}

tUint64
SharedObject::GetAllocationCount()
{
    return gAllocationCount;
}

tUint64
SharedObject::GetDeallocationCount()
{
    return gDeallocationCount;
}

void
SharedObject::InitiateNextMemoryDumpVisit()
{
    gCurrentVisitId += 1;
}

}
