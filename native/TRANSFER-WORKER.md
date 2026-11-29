# Optional PSNHUB Manager transfer worker

The worker-enabled Manager starts an outbound connection to the PSNHUB Transfer Service. This lets an invited Retail Uploader tester use an enrolled console without running a worker on the operator's PC. It uses the existing Garlic SaveMgr and PPR oracle on the enrolled PS5. The retail destination runs its native Data Transfer interface.

## Build

Use the normal PS5 payload SDK, existing generated Manager assets and SQLite object, and a PS5-target libcurl build with WSS, OpenSSL, and its static dependencies. Obtain the pinned oracle from `poc/ncdt_oracle/ncdt_oracle_server.elf` in [GarlicTransfer revision c00caeba](https://github.com/earthonion/GarlicTransfer/tree/c00caeba4846a6d9fb702feeb85c616efa78a552). The build verifies its SHA-256. Source and GPL license are available in that revision.

```sh
make -C native build/PSN-HUB-Manager-worker.elf \
  TRANSFER_CURL_DIR=/path/to/ps5/curl-prefix \
  TRANSFER_CA_BUNDLE=/path/to/trusted-ca-bundle.pem \
  TRANSFER_ORACLE_ELF=/path/to/ncdt_oracle_server.elf
```

`TRANSFER_CURL_LIBS` can supply the flags required by the chosen PS5 libcurl build. The regular Manager target remains available.

## Enroll a console

The worker-enabled Manager defaults to `wss://psnhub-transfer.onrender.com`. The ELF includes the CA bundle for that broker. A custom broker still requires a trusted CA bundle at `/data/psn-hub/transfer-ca.pem`. Create `/data/psn-hub/transfer-worker.conf` as a regular file with permissions `0600`. For the PSNHUB broker, enter only the private worker key on one line. For a different broker, put its WSS hostname on the first line and its worker key on the second:

```text
wss://your-broker.example
YOUR_OPERATOR_WORKER_SECRET
```

Use a hostname without a path or port and a worker secret of 32–160 letters, digits, hyphens, or underscores. Keep the worker secret private and use a different tester invite. The ELF does not contain the secret. Loading the worker-enabled ELF with this file opts the console in. The Manager starts the embedded save engine and oracle if necessary. It checks both before registration and validates the broker certificate and hostname. Remove the configuration file and restart Manager to opt out.

After launching the ELF, check `https://psnhub-transfer.onrender.com/v1/status` for a free worker. Invited testers use the configured Windows Retail Uploader and select their retail PS5 on their own LAN. Community Saves continues to use its separate catalogue and publishing flow.

Only trust broker operators and testers you authorize. The relay accepts fixed-size oracle input and specific save inspection/preparation operations on the local helper. It rejects install, delete, arbitrary-file, and arbitrary-port operations. Keep other SaveMgr sessions closed while this console is serving jobs.

Build and verify the worker ELF on owned hardware before replacing the standard Manager release. A live retail transfer still requires a supervised test.
