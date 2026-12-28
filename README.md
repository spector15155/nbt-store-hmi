# NBT Store HMI

iDrive client for NBT Core API 1. The HMI starts a bounded Core worker for inventory,
load, unload and autostart. The Bluetooth connection can be offline.
The agent startup module remains a separate library inside the Core distribution.

Build this revision as the `hmi` submodule of [nbt-core](https://github.com/spector15155/nbt-core).
From the Core checkout run `make ui-preview` with QNX 6.5 and Python 3.
The integration tests are in tests/test_ui_hmi.py and tests/test_reader_spawn.py.

For the first preview use the matching signed Android release kit for installation.
The Store archive is protected by the native installer. It cannot be installed by a generic third-party package.
