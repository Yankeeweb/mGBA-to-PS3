# mGBA PPU core initialization test

Enlaza el core GBA de mGBA con un frontend PPU y ejecuta:
- mCoreCreate(mPLATFORM_GBA)
- mCoreInitConfig(core, "ps3")
- core->init(core)
- comprobación de resolución base 240×160
- core->deinit(core) tras init exitoso

Registra etapas en /dev_hdd0/tmp/mgba_ps3_core_init.txt. No carga ROM ni inicializa RSX, audio, mando o SPU. No instalar el PKG antes de inspeccionarlo con PkgLens.
