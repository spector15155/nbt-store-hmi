# NBT Store HMI

iDrive client for NBT Core API 1. The HMI starts a bounded Core worker for inventory,
load, unload and autostart. The Bluetooth connection can be offline.
The agent startup module remains a separate library inside the Core distribution.

Build this revision as the `hmi` submodule of [nbt-core](https://github.com/spector15155/nbt-core).
From the Core checkout run `make ui-preview` with QNX 6.5 and Python 3.
The integration tests are in tests/test_ui_hmi.py and tests/test_reader_spawn.py.

## Signed Store package

In Android 0.4.0-beta.2 or newer open **Core and Store versions**, select **iDrive Store**
and choose the offline build or a GitHub preview. Local files open via **Open .nbtpkg**.
The app verifies the system signature and presents the selected version before installation.
Use ENET for independent Store installation. Bluetooth Store transfer still needs the
installed Core to recognize the Store archive. Ordinary plugins cannot write the Store paths.

Publish the Store package from the Core build checkout with
`python tools/system_packages.py nbt-store-hmi PATH_TO_STORE_ASSETS dist/store`.
The input has store, manual, recovery, store-install, store-lifecycle and store-unload
directories. Core binaries are not inputs. Attach nbt-store-hmi.nbtpkg to a release
whose numeric version matches the signed HMI version.
