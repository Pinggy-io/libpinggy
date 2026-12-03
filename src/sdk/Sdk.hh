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

#ifndef SRC_CPP_PUBLIC_SDK_SDK_HH_
#define SRC_CPP_PUBLIC_SDK_SDK_HH_

#include <net/ConnectionListener.hh>
#include <net/SslNetworkConnection.hh>
#include <Session.hh>
#include <poll/PinggyPoll.hh>
#include <mutex>
#include <thread>
#include <utils/Semaphore.hh>
#include "SdkChannelWraper.hh"
#include "SdkConfig.hh"

namespace sdk
{

enum class SdkState {
    Invalid = 0,

    Initial,
    Started,
    ReconnectInitiated,
    Reconnecting,
    Connecting,
    Connected,
    SessionInitiating,
    SessionInitiated,
    Authenticating,
    Authenticated,
    ForwardingInitiated,
    ForwardingSucceeded,

    Stopped,
    Ended,
};

abstract class SdkEventHandler: virtual public pinggy::SharedObject
{
public:
    virtual
    ~SdkEventHandler()          { }

    virtual void
    OnTunnelEstablished(std::vector<tString> urls)
                                { }

    virtual void
    OnTunnelFailed(tString) { }

    virtual void
    OnAdditionalForwardingSucceeded(tString bindAddress, tString forwardTo, tString forwardingType)
                                { }

    virtual void
    OnAdditionalForwardingFailed(tString bindAddress, tString forwardTo, tString forwardingType, tString error)
                                { }

    virtual void
    OnForwardingsChanged(tString changedJson)
                                { }

    virtual void
    OnDisconnected(tString error, std::vector<tString> messages)
                                { }

    virtual void
    OnHandleError(tUint32 errorNo, tString what, tBool recoverable)
                                { }

    virtual void
    OnWillReconnect(tString error, std::vector<tString> messages)
                                { }

    virtual void
    OnReconnecting(tUint16)     { }

    virtual void
    OnReconnectionCompleted(std::vector<tString> urls)
                                { }

    virtual void
    OnReconnectionFailed(tUint16)
                                { }

    virtual void
    OnUsageUpdate(tString)      { }

    //return false to let the sdk handle connection
    virtual bool
    OnNewVisitorConnectionReceived(SdkChannelWraperPtr channel)
                                { return false; }
};
DeclareSharedPtr(SdkEventHandler);

DeclareClassWithSharedPtr(ThreadLock);

class Sdk:
        virtual public protocol::SessionEventHandler,
        virtual public net::ConnectionListenerHandler,
        virtual public FDEventHandler,
        virtual public net::NonBlockingConnectEventHandler,
        virtual public net::SslConnectHandler,
        virtual public protocol::ChannelEventHandler //this is for internal connection using portConfig
{
public:
    Sdk(SDKConfigPtr config, SdkEventHandlerPtr _eventHandler = nullptr);

    virtual
    ~Sdk();

    bool
    Start(bool block = true);

    bool
    Stop(bool block = false);

    bool
    ResumeTunnel(tInt32 timeout = -1);

    bool
    IsAuthenticated()           {return state >= SdkState::Authenticated;}

    std::vector<tString>
    GetUrls();

    const tString&
    GetEndMessage();

    SdkEventHandlerPtr
    GetSdkEventHandler();

    ThreadLockPtr
    LockIfDifferentThread();

    tString
    StartWebDebugging(tString addr);

    void
    RequestAdditionalForwarding(tString forwardingType, tString bindingUrl, tString forwardTo);

    void
    RequestAdditionalForwarding(tString forwardTo);

    bool
    IsTunnelActive()            { return (state >= SdkState::Started && state < SdkState::Stopped); }

    SdkState
    GetTunnelState();

    void
    StartUsagesUpdate()         { usagesRunning = true; }

    void
    StopUsagesUpdate()          { usagesRunning = false; }

    const tString&
    GetCurrentUsages()          { return lastUsagesUpdate; }

    const tString&
    GetNextUsagesUpdate()       { return lastUsagesUpdate; }

    const tString&
    GetGreetingMsg()            { return greetingMsgs; }

    tString
    GetWebDebuggerListeningAddress();

    tPort
    GetWebDebugListeningPort();

//protocol::SessionEventHandler
    virtual void
    HandleSessionInitiated() override;

    virtual void
    HandleSessionAuthenticatedAsClient(std::vector<tString> messages, TunnelInfoPtr) override;

    virtual void
    HandleSessionAuthenticationFailed(tString error, std::vector<tString> OnAuthenticationFailed) override;

    virtual void
    HandleSessionRemoteForwardingSucceeded(protocol::tReqId reqId, tForwardingId forwardingId, std::vector<tString> urls,
                                            std::vector<RemoteForwardingPtr> remoteForwardings) override;

    virtual void
    HandleSessionRemoteForwardingFailed(protocol::tReqId reqId, tString error) override;

    virtual void
    HandleSessionNewChannelRequest(protocol::ChannelPtr channel) override;

    virtual void
    HandleSessionKeepAliveResponseReceived(tUint64 tick) override;

    virtual void
    HandleSessionDisconnection(tString reason) override;

    virtual void
    HandleSessionConnectionReset() override;

    virtual void
    HandleSessionError(tUint32 errorNo, tString what, tBool recoverable) override;

    virtual void
    HandleSessionUsages(ClientSpecificUsagesPtr usages) override;


//net::ConnectionListenerHandler
    virtual void
    NewVisitor(net::NetworkConnectionPtr netCon) override;

    virtual void
    ConnectionListenerClosed(net::ConnectionListenerPtr listener) override;


//net::FDEventHandler
    virtual len_t
    HandleFDReadWTag(PollableFDPtr pfd, tString tag) override;

    virtual len_t
    HandleFDWriteWTag(PollableFDPtr pfd, tString tag) override;

    virtual len_t
    HandleFDErrorWTag(PollableFDPtr pfd, tString tag, int16_t revents) override;


//net::NonBlockingConnectEventHandler
    virtual len_t
    HandleConnected(net::AsyncConnectNetworkConnectionPtr) override;

    virtual len_t
    HandleConnectionFailed(net::AsyncConnectNetworkConnectionPtr) override;

//net::SslConnectHandler
    virtual void
    SslConnected(net::SslNetworkConnectionPtr sslConn, pinggy::VoidPtr) override;

    virtual void
    SslConnectionFailed(net::SslNetworkConnectionPtr sslConn, pinggy::VoidPtr) override;

//protocol::ChannelEventHandler
    virtual void
    ChannelDataReceived(protocol::ChannelPtr) override;

    virtual void
    ChannelReadyToSend(protocol::ChannelPtr, tUint32) override;

    virtual void
    ChannelError(protocol::ChannelPtr, protocol::tError errorCode, tString errorText) override;

    virtual void
    ChannelRejected(protocol::ChannelPtr, tString reason) override;

    virtual void
    ChannelAccepted(protocol::ChannelPtr) override
                                { }

    virtual void
    ChannelCleanup(protocol::ChannelPtr) override;

    DefineMandatoryClassFunctionsWOSuper(Sdk);

private:
    void
    authenticate();

    void
    internalConnect();

    void
    serverTcpConnected(net::NetworkConnectionPtr netConn);

    void
    serverConnected(net::NetworkConnectionPtr netConn);

    void
    failServerConnect(tString reason);

    void
    closePendingServerConnections();

    void
    armConnectDeadline();

    void
    disarmConnectDeadline();

    void
    connectDeadlineReached();

    bool
    startPollingInCurrentThread();

    void
    initiateNotificationChannel();

    void
    throwWrongThreadException(tString funcname);

    void
    cleanup();

    void
    sendKeepAlive();

    void
    keepAliveTimeout(tUint64 tick);

    void
    stopWebDebugger();

    void
    cleanupForReconnection();

    void
    initPollController();

    bool
    resumeWithLock(tString funcName, tInt32 timeout);

    bool
    stopWithLock();

    void
    setupLocalChannelNGetData(port_t port, tString tag);

    void
    setState(SdkState s)        { state = s; }

    bool
    internalRequestForwarding();

    void
    acquireAccessLock(bool block = false);

    void
    releaseAccessLock();

    bool
    isSameThread();

    void
    internalRequestAdditionalRemoteForwarding(SdkForwardingPtr forwarding);

    void
    updateForwardMap(std::vector<RemoteForwardingPtr> remoteForwardings);

    void
    reconnectOrStopLoop(tString reason);

    void
    initiateReconnection();

    void
    releaseBaseConnection();

    net::NetworkConnectionPtr   baseConnection;
    common::PollControllerPtr   pollController;
    protocol::SessionPtr        session;
    bool                        running;

    std::vector<tString>        authenticationMsg;
    std::vector<tString>        urls;
    tString                     lastError;
    SDKConfigPtr                sdkConfig;
    SdkEventHandlerPtr          eventHandler;
    net::ConnectionListenerPtr  webDebugListener;
    SpecialPortConfigPtr        portConfig;

    std::thread::id             runningThreadId;

    //Innder lock would be always locked by the tunnel
    //To access something, first lock the outer lock, send the notification then try the inner lock
    std::mutex                  lockAccess;
    std::mutex                  reconnectLock; //we cannot use lock access as it will be used somewhere else
    SemaphorePtr                semaphore;
    std::mutex                  diffThreadMutex;
    SemaphorePtr                diffThreadSyncSemaphore;
    net::NetworkConnectionPtr   notificationConn;
    net::NetworkConnectionPtr   _notificateMonitorConn;

    tUint64                     lastKeepAliveTickReceived;
    SdkState                    state;

    std::map<protocol::tReqId, SdkForwardingPtr> // pendingReqId [remote binding address to localBinding address]
                                pendingAdditionalRemoteForwardingMap;
    std::map<protocol::tReqId, SdkForwardingPtr>
                                pendingRemoteForwardingRequestMap;
    std::map<tForwardingId, SdkForwardingPtr>
                                sdkForwardings;

    common::PollableTaskPtr     keepAliveTask;
    tInt16                      reconnectCounter;

    // Server connection being set up; callbacks for any other connection are stale.
    net::NetworkConnectionImplPtr
                                pendingTcpConn;
    net::SslNetworkConnectionPtr
                                pendingSslConn;
    common::PollableTaskPtr     connectDeadlineTask;

    bool                        usagesRunning;
    tString                     greetingMsgs;
    tString                     lastUsagesUpdate;

    std::map<tString, tString>  forwardingMap;
    std::vector<SdkForwardingPtr>
                                additionalForwardings;
    bool                        appHandlesNewChannel;
    bool                        reconnectMode;

    tString                     disconnectionReason;

    friend class ThreadLock;
};
DefineMakeSharedPtr(Sdk);

} // namespace sdk


#endif // SRC_CPP_PUBLIC_SDK_SDK_HH_
