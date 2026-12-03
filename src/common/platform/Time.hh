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


#ifndef __SRC_CPP_PUBLIC_COMMON_PLATFORM_TIME_HH__
#define __SRC_CPP_PUBLIC_COMMON_PLATFORM_TIME_HH__

#include "platform.h"

typedef uint64_t tDuration;
typedef uint64_t tTime;



#define GetCurrentTimeInSec() \
    (std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count())
#define GetCurrentTimeInMS() \
    (std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count())

//Pinggy works on millisecond scale only, primarily because of the poll, epoll's behavior. It is meaning less to use microsecond or nanosecond
#if 0
#define GetCurrentTimeInUS() \
    (std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch()).count())
#define GetCurrentTimeInNS() \
    (std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count())
#endif

#define  NANOSECOND         #ERROR "Nano second is not usable. use millisecond" // ((uint64_t)1)
#define  MICROSECOND        #ERROR "Micro second is not usable. use millisecond" //(1000*NANOSECOND)
#define  MILLISECOND        ((uint64_t)1) //(1000*MICROSECOND)
#define  SECOND             (1000*MILLISECOND)
#define  MINUTE             (60*SECOND)
#define  HOUR               (60*MINUTE)
#define  MILLIS_IN_SECOND   (1000L)
#define  MICROS_IN_MILLI    (1000L)
#define  NANOS_IN_MICRO     (1000L)
#define  NANOS_IN_MILLI     (NANOS_IN_MICRO * NANOS_IN_MICRO)

#endif // __SRC_CPP_PUBLIC_COMMON_PLATFORM_TIME_HH__