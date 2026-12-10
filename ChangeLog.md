
# Changed Log

### Abort and Post-Quantum
- Removed abort throughout the libpinggy code.
- Removed threading option from sslListener
- Adopted to postquantum encryption

### FixingHang
- New APIs
  pinggy_void_t pinggy_config_set_connect_timeout_ms(pinggy_ref_t config, pinggy_uint32_t connect_timeout_ms);
  pinggy_void_t pinggy_config_set_establish_timeout_ms(pinggy_ref_t config, pinggy_uint32_t establish_timeout_ms);
  pinggy_uint32_t pinggy_config_get_connect_timeout_ms(pinggy_ref_t config);
  pinggy_uint32_t pinggy_config_get_establish_timeout_ms(pinggy_ref_t config);
- `SslNetworkConnection` is now a `DialableNetworkConnection` (the connect-capable
  network-connection interface, implemented by `NetworkConnectionImpl` too):
  `ConnectAsync` chains the underlying TCP connect (when the socket is not yet
  connected) into the TLS handshake, bounded by a single connect timeout covering
  both phases.
- `SetConectTimeout` now takes a `tDuration` and is forwarded to the underlying
  connection.
- Removed `CancelConnect`; closing the connection (`CloseNClear`) now performs connect
  cancellation (disarms the timer, deregisters the handshake poll handler, closes the
  underlying connection, drops pending callback state).
- Widened `NonBlockingConnectEventHandler` callbacks to `DialableNetworkConnectionPtr`.
- The SDK's server connect is now non-blocking (async TCP + async TLS on the poll
  loop) with the notification channel created first, so a stalled handshake times out
  and reconnects instead of freezing the tunnel thread, and Stop works mid-connect.
- Added connect tests: SSL handshake timeout (server silent), TCP connect timeout
  (SYN black-holed), and an SDK-level reconnect-hang repro.
- The server connect timeout is configurable: `SDKConfig::SetConnectTimeout(tDuration)`
  (default 30s) and the C API `pinggy_config_set_connect_timeout_ms` /
  `pinggy_config_get_connect_timeout_ms`. It bounds the TCP connect through the TLS
  handshake.
- Added a tunnel-establish timeout covering the phase after the connection is up
  (TLS complete) through the primary forwarding — session init, auth and the first
  forwarding — which previously had no timeout. Configurable via
  `SDKConfig::SetEstablishTimeout(tDuration)` (default 30s) and the C API
  `pinggy_config_set_establish_timeout_ms` / `pinggy_config_get_establish_timeout_ms`;
  on expiry it fails the attempt and reconnects.

### Fix-InvalidReference
* While removing lock for dereferencing pinggy_ref, 0 was included as valid reference. Fixing now.

## 0.3.0
### Feat-AddHaProxy
* Added support for prepending the HAProxy PROXY protocol header on the tunnel, so the local server can recover the original client address. Version accepts `v1` or `v2`; an empty string disables it. Also exposed via the `x:haproxy[:version]` argument.
* Functions added:
    1. pinggy_config_set_haproxy
    1. pinggy_config_get_haproxy
    1. pinggy_config_get_haproxy_len

### Removing old typed serializer/deserializer
* Removed old deserializer which is any way not being used and is not fully compatible with new pinggyvalue based decoding

### LockFree Trasition over Native Binding
* Currently every call to pinggy native needs to though a synchtonisation state. This transition is require lock all the time. Idea is simple. Rmove tha hash table. return raw ptr.

### Sync-WithCore
* Added protocol message logging support in `Session` to output sent/received messages to a stream.
* Implemented `std::function` based callback handlers (`FunctionCallbackListenerHandler` and `FunctionCallbackFDEventHandler`) for `ConnectionListener` and `PollableFD`.
* Added `AddDebugString` in schema generators to format protocol messages into `RawData`.
* Extended `DumpValue` with overloads to serialize basic types and pointers into `RawDataPtr`.
* There was issue with the netConn architecture. It is by default follows a decorator pattern. However, the problem lies with the poll handler. It was very difficult to handle which one is original and which one is the top layer. I am changing the architecture. Now the pollEventHandler is a seperate object and all the network layers are another seperate object. Any layer can call the poll object.
* Added a GetString function to sharedPtr to easy loging.
* Added mechanism to Add anyType of raw data to our RawData structure.
* Fixing map, vector and set printing.
* Formatting code.
* Fixing nullptr in transport.
* Fixing log.
* Fixing transport to handle null pointer.

### Feat-Sync
* Formating few code formatting.
* Adding new network model.
* Adding `__Init` in `pinggy::SharedPtr`. It would be call from `New*Ptr` function.
* Adding new logging module to print `vector`, `map`, `tuple`.

### Feat-NewSession
* Every thing seems working fine without any issue.
* Currently I am working on basic stuff only. Not removing primary forwarding yet. I can work on that only after deployment or findout a way to make client backword compatible.
* Added support for protocol based greeting msg and usages info communication instead of extra channel. Made it backward compatible. However, not tested.
* Functions removed:
    1. pinggy_config_set_type
    1. pinggy_config_set_udp_type
    1. pinggy_config_set_tcp_forward_to
    1. pinggy_config_set_udp_forward_to
    1. pinggy_config_get_type
    1. pinggy_config_get_type_len
    1. pinggy_config_get_udp_type
    1. pinggy_config_get_udp_type_len
    1. pinggy_config_get_tcp_forward_to
    1. pinggy_config_get_tcp_forward_to_len
    1. pinggy_config_get_udp_forward_to
    1. pinggy_config_get_udp_forward_to_len
    1. pinggy_tunnel_connect
    1. pinggy_tunnel_connect_blocking
    1. pinggy_tunnel_start_forwarding
    1. pinggy_tunnel_start_forwarding_blocking
    1. pinggy_tunnel_set_on_connected_callback
    1. pinggy_tunnel_set_on_authenticated_callback
    1. pinggy_tunnel_set_on_authentication_failed_callback
* Functions added:
    1. pinggy_config_add_forwarding
    1. pinggy_config_add_forwarding_simple
    1. pinggy_config_set_forwardings
    1. pinggy_config_reset_forwardings
    1. pinggy_config_get_forwardings
    1. pinggy_config_get_forwardings_len
    1. pinggy_tunnel_start_non_blocking
    1. pinggy_tunnel_get_state
    1. pinggy_config_get_webdebugger_addr
    1. pinggy_config_get_webdebugger
    1. pinggy_config_set_webdebugger_addr
    1. pinggy_config_set_webdebugger
    1. pinggy_tunnel_get_webdebugging_addr
    1. pinggy_tunnel_get_webdebugging_addr_len
* Functions renamed:
    1. pinggy_tunnel_request_primary_forwarding_blocking -> pinggy_tunnel_start_forwarding_blocking
    1. pinggy_tunnel_request_primary_forwarding -> pinggy_tunnel_start_forwarding
    1. pinggy_tunnel_set_primary_forwarding_succeeded_callback -> pinggy_tunnel_set_on_forwarding_succeeded_callback -> pinggy_tunnel_set_on_tunnel_established_callback
    1. pinggy_tunnel_set_primary_forwarding_failed_callback -> pinggy_tunnel_set_on_forwarding_failed_callback -> pinggy_tunnel_set_on_tunnel_failed_callback
    1. pinggy_tunnel_set_on_forwarding_changed_callback -> pinggy_tunnel_set_on_forwardings_changed_callback
* Function signature changed:
    1. pinggy_tunnel_start_web_debugging
* Callback removed:
    1. pinggy_on_connected_cb_t
    1. pinggy_on_authenticated_cb_t
    1. pinggy_on_authentication_failed_cb_t
* Modified callback signature:
    1. pinggy_on_additional_forwarding_succeeded_cb_t
    1. pinggy_on_additional_forwarding_failed_cb_t
* Renamed callback signature:
    1. pinggy_on_primary_forwarding_succeeded_cb_t -> pinggy_on_forwarding_succeeded_cb_t -> pinggy_on_tunnel_established_cb_t
    1. pinggy_on_primary_forwarding_failed_cb_t -> pinggy_on_forwarding_failed_cb_t -> pinggy_on_tunnel_failed_cb_t
    1. pinggy_on_forwarding_changed_cb_t -> pinggy_on_forwardings_changed_cb_t