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


#ifndef __SRC_CPP_DEPENDENT_NET_CONNECTIONPROPERTIES_HH__
#define __SRC_CPP_DEPENDENT_NET_CONNECTIONPROPERTIES_HH__



#include <platform/platform.h>
#include <iostream>


#define COMMON_NET_CONNTYPE_DEFINED 1

namespace net
{

extern "C" {

typedef tUint8 tConnType_Handler;

typedef tUint8 tConnType_Src;

enum tConnType_Cnt : tUint8 { //5bit only
    ConnType_Cnt_Unknown,
    ConnType_Cnt_Rev1
};

typedef tUint8 tConnType_Prt;

union tConnType {
    struct {
        tUint8                  Enabled:1; // 1

        tUint8                  padding1:1; // 2

        tUint8                  HandlerType:2; // 4

        tUint8                  padding2:4; // 8

        tConnType_Src           SourceType:5; // 13

        tUint8                  padding5:3; // 16

        tConnType_Cnt           ContentType:5; // 21

        tUint8                  padding6:3; // 24

        tConnType_Prt           ProtocolType:4; //28

        tUint8                  padding7:4; //32

        tUint16                 padding8:16; //48
        // Flags { //reserve 16 bit
        tUint16                 Flag_NonAccountable:1;
        tUint16                 flagPadding:15; //decrease the number as we add flags
        //}; This section allocated for bollean flags. Do not use it for anything else.

    };
    tUint64                     Raw;
};

static_assert(sizeof(tConnType) == 8, "Size of tConnType must be 8 bytes");

} // extern "C"

} // namespace net



std::ostream&
operator<<(std::ostream &os, net::tConnType &connType);

#endif // __SRC_CPP_DEPENDENT_NET_CONNECTIONPROPERTIES_HH__
