# MultiUserClient

The plugin supplies 33 runtime behaviors, the Manage Distributed Classes editor callback and the multiuser manager. Load CK2_3D, VSManager2 and MultiUserClient before creating the CK context. The host must use matching NeMo2 headers and libraries.

## Connecting

VSManager2 registers the Network Module parameter. On context initialization the multiuser manager registers Virtools Client Multiuser Module. Supply Connect To Server with two data arrays.

- In Hosts, put one `host:port` string per row in column zero.
- In Modules, use a Network Module parameter column and select Virtools Client Multiuser Module.

Pass the returned connection ID to the session behaviors. The network manager processes traffic on the engine thread. Install `NK2` and, when built, `VCrypt` in `Bin/` alongside `CK2` and `VxMath`. Keep `vsmanager2` and `vs2_embedded` in `Managers/`.

Connect To Server sends login and session data in clear text. Connect To Server Secured uses TLS by default and requires a trusted certificate for the server name. A host that needs the legacy protocol can register a `VSMVCrypt` provider through `VSManager2::SetVCrypt`. This mode encrypts only the password field. The provider must remain valid while registered.

A standalone host can still supply its own `MUConnection` through `CKMultiuserManager::SetConnection`. Remove the entry before destroying the connection. Keep each reply valid until `EndCommand`. A negative session count indicates that the list is pending.

## Distributed objects

Obtain the manager through `CKContext::GetManagerByGuid(MULTIUSER_MANAGER_GUID)`. Call `SetClasses` on each peer before creating or joining a session. Use the same class names, property order and types on both peers. The server assigns class IDs by name. A class has up to 32 properties, one per bit of the update mask. The editor callback belongs to the host.

Use `MU_VALUE` for behavior parameters. Bind a vector to `MU_POSITION` or `MU_SCALE`, or a quaternion to `MU_ROTATION`, to exchange a 3D entity's transform. The owner publishes changed fields at the prediction period. Other peers receive Distributed Object Created and use Bind Distributed Object to attach a local object by ID. The owner can release it and another peer can take control. [DistributedObjects.cpp](DistributedObjects.cpp) handles field updates and lifecycle events.

The codec accepts strings and the fixed-size values listed in [MultiuserParameters.cpp](MultiuserParameters.cpp). See [Prediction.cpp](Prediction.cpp) for sampling, interpolation, extrapolation and animation updates.

## Tests

From a recursive NeMo2 checkout with Python 3 available, run

```sh
cmake -S . -B build/multiuser -DNEMO_MODULES="MultiUserClient;VS2Embedded" -DCKBB_BUILD_TESTS=ON -DCKBB_TEST_MODULES=MultiUserClient -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/multiuser --config Release --target multiuser_declarations multiuser_connection multiuser_network
ctest --test-dir build/multiuser -C Release -R "multiuser_|vsmanager2_declarations|vs2_embedded_declarations|vsmanager2_vcrypt" --output-on-failure
```

- `multiuser_declarations`, `vsmanager2_declarations` and `vs2_embedded_declarations` check 34, 9 and 5 declarations respectively. The client test also checks disconnected behavior and time conversion.
- `multiuser_connection` checks callbacks, command results, message cursors, prediction inputs, timeouts and listener cleanup using a host connection.
- `multiuser_loopback` launches [MultiUserServer](tests/MultiUserServer.cpp) on a temporary loopback port. [NetworkTests.cpp](tests/NetworkTests.cpp) drives two contexts through the registered behaviors. The session test uses a disposable room password. The fixture distinguishes an optional password from a parameter block by checking the remaining length, which can be ambiguous with arbitrary metadata. It provides no account authentication. It is excluded from installation.
- `multiuser_embedded` starts the embedded server. `multiuser_prediction_math` checks the prediction calculations and `multiuser_prediction` runs the network test with prediction enabled.
- With OpenSSL available, build `vcrypt_files` to check file and buffer transfers. `vsmanager2_vcrypt` checks the legacy login protocol. `multiuser_tls` also requires the OpenSSL command-line tool.
