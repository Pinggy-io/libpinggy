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


#include "ConnectionProperties.hh"




std::ostream &
operator<<(std::ostream &os, net::tConnType &connType)
{
    os << "ConnType{";
    os << "HandlerType: " << connType.HandlerType << ", ";
    os << "SourceType: " << connType.SourceType << ", ";
    os << "ContentType: " << connType.ContentType << ", ";
    os << "ProtocolType: " << connType.ProtocolType << ", ";
    os << "Raw: " << connType.Raw;
    os << "}";
    return os;
}
