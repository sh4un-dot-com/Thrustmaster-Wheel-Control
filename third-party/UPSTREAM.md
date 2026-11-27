# Bundled Thrustmaster Linux driver

The driver and initializer are unmodified snapshots. Both source trees
are included so the release archive can be built without Git or a network
connection once the kernel build dependencies are installed.

| Component | Upstream revision | License file |
| --- | --- | --- |
| hid-tmff2 | [de19c2c3a18e9d1d3dc4e89eae13d8413e3353d2](https://github.com/Kimplul/hid-tmff2/tree/de19c2c3a18e9d1d3dc4e89eae13d8413e3353d2) | [GPL version 3 text](hid-tmff2/LICENSE) |
| hid-tminit | [8c4547288a6c182ed4ff131e36f710f11a76c4a9](https://github.com/Kimplul/hid-tminit/tree/8c4547288a6c182ed4ff131e36f710f11a76c4a9) | [GPL version 2 text](hid-tmff2/deps/hid-tminit/LICENSE) |

The initializer is at the exact revision in the upstream
`deps/hid-tminit` gitlink. Preserve the upstream license files and
individual source notices when updating either tree. The packaged DKMS
configuration and kernel toolchain selection live in
[`packaging/hid-tmff2`](../packaging/hid-tmff2/).
