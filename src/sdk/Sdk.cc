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

#include "Sdk.hh"
#ifndef __WINDOWS_OS__
#include <poll/PinggyPollLinux.hh>
#endif
#include <poll/PinggyPollGeneric.hh>
#include <ChannelConnectionForwarder.hh>
#include <net/UdpConnection.hh>
#include <net/DummyConnection.hh>
#include <net/SslNetworkConnection.hh>
#include <thread>
#include <utils/Json.hh>
#include <utils/Semaphore.hh>
#include <platform/Defer.hh>
#include "SdkException.hh"

const char BASE_CERTIFICATE[] = \
"-----BEGIN CERTIFICATE-----\n"                                      \
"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\n" \
"-----END CERTIFICATE-----";


namespace sdk
{

tString NOTIFICATION_FD = "NOTIFICATION_FD";

// Tells the server connect apart from connects to local services.
const tString SERVER_CONNECT_TAG = "PINGGY_SERVER_CONNECT";

// Limit for TCP, TLS, session, authentication and primary forwarding together.
#define SDK_CONNECT_DEADLINE (30 * SECOND)

#define PINGGY_LIFE_CYCLE_FUNC
#define PINGGY_LIFE_CYCLE_WRAPPER_FUNC
#define PINGGY_ATTRIBUTE_FUNC

//Rules:
// 1. no private function should lock the lockAccess
// 2. Every life cycle function should lock the lockAccess even before starting
// 3. Every non-life cycle functions that needs to access session (direct or undirect)
//    needs lockAccess (unless same thread and running)

class ThreadLock : public pinggy::SharedObject
{
public:
    ThreadLock(SdkPtr sdk):
            sdk(sdk)
    {
        runningThreadId = sdk->runningThreadId;
        sdk->acquireAccessLock();
    }

    virtual
    ~ThreadLock()
    {
        sdk->runningThreadId = runningThreadId;
        sdk->releaseAccessLock();
    }

    DefineMandatoryFileLocalClassFunctionsWOSuper(ThreadLock);

private:
    SdkPtr                  sdk;
    std::thread::id         runningThreadId;
};
DefineMakeSharedPtr(ThreadLock);


Sdk::Sdk(SDKConfigPtr config, SdkEventHandlerPtr _eventHandler):
            running(false),
            sdkConfig(config),
            eventHandler(_eventHandler),
            semaphore(NewSemaphorePtr(1)),
            diffThreadSyncSemaphore(NewSemaphorePtr(0)),
            lastKeepAliveTickReceived(0),
            state(SdkState::Initial),
            reconnectCounter(0),
            usagesRunning(false),
            appHandlesNewChannel(false),
            reconnectMode(false)
{
    if (!config) {
        throw SdkException("Config not provided.");
    }
}

Sdk::~Sdk()
{
    cleanup();
}

bool PINGGY_LIFE_CYCLE_WRAPPER_FUNC
Sdk::Start(bool block)
{
    acquireAccessLock();
    DEFER(releaseAccessLock(););

    //==== Setup =========
    if (state == SdkState::Initial) // Make sure that SdkInitial is not set again
    {
        state = SdkState::Started;

        sdkConfig = sdkConfig->clone();
        sdkConfig->validate();

        reconnectMode = sdkConfig->autoReconnect;
        reconnectCounter = 0;

        initPollController();
        internalConnect();
    }

    // this function is supposed to return true in all the cases.

    bool ret = true;
    do {
        ret = resumeWithLock(__func__, -1);
    } while(block && ret && state < SdkState::Ended);

    return ret;
}

bool PINGGY_ATTRIBUTE_FUNC
Sdk::Stop(bool block)
{
    if (state == SdkState::Ended)
        return false;

    auto ret = false;
    {
        auto lock = LockIfDifferentThread();
        ret = stopWithLock();
    }
    if (!block)
        return ret;

    if (!ret || isSameThread())
        return ret;

    //TODO: Add blocking wait.

    return ret;
}

bool PINGGY_LIFE_CYCLE_FUNC
Sdk::ResumeTunnel(tInt32 timeout)
{
    acquireAccessLock();
    DEFER({releaseAccessLock();});

    auto success = resumeWithLock(__func__, timeout);
    return success;
}

std::vector<tString> PINGGY_ATTRIBUTE_FUNC
Sdk::GetUrls()
{
    if (state < SdkState::ForwardingSucceeded) {
        LOGE("Tunnel is not running");
        return {};
    }
    if (state >= SdkState::Stopped)
        return {};
    LOGT("Returning urls");
    return urls;
}

const tString& PINGGY_ATTRIBUTE_FUNC
Sdk::GetEndMessage()
{
    return lastError;
}

SdkEventHandlerPtr PINGGY_ATTRIBUTE_FUNC
Sdk::GetSdkEventHandler()
{
    return eventHandler;
}

// This function wait until running thread blocks
ThreadLockPtr
Sdk::LockIfDifferentThread()
{
    if (isSameThread()) { //it will never be same unless they are really same. We do not change running thread without lock
        LOGT("Same thread. not locking.", runningThreadId);
        return nullptr;
    }
    diffThreadMutex.lock();
    semaphore->Wait();
    DEFER({
        semaphore->Notify();
        diffThreadSyncSemaphore->Wait();
        diffThreadMutex.unlock();
    });
    sdk::ThreadLockPtr threadLock = nullptr;
    if (notificationConn) {
        notificationConn->Write(NewRawDataPtr(tString("a")));
        threadLock = NewThreadLockPtr(new ThreadLock(thisPtr));
    } else {
        throw SdkException("The tunnel is not ready now");
    }
    return threadLock;
}

tString PINGGY_ATTRIBUTE_FUNC
Sdk::StartWebDebugging(tString addr)
{
    if (state >= SdkState::Stopped) {
        throw SdkException("Tunnel is stopped. Cannot start webDebugger");
    }

    if (state < SdkState::Authenticated) {
        throw WebDebuggerException("You are not logged in. How did you managed to come here?" );
    }

    auto lock = LockIfDifferentThread();
    if (!webDebugListener) {
        auto bindUrl = NewUrlPtr(addr);

        webDebugListener = net::NewConnectionListenerImplPtr(bindUrl->GetRawHost(), bindUrl->GetPort());
        if (!webDebugListener) {
            throw WebDebuggerException("Webdebug listener could not listen. ignoring");
        }

        if (!webDebugListener->StartListening()) {
            webDebugListener = nullptr; //we don't have to close as it will be closed automatically
            throw WebDebuggerException("Something wrong with the webdebug listener.");
        }

        webDebugListener->RegisterListenerHandler(pollController, thisPtr, 1);
    }

    auto bindAddr = webDebugListener->GetListeningAddress();
    return bindAddr ? bindAddr->ToString() : "";
}

void PINGGY_ATTRIBUTE_FUNC
Sdk::RequestAdditionalForwarding(tString forwardingType, tString bindingUrl, tString forwardTo)
{
    if (state >= SdkState::Stopped) {
        throw RemoteForwardingException("tunnel is stopped");
    }

    if (state < SdkState::Authenticated) {
        RemoteForwardingException("You are not logged in. How did you managed to come here?" );
    }

    auto forwarding = SDKConfig::parseForwarding(forwardingType, bindingUrl, forwardTo);

    auto lock = LockIfDifferentThread();
    if (state < SdkState::ForwardingSucceeded) {
        throw RemoteForwardingException("primary reverse forwarding for this tunnel");
    }

    additionalForwardings.push_back(forwarding);

    internalRequestAdditionalRemoteForwarding(forwarding);
}

void
Sdk::RequestAdditionalForwarding(tString forwardTo)
{
    if (state >= SdkState::Stopped) {
        throw RemoteForwardingException("tunnel is stopped");
    }

    if (state < SdkState::Authenticated) {
        RemoteForwardingException("You are not logged in. How did you managed to come here?" );
    }

    auto forwarding = SDKConfig::parseForwarding(forwardTo);

    auto lock = LockIfDifferentThread();
    if (state < SdkState::ForwardingSucceeded) {
        throw RemoteForwardingException("primary reverse forwarding for this tunnel");
    }

    additionalForwardings.push_back(forwarding);

    internalRequestAdditionalRemoteForwarding(forwarding);
}

SdkState
Sdk::GetTunnelState()
{
    if (    reconnectMode
         && (    state < SdkState::ForwardingSucceeded
              && state >= SdkState::ReconnectInitiated))
    {
        return SdkState::Reconnecting;
    }
    return state;
}

tString
Sdk::GetWebDebuggerListeningAddress()
{
    if (!webDebugListener || !webDebugListener->IsListening())
        return "";
    auto addr = webDebugListener->GetListeningAddress();
    if (!addr)
        return "";
    return addr->ToString();
}

tPort
Sdk::GetWebDebugListeningPort()
{
    if (!webDebugListener || !webDebugListener->IsListening())
        return 0;
    return webDebugListener->GetListeningPort();
}

//==============
void
Sdk::HandleSessionInitiated()
{
    LOGD("Initiated");

    if (state != SdkState::SessionInitiating)
        return;

    state = SdkState::SessionInitiated;

    if (session->GetSessionVersion() < PINGGY_SESSION_VERSION_1_02) {
        LOGE("Not authenticating for sdk version mismatch. Server is older that the sdk.");
        HandleSessionAuthenticationFailed("Incompatible SDK. Server is older that the sdk.", {"Incompatible SDK. Server is older that the sdk."});
        return;
    }

    authenticate();
}

void
Sdk::HandleSessionAuthenticatedAsClient(std::vector<tString> messages, TunnelInfoPtr info)
{
    authenticationMsg = messages;
    state = SdkState::Authenticated;

    LOGD("OnAuthenticated");
    if (info) {
        json j = info->GreetingMsg;
        greetingMsgs = j.dump();
        portConfig = info->PortConfig;
    }

    internalRequestForwarding();
}

void
Sdk::HandleSessionAuthenticationFailed(tString error, std::vector<tString> authenticationFailed)
{
    authenticationMsg = authenticationFailed;
    lastError = JoinString(authenticationFailed, "\n");
    LOGE("Authentication Failed: ", lastError);

    releaseBaseConnection();

    reconnectOrStopLoop(lastError);

    if (eventHandler && !reconnectMode) {
            eventHandler->OnTunnelFailed(lastError);
    }
}

void
Sdk::HandleSessionRemoteForwardingSucceeded(protocol::tReqId reqId, tForwardingId forwardingId, std::vector<tString> urls,
                                            std::vector<RemoteForwardingPtr> remoteForwardings)
{
    LOGT("Remote Fowarding succeeded");

    auto elem = pendingRemoteForwardingRequestMap.find(reqId);
    if (elem != pendingRemoteForwardingRequestMap.end()) {

        if (state > SdkState::ForwardingInitiated) {
            ABORT_WITH_MSG("Received multiple primary forwarding");
            return;
        }

        Assert(forwardingId != InvalidForwardingId); //This is not supposed to happen as we would check the version long before this stage

        if (urls.size() > 0) //it would come with the primary forwarding only
            this->urls = urls;

        if (sdkForwardings.find(forwardingId) != sdkForwardings.end()) {
            ABORT_WITH_MSG("This not supposed to happen: ", forwardingId); //cannot test it ever
            return;
        }

        sdkForwardings[forwardingId] = elem->second;

        pendingRemoteForwardingRequestMap.erase(elem);

        updateForwardMap(remoteForwardings);

        if (pendingRemoteForwardingRequestMap.size() > 0)
            return;

        state = SdkState::ForwardingSucceeded;

        disarmConnectDeadline();

        if (eventHandler) {
            if (reconnectMode) {
                eventHandler->OnReconnectionCompleted(urls);
            } else {
                eventHandler->OnTunnelEstablished(urls);
            }
        }

        LOGD("Primary forwarding done");

        keepAliveTask = pollController->SetInterval(5 * SECOND, thisPtr, &Sdk::sendKeepAlive);

        for (auto forwarding : additionalForwardings) { // yes we are starting additional forwarding right here.
            forwarding->newFlag = false;
            internalRequestAdditionalRemoteForwarding(forwarding);
        }

        if (sdkConfig->webDebug) {
            if (webDebugListener && webDebugListener->IsListening())
                webDebugListener->RegisterListenerHandler(pollController, thisPtr, 1);
            else
                StartWebDebugging(sdkConfig->webDebugBindAddr);
        }

        return;
    }

    auto elem2 = pendingAdditionalRemoteForwardingMap.find(reqId);
    if (elem2 == pendingAdditionalRemoteForwardingMap.end()) {
        LOGE("reqId does not exists");
        return;
    }

    auto forwarding = elem2->second;
    pendingAdditionalRemoteForwardingMap.erase(reqId);

    if (sdkForwardings.find(forwardingId) != sdkForwardings.end()) {
        ABORT_WITH_MSG("This not supposed to happen"); //cannot test it ever
        return;
    }

    sdkForwardings[forwardingId] = forwarding;

    updateForwardMap(remoteForwardings);

    if (eventHandler && forwarding->newFlag) {
        eventHandler->OnAdditionalForwardingSucceeded(forwarding->origBindingUrl, forwarding->origForwardTo, forwarding->origForwardingType);
    }
}

void
Sdk::HandleSessionRemoteForwardingFailed(protocol::tReqId reqId, tString error)
{
    LOGE("Remote Fowarding failed", error);

    lastError = error;

    auto elem = pendingRemoteForwardingRequestMap.find(reqId);
    if (elem != pendingRemoteForwardingRequestMap.end()) {
        DEFER({pollController->StopPolling();});
        if (state > SdkState::ForwardingInitiated) {
            ABORT_WITH_MSG("Received multiple primary forwarding");
            return;
        }

        releaseBaseConnection();

        reconnectOrStopLoop(error);

        if (eventHandler && !reconnectMode) {
            eventHandler->OnTunnelFailed(error);
        }

        return;
    }

    auto elem2 = pendingAdditionalRemoteForwardingMap.find(reqId);
    if (elem2 == pendingAdditionalRemoteForwardingMap.end()) {
        LOGE("reqId does not exists");
        return;
    }

    auto forwarding = pendingAdditionalRemoteForwardingMap[reqId];
    pendingAdditionalRemoteForwardingMap.erase(reqId);

    if (eventHandler && forwarding->newFlag) {
        eventHandler->OnAdditionalForwardingFailed(forwarding->origBindingUrl, forwarding->origForwardTo, forwarding->origForwardingType, error);
    }
}

void
Sdk::HandleSessionNewChannelRequest(protocol::ChannelPtr channel)
{
    LOGT("Called `" + tString(__func__) + "`");

    // net::NetworkConnectionPtr netConn;
    auto chanType = channel->GetType();

    auto forwardingId = channel->GetForwardingId();
    if (sdkForwardings.find(forwardingId) == sdkForwardings.end()) {
        channel->Reject("Unknown forwarding");
        return;
    }

    auto forwarding = sdkForwardings[forwardingId];
    auto toHost = forwarding->fwdToHost;
    auto toPort = forwarding->fwdToPort;

    if (chanType == protocol::ChannelType_PTY) {
        channel->Reject("Pty is not acceptable here");
        LOGE("Pty channel received here.");
    } else if (chanType == protocol::ChannelType_Stream) {
        if (appHandlesNewChannel && eventHandler) {
            auto done = eventHandler->OnNewVisitorConnectionReceived(NewSdkChannelWraperPtr(channel, thisPtr));
            if (done)
                return;
        }

        try {
            auto netConnImpl = net::NewNetworkConnectionImplPtr(toHost, std::to_string(toPort), false);
            netConnImpl->SetPollController(pollController);
            netConnImpl->ConnectAsync(thisPtr, channel);
            return; //we will handle this in different place
        } catch(...) {
            LOGE("Could not connect to", forwarding->origForwardTo);
            channel->Reject("Could not connect to provided address");
            return;
        }
    } else if (chanType == protocol::ChannelType_DataGram) {
        if (appHandlesNewChannel && eventHandler) {
            auto done = eventHandler->OnNewVisitorConnectionReceived(NewSdkChannelWraperPtr(channel, thisPtr));
            if (done)
                return;
        }

        net::NetworkConnectionPtr netConn;
        try {
            netConn = net::NewUdpConnectionImplPtr(toHost, std::to_string(toPort));
        } catch(const std::exception& e) {
            LOGE("Could not connect to", forwarding->origForwardTo, " due to ", e.what());
            channel->Reject("Could not connect to provided address");
            return;
        } catch(...) {
            LOGE("Could not connect to", forwarding->origForwardTo);
            channel->Reject("Could not connect to provided address");
            return;
        }

        channel->Accept();
        netConn->SetPollController(pollController);
        auto channelForward = protocol::NewChannelConnectionForwarderPtr(channel, netConn, nullptr);
        channelForward->Start();
    }
}

void
Sdk::HandleSessionKeepAliveResponseReceived(tUint64 tick)
{
    LOGT("Keepalive response recvd: tick: ", tick);
    lastKeepAliveTickReceived = tick;
}

void
Sdk::HandleSessionDisconnection(tString reason)
{
    LOGD("Disconnection: ", reason);
    lastError = reason;
    if (!session)
        return;

    releaseBaseConnection();

    reconnectOrStopLoop(reason);
}

void
Sdk::HandleSessionConnectionReset()
{
    LOGD("Connection Reset");

    releaseBaseConnection();

    reconnectOrStopLoop("Connection reset");
}

void
Sdk::HandleSessionError(tUint32 errorNo, tString what, tBool recoverable)
{
    LOGD("Session error occurred: ", what);

    if (!recoverable) {
        releaseBaseConnection();

        reconnectOrStopLoop(what);
    }

    if (eventHandler)
        eventHandler->OnHandleError(errorNo, what, recoverable);
}

void
Sdk::HandleSessionUsages(ClientSpecificUsagesPtr usages)
{
    json jdata;
    PINGGY_NLOHMANN_JSON_FROM_PTR_VAR2(jdata, usages, CLIENT_SPECIFIC_USAGES_JSON_FIELDS_MAP );
    lastUsagesUpdate = jdata.dump();
    if (eventHandler)
        eventHandler->OnUsageUpdate(lastUsagesUpdate);
}

void
Sdk::NewVisitor(net::NetworkConnectionPtr netConn) //Webdebugges
{
    auto addr = netConn->GetPeerAddress();
    if (state != SdkState::ForwardingSucceeded) {
        netConn->CloseConn();
        return;
    }
    auto peerHost = addr->IsUds() ? "localhost" : addr->GetIp();
    auto peerPort = addr->IsUds() ? 1234 : addr->GetPort();
    auto channel = session->CreateChannel(4300, "localhost", peerPort, peerHost);

    auto forwarder = protocol::NewChannelConnectionForwarderPtr(channel, netConn, nullptr);
    forwarder->Start();
}

void
Sdk::ConnectionListenerClosed(net::ConnectionListenerPtr listener)
{
    if (webDebugListener && listener == webDebugListener) {
        stopWebDebugger();
    }
}

len_t
Sdk::HandleFDReadWTag(PollableFDPtr pfd, tString tag)
{
    LOGT("Called `" + tString(__func__)+"`");
    auto netConn = pfd->DynamicPointerCast<net::NetworkConnection>();
    if (!netConn) {
        LOGT("Could not cast pointer");
        return 0;
    }
    auto [_1, _2] = netConn->Read(2048);
    auto len = _1;
    auto data = _2;

    if (tag == NOTIFICATION_FD) {
        if (len <= 0) {
            if (netConn->TryAgain())
                return -1;
            netConn->DeregisterFDEvenHandler();
            netConn->CloseConn();
            return len;
        }
        releaseAccessLock();
        semaphore->Wait();
        diffThreadSyncSemaphore->Notify();
        acquireAccessLock(true);
        semaphore->Notify();
        return len;
    }
    return 0;
}

len_t
Sdk::HandleFDWriteWTag(PollableFDPtr pfd, tString tag)
{
    return 0;
}

len_t
Sdk::HandleFDErrorWTag(PollableFDPtr pfd, tString tag, int16_t revents)
{
    pfd->DeregisterFDEvenHandler();
    pfd->CloseConn();
    return 0;
}

len_t
Sdk::HandleConnected(net::AsyncConnectNetworkConnectionPtr netConn)
{
    LOGT("inside", __func__);
    protocol::ChannelPtr channel;
    if (!netConn)
        return 0;
    // Before GetConnectEventPtr: the server connect has no event pointer.
    if (netConn->GetConnectEventTag() == SERVER_CONNECT_TAG) {
        serverTcpConnected(netConn);
        return 0;
    }
    netConn->GetConnectEventPtr(channel);
    if (!channel) {
        netConn->CloseConn();
        return 0;
    }
    channel->Accept();

    auto channelForward = protocol::NewChannelConnectionForwarderPtr(channel, netConn, nullptr);
    channelForward->Start();
    return 0;
}

len_t
Sdk::HandleConnectionFailed(net::AsyncConnectNetworkConnectionPtr netConn)
{
    LOGT("inside", __func__);
    protocol::ChannelPtr channel;
    if (!netConn)
        return 0;
    // Must come first, see HandleConnected.
    if (netConn->GetConnectEventTag() == SERVER_CONNECT_TAG) {
        if (netConn == pendingTcpConn)
            failServerConnect("Unable to connect to the server");
        return 0;
    }
    netConn->GetConnectEventPtr(channel);
    if (channel) {
        channel->Reject("Could not connect to destination");
    }
    return 0;
}

void
Sdk::SslConnected(net::SslNetworkConnectionPtr sslConn, pinggy::VoidPtr)
{
    LOGT("inside", __func__);
    if (sslConn != pendingSslConn || state != SdkState::Connecting) {
        // Late answer from an abandoned attempt, or the tunnel was stopped.
        sslConn->CloseConn();
        return;
    }
    pendingSslConn = nullptr;
    serverConnected(sslConn);
}

void
Sdk::SslConnectionFailed(net::SslNetworkConnectionPtr sslConn, pinggy::VoidPtr)
{
    LOGT("inside", __func__);
    if (sslConn != pendingSslConn)
        return;
    failServerConnect("Unable to establish a secure connection to the server");
}

//Channel
void
Sdk::ChannelDataReceived(protocol::ChannelPtr channel)
{
    channel->Close();
}

void
Sdk::ChannelReadyToSend(protocol::ChannelPtr, tUint32)
{
}

void
Sdk::ChannelError(protocol::ChannelPtr channel, protocol::tError errorCode, tString errorText)
{
    ChannelCleanup(channel);
}

void
Sdk::ChannelCleanup(protocol::ChannelPtr channel)
{
    channel->Close();
}

void
Sdk::ChannelRejected(protocol::ChannelPtr channel, tString reason)
{
    ChannelCleanup(channel);
}

void
Sdk::authenticate()
{
    if (state != SdkState::SessionInitiated)
        throw SdkException("You are not connected, how did you managed to call this?");

    state = SdkState::Authenticating;

    session->AuthenticateAsClient(sdkConfig->getUser(), sdkConfig->GetArguments(), sdkConfig->advancedParsing);
    LOGT("Authentication sent");
}

void
Sdk::internalConnect()
{
    if (state >= SdkState::Connecting)
        return;

    state = SdkState::Connecting;

    // Non-blocking: TCP, then TLS in serverTcpConnected, then serverConnected.
    // Only the DNS lookup inside Connect() still blocks, bounded by the system resolver.

    // Before the connect, so Stop() can reach this thread during it.
    initiateNotificationChannel();

    armConnectDeadline();

    try {
        auto serverAddress = sdkConfig->serverAddress;
        LOGD("Connecting to server", serverAddress->GetRawHost(), serverAddress->GetPortStr());
        // false: no blocking connect in the constructor.
        pendingTcpConn = net::NewNetworkConnectionImplPtr(serverAddress->GetRawHost(), serverAddress->GetPortStr(), false);
        pendingTcpConn->SetPollController(pollController);
        // May call back before returning, so nothing may follow it.
        pendingTcpConn->ConnectAsync(thisPtr, nullptr, SERVER_CONNECT_TAG);
    } catch (const std::exception &e) {
        LOGE("Exception occurred: ", e.what());
        failServerConnect(e.what());
    }
}

void
Sdk::serverTcpConnected(net::NetworkConnectionPtr netConn)
{
    if (netConn != pendingTcpConn || state != SdkState::Connecting) {
        // Late answer from an abandoned attempt, or the tunnel was stopped.
        netConn->CloseConn();
        return;
    }

    LOGD("TCP connection to server established");

    if (!sdkConfig->ssl) {
        pendingTcpConn = nullptr;
        serverConnected(netConn);
        return;
    }

    try {
        auto sslConnection = net::NewSslNetworkConnectionPtr(netConn, sdkConfig->sniServerName);
        sslConnection->SetBaseCertificate(BASE_CERTIFICATE);
        sslConnection->SetPollController(pollController);
        pendingSslConn = sslConnection;
        pendingTcpConn = nullptr; // owned by sslConnection from here
        sslConnection->ConnectAsync(thisPtr->DynamicPointerCast<net::SslConnectHandler>());
    } catch (const std::exception &e) {
        LOGE("Exception occurred: ", e.what());
        failServerConnect(e.what());
    }
}

void
Sdk::serverConnected(net::NetworkConnectionPtr netConn)
{
    LOGD("Connected to server");

    baseConnection = netConn;

    state = SdkState::Connected;

    baseConnection->SetPollController(pollController);

    session = protocol::NewSessionPtr(baseConnection);
    session->SetSessionVersion(PINGGY_SESSION_VERSION_1_02);
    session->Start(thisPtr);
    LOGT("Session Started");

    state = SdkState::SessionInitiating;
}

void
Sdk::failServerConnect(tString reason)
{
    disarmConnectDeadline();
    closePendingServerConnections();

    // Ignore duplicate or late reports; never reconnect a stopped tunnel.
    if (state < SdkState::Connecting || state >= SdkState::ForwardingSucceeded)
        return;

    LOGE("Connection to server failed: ", reason);

    releaseBaseConnection();

    lastError = reason;
    reconnectOrStopLoop(reason);
}

void
Sdk::closePendingServerConnections()
{
    // Often called from inside a callback of the connection being closed, which
    // keeps using the object after the callback returns. RetainObject keeps it
    // alive until the current poll iteration ends.
    if (pendingSslConn) {
        if (pollController)
            pollController->RetainObject(pendingSslConn);
        pendingSslConn->DeregisterFDEvenHandler();
        pendingSslConn->CloseConn();
        pendingSslConn = nullptr;
    }
    if (pendingTcpConn) {
        if (pollController)
            pollController->RetainObject(pendingTcpConn);
        pendingTcpConn->CancelConnect();
        pendingTcpConn = nullptr;
    }
}

void
Sdk::armConnectDeadline()
{
    disarmConnectDeadline();
    connectDeadlineTask = pollController->SetTimeout(SDK_CONNECT_DEADLINE, thisPtr, &Sdk::connectDeadlineReached);
}

void
Sdk::disarmConnectDeadline()
{
    if (connectDeadlineTask) {
        connectDeadlineTask->DisArm();
        connectDeadlineTask = nullptr;
    }
}

void
Sdk::connectDeadlineReached()
{
    connectDeadlineTask = nullptr;
    if (state < SdkState::Connecting || state >= SdkState::ForwardingSucceeded)
        return;
    failServerConnect("Timed out while connecting to the server");
}

bool
Sdk::startPollingInCurrentThread()
{
    pollController->StartPolling();

    return true;
}

void
Sdk::initiateNotificationChannel()
{
    if (!notificationConn) {
        auto [_netConn1, _netConn2] = net::NetworkConnectionImpl::CreateConnectionPair();
        auto netConn = _netConn1;
        notificationConn = _netConn2;

        netConn->SetBlocking(false);
        netConn->SetPollController(pollController)->RegisterFDEvenHandler(thisPtr, NOTIFICATION_FD);
        _notificateMonitorConn = netConn;
    }
}

void
Sdk::throwWrongThreadException(tString funcname)
{
    if (!isSameThread()) {
        throw std::runtime_error("You cannot call " + funcname + " from different thread than the original connection is running");
    }
}

void
Sdk::cleanup()
{
    if (state == SdkState::Ended)
        return;

    if (keepAliveTask) {
        keepAliveTask->DisArm();
        keepAliveTask = nullptr;
    }

    disarmConnectDeadline();
    closePendingServerConnections();

    if (session) {
        session->Cleanup();
        session = nullptr;
    }

    stopWebDebugger();

    if (notificationConn) {
        notificationConn->CloseConn();
        notificationConn = nullptr;
        _notificateMonitorConn->DeregisterFDEvenHandler();
        _notificateMonitorConn->CloseConn();
        _notificateMonitorConn = nullptr;
    }

    if (baseConnection) {
        baseConnection->DeregisterFDEvenHandler();
        baseConnection->CloseConn();
        baseConnection = nullptr;
    }

    if (pollController) {
        pollController->StopPolling();
        pollController->DeregisterAllHandlers();
        pollController = nullptr;
    }

    if (eventHandler)
        eventHandler->OnDisconnected(disconnectionReason, {disconnectionReason});

    if (eventHandler) {
        eventHandler = nullptr;
    }

    state = SdkState::Ended;
}

void
Sdk::sendKeepAlive()
{
    if (session) {
        auto tick = session->SendKeepAlive();
        pollController->SetTimeout(4*SECOND, thisPtr, &Sdk::keepAliveTimeout, tick);
        LOGT("Sending keepalive");
    }
}

void
Sdk::keepAliveTimeout(tUint64 tick)
{
    if (tick > (lastKeepAliveTickReceived+2) && !session->IsThereIncomingActivities()) {
        LOGI("Connection probably gone");
        releaseBaseConnection();
        lastError = "Tunnel seems unresponsive.";

        reconnectOrStopLoop(lastError);
    } else {
        session->ResetIncomingActivities();
    }
}

void
Sdk::stopWebDebugger()
{
    if (webDebugListener && webDebugListener->IsListening()) {
        webDebugListener->DeregisterFDEvenHandler();
        webDebugListener->CloseConn();
        webDebugListener = nullptr;
    }
}

void
Sdk::cleanupForReconnection()
{
    // For attempts that ended outside failServerConnect, e.g. server closed during auth.
    disarmConnectDeadline();
    closePendingServerConnections();
    sdkForwardings.clear();
    pendingRemoteForwardingRequestMap.clear();
    pendingAdditionalRemoteForwardingMap.clear();

    if (_notificateMonitorConn)
        _notificateMonitorConn->SetPollController(nullptr);
    if (session) {
        session->Cleanup();
        session = nullptr;
    }
    baseConnection = nullptr;
    pollController->DeregisterAllHandlers();
    pollController = nullptr;
    initPollController();
    if  (_notificateMonitorConn)
        _notificateMonitorConn->SetPollController(pollController)->RegisterFDEvenHandler(thisPtr, NOTIFICATION_FD);

    state = SdkState::Reconnecting;

    pollController->SetTimeout(sdkConfig->autoReconnectInterval * SECOND, thisPtr, &Sdk::initiateReconnection);
}

void
Sdk::initPollController()
{
#ifdef __WINDOWS_OS__
    auto pollController = common::NewPollControllerGenericPtr();
#else
    auto pollController = common::NewPollControllerLinuxPtr();
#endif

    this->pollController = pollController;
}

bool
Sdk::resumeWithLock(tString funcName, tInt32 timeout)
{
    if (state == SdkState::Initial) {
        throw SdkException(funcName + ": Tunnel not started yet");
    }

    if (state == SdkState::Ended) {
        return false;
    }

    if (state == SdkState::Stopped) {
        cleanup();
        return true;
    }

    if (state == SdkState::ReconnectInitiated) {
        if (    reconnectCounter >= sdkConfig->maxReconnectAttempts
             && sdkConfig->maxReconnectAttempts != 0) {
            lastError = "Maximum reconnection attempts reached. Exiting.";
            if (eventHandler)
                eventHandler->OnReconnectionFailed(reconnectCounter);
            reconnectMode = false;
            disconnectionReason = lastError;
            state = SdkState::Stopped;
            return true;
        }

        cleanupForReconnection();
        reconnectCounter += 1;

        return true;
    }

    auto ret = pollController->PollOnce(timeout);
    auto success = (ret < 0 && app_get_errno() != EINTR ? false : true);
    if (!success) {
        disconnectionReason = "System error occurred, may be ctrl+c was pressed";
        state = SdkState::Stopped; //ctrl+c happened, however, if app want it ca continue again and get a problem
    }
    return success;
}

bool
Sdk::stopWithLock()
{
    if (state >= SdkState::Stopped)
        return false;

    if (state >= SdkState::SessionInitiated && state < SdkState::Stopped) {
        if (session) {
            session->End("Connection close");
        }
    }

    disconnectionReason = "Stopped by user";
    state = SdkState::Stopped;
    return true;
}

void
Sdk::setupLocalChannelNGetData(port_t port, tString tag)
{
    auto channel = session->CreateChannel(port, "localhost", 0, "localhost");
    channel->SetUserTag(tag);
    channel->RegisterEventHandler(thisPtr);
    channel->Connect();
}

bool
Sdk::internalRequestForwarding()
{
    if (state < SdkState::Authenticated) {
        throw SdkException("Kindly login first");
    }

    if (state > SdkState::Authenticated) {
        return true;
    }

    state = SdkState::ForwardingInitiated;

    for (auto forwarding : sdkConfig->sdkForwardingList) {
        auto reqId = session->SendRemoteForwardRequest(forwarding->bindingPort, forwarding->bindingDomain,
                                                        forwarding->fwdToPort, forwarding->fwdToHost, forwarding->mode);
        pendingRemoteForwardingRequestMap[reqId] = forwarding;
    }

    return true;
}

void
Sdk::acquireAccessLock(bool block)
{
    auto curThreadId = std::this_thread::get_id();
    if (block || curThreadId != runningThreadId) {
        lockAccess.lock();
    } else {
        if (!lockAccess.try_lock()) {
            throw SdkException("Unable to grab mutex.");
        }
    }
    running = true;
    runningThreadId = curThreadId;
}


void
Sdk::releaseAccessLock()
{
    if (!running)
        throw SdkException(tString(__func__) + tString(" no one accessing lockAccess"));

    running = false;
    lockAccess.unlock();
}

bool
Sdk::isSameThread()
{
    auto curThreadId = std::this_thread::get_id();
    return curThreadId == runningThreadId;
}

void
Sdk::internalRequestAdditionalRemoteForwarding(SdkForwardingPtr forwarding)
{
    auto reqId = session->SendRemoteForwardRequest(forwarding->bindingPort, forwarding->bindingDomain,
                                                    forwarding->fwdToPort, forwarding->fwdToHost, forwarding->mode);

    if (reqId > 0) {
        pendingAdditionalRemoteForwardingMap[reqId] = forwarding;
    }
}

void
Sdk::updateForwardMap(std::vector<RemoteForwardingPtr> remoteForwardings)
{
    if (eventHandler) {
        tString changedUrls;
        try {
            json j = remoteForwardings;
            changedUrls = j.dump();
        } catch(...) {
        }
        eventHandler->OnForwardingsChanged(changedUrls);
    }
}

void
Sdk::reconnectOrStopLoop(tString reason)
{
    if (reconnectMode) {
        state = SdkState::ReconnectInitiated;

        if (reconnectCounter == 0 && eventHandler) {
            LOGD("Reconnecting");
            eventHandler->OnWillReconnect(reason, {"Reconnecting"});
        }
    } else {
        disconnectionReason = reason;
        state = SdkState::Stopped;
    }
}

void
Sdk::initiateReconnection()
{
    LOGI("Reconnecting Now");
    if (eventHandler)
        eventHandler->OnReconnecting(reconnectCounter);
    internalConnect();
}

void
Sdk::releaseBaseConnection()
{
    if (keepAliveTask) {
        keepAliveTask->DisArm();
        keepAliveTask = nullptr;
    }

    if (pollController && baseConnection) { //TODO I don't like this. However this best for the time being
        baseConnection->DeregisterFDEvenHandler();
        baseConnection->CloseConn();
        baseConnection = nullptr;
    }
}


} // namespace sdk

INCLUDE_MEMORY_DUMP_DEFINITION
