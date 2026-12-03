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

#ifndef __SRC_CPP_PUBLIC_SDK_SDKCONFIG_HH__
#define __SRC_CPP_PUBLIC_SDK_SDKCONFIG_HH__

#include <utils/Utils.hh>
#include <vector>
#include <utils/TunnelCommon.hh>
#include <platform/Time.hh>

namespace sdk
{

class Sdk;

DeclareStructWithSharedPtr(HeaderMod);
DeclareStructWithSharedPtr(UserPass);
DeclareStructWithSharedPtr(SDKConfig);
DeclareStructWithSharedPtr(SdkForwarding);

struct SdkForwarding: virtual public pinggy::SharedObject
{
    SdkForwarding()
                                { }

    virtual
    ~SdkForwarding()
                                { }

    TunnelMode                  mode;
    tPort                       bindingPort;
    tString                     bindingDomain;
    tString                     bindingUrl;
    tPort                       fwdToPort;
    tString                     fwdToHost;
    tString                     forwardingUrl;
    bool                        localServerTls = false;

    tString                     origForwardTo;
    tString                     origBindingUrl;
    tString                     origForwardingType;
    bool                        newFlag = true;

    SdkForwardingPtr
    Clone();

    DefineMandatoryClassFunctionsWOSuper(SdkForwarding);
};
DefineMakeSharedPtr(SdkForwarding);

struct SDKConfig: virtual public pinggy::SharedObject
{
    SDKConfig();


    tString
    GetToken()                  { return token; }

    // tString
    // GetMode();

    // tString
    // GetUdpMode();

    tString
    GetServerAddress()          { return serverAddress ? serverAddress->GetSockAddrString(): ""; }

    // tString
    // GetTcpForwardTo()           { return tcpForwardTo ? tcpForwardTo->ToString() : ""; }

    // tString
    // GetUdpForwardTo()           { return udpForwardTo ? udpForwardTo->ToString() : ""; }

    bool
    IsForce()                   { return force; }

    bool
    IsAdvancedParsing()         { return advancedParsing; }

    bool
    IsSsl()                     { return ssl; }

    tString
    GetSniServerName()          { return sniServerName; }

    bool
    IsInsecure()                { return insecure; }

    bool
    IsAutoReconnect()           { return autoReconnect; }

    tUint16
    GetMaxReconnectAttempts()   { return maxReconnectAttempts; }

    tUint16
    GetAutoReconnectInterval()  { return autoReconnectInterval; }

    tDuration
    GetConnectTimeout()         { return connectTimeout; } //bounds TCP connect + TLS handshake

    tDuration
    GetEstablishTimeout()       { return establishTimeout; } //bounds session init + auth + primary forwarding

    tString //json
    GetForwardings();

    //============

    const tString
    GetHeaderManipulations();

    const tString
    GetBasicAuths();

    const tString
    GetBearerTokenAuths();

    const tString
    GetIpWhiteList();

    bool
    IsReverseProxy()
                                { return reverseProxy; }

    bool
    IsXForwardedFor()
                                { return xForwardedFor; }

    bool
    IsHttpsOnly()
                                { return httpsOnly; }

    bool
    IsOriginalRequestUrl()
                                { return originalRequestUrl; }

    bool
    IsAllowPreflight()
                                { return allowPreflight; }

    bool
    IsNoReverseProxy()
                                { return !reverseProxy; }

    const tString &
    GetLocalServerTls()
                                { return localServerTls; }


    bool
    IsWebDebug()                { return webDebug; }

    tString
    GetWebDebugAddr()           { return webDebugBindAddr; }

    tString
    GetHaProxy()                { return haProxyVersion; }

    //======

    void
    SetToken(tString token)     { isAllowed(); this->token = token; }

    void
    SetServerAddress(UrlPtr serverAddress)
                                { isAllowed(); this->serverAddress = serverAddress; }

    void
    SetForce(bool force)        { isAllowed(); this->force = force; }

    void
    SetAdvancedParsing(bool advancedParsing)
                                { isAllowed(); this->advancedParsing = advancedParsing; }

    void
    SetSsl(bool ssl)            { isAllowed(); this->ssl = ssl; }

    void
    SetSniServerName(tString sniServerName)
                                { isAllowed(); this->sniServerName = sniServerName; }

    void
    SetInsecure(bool insecure)  { isAllowed(); this->insecure = insecure; }

    void
    SetAutoReconnect(bool autoReconnect)
                                { isAllowed(); this->autoReconnect = autoReconnect; }

    void
    SetMaxReconnectAttempts(tUint16 maxReconnectAttempts)
                                { isAllowed(); this->maxReconnectAttempts = maxReconnectAttempts; }

    void
    SetAutoReconnectInterval(tUint16 autoReconnectInterval)
                                { isAllowed(); this->autoReconnectInterval = autoReconnectInterval > 1 ? autoReconnectInterval : 1; }

    void
    SetConnectTimeout(tDuration connectTimeout)
                                { isAllowed(); this->connectTimeout = connectTimeout; }

    void
    SetEstablishTimeout(tDuration establishTimeout)
                                { isAllowed(); this->establishTimeout = establishTimeout; }

    void
    AddForwarding(tString forwardingType, tString bindingUrl, tString forwardTo);

    void
    AddForwarding(tString forwardTo);

    void
    SetForwarding(tString forwardings);

    void
    ResetForwardings()          { sdkForwardingList.clear(); }
    //===============

    void
    SetHeaderManipulations(tString val);

    void
    SetBasicAuths(tString val);

    void
    SetBearerTokenAuths(tString val);

    void
    SetIpWhiteList(tString val);

    void
    SetReverseProxy(bool val)
                                { reverseProxy = val; }

    void
    SetXForwardedFor(bool val)
                                { xForwardedFor = val; }

    void
    SetHttpsOnly(bool val)
                                { httpsOnly = val; }

    void
    SetOriginalRequestUrl(bool val)
                                { originalRequestUrl = val; }

    void
    SetAllowPreflight(bool val)
                                { allowPreflight = val; }

    void
    SetNoReverseProxy(bool val)
                                { reverseProxy = !val; }

    void
    SetLocalServerTls(tString val)
                                { localServerTls = val; }

    void
    SetWebDebug(bool val)       { webDebug = val; }

    void
    SetWebDebugAddr(tString bindAddr)
                                { webDebugBindAddr = bindAddr; webDebug = !bindAddr.empty(); }

    void
    SetHaProxy(tString version = "");

    //===================

    void
    SetArguments(tString args);

    const tString
    GetArguments();

    void
    SetGlobalConfig(tString args);

    DefineMandatoryClassFunctionsWOSuper(SDKConfig);

private:
    friend class Sdk;

    //The token and any other parameters as well.
    tString                     token;

    // Pinggy server address. It is supposed to be a.pinggy.io or regional server as well.
    UrlPtr                      serverAddress;

    //force login. It add `force` as user name
    bool                        force;

    //Whether if we want to run advancedparsing for http.
    // disabling this would disable webdebugger as well.
    bool                        advancedParsing;

    //Enable it if you wants to connect with server using
    // encrypted ssl channel or not. Most of the production
    // production server does not support plaintext connection.
    // enable it all the times.
    bool                        ssl;

    //this needs to set to a.pinggy.io. Some test server may
    // accept values different than a.pinggy.io.
    tString                     sniServerName;

    tString                     haProxyVersion;

    bool                        insecure;

    bool                        autoReconnect;
    tUint16                     maxReconnectAttempts;
    tUint16                     autoReconnectInterval;
    tDuration                   connectTimeout;
    tDuration                   establishTimeout;

    //Other argument options
    std::vector<HeaderModPtr>   headerManipulations;
    std::vector<UserPassPtr>    basicAuths;
    std::vector<tString>        bearerTokenAuths;
    std::vector<tString>        ipWhiteList;
    bool                        reverseProxy;
    bool                        xForwardedFor;
    bool                        httpsOnly;
    bool                        originalRequestUrl;
    bool                        allowPreflight;
    tString                     localServerTls;
    std::vector<SdkForwardingPtr>
                                sdkForwardingList;

    bool                        webDebug = false;
    tString                     webDebugBindAddr = "localhost:0";

    void
    parseHaProxy(tString version);

    void
    isAllowed()                 { }

    void
    validate();

    tString
    getUser();

    void
    resetArguments();

    SDKConfigPtr
    clone();

    static SdkForwardingPtr
    parseForwarding(tString forwardingType, tString bindingUrl, tString forwardTo); // this will be use full later.

    static SdkForwardingPtr
    parseForwarding(tString forwardTo); // this will be use full later.
};
DefineMakeSharedPtr(SDKConfig);

} // namespace sdk


#endif // __SRC_CPP_PUBLIC_SDK_SDKCONFIG_HH__
