# Signatures & offsets

Everything AuraLB needs to find a function or a field inside Minecraft Bedrock.

Generated from the source on 2026-12-06 — do not edit by hand,
run `python3 Sig/generate_offsets.py` instead. Two files are the source of truth:

| file | holds |
|---|---|
| `src/SDK/OffsetProvider.hpp` | direct offsets, vtable indexes and the sig-scanned ones |
| `src/SDK/SigManager.hpp` | the function signatures that are resolved by pattern scan |

**70** live offsets, **67** live signatures, plus 0 offsets and 24 signatures kept commented out (old versions, or values that were replaced by a vtable index).

## How they are used

| macro | what it does |
|---|---|
| `DEFINE_FIELD(name, value)` | a constant. A small number is a **vtable index**, a `0x...` value is a **byte offset** into the class. |
| `DEFINE_INDEX_FIELD(name, sig, n, kind)` | resolves `sig`, reads the `int` (or the type given to the `_TYPED` variant) at `+n`, and with `OffsetType::Index` divides it by 8 to get the vtable slot. |
| `DEFINE_SIG(name, sig, kind, n)` | `Sig` stores the address of the match, `RefSig` stores the target of the `call`/`lea` at that match, relative to `+n`. |

A signature is a byte pattern where `?` is a wildcard nibble or byte, e.g.
`48 8B ? ? ? ? ? FF 15 ? ? ? ?`.

## Offsets

Sorted by name. "Kind" is my reading of the value: a bare decimal is a vtable
index or a tiny offset, a hex value is a byte offset.

| name | value | kind |
|---|---|---|
| `Actor_baseTick` | `25` | vtable index |
| `Actor_mContainerManagerModel` | `0x5c8` | field offset |
| `Actor_mDestroying` | `0xb4a` | field offset |
| `Actor_mEntityIdentifier` | `0x260` | field offset |
| `Actor_mGameMode` | `0xac8` | field offset |
| `Actor_mLevel` | `0x200` | field offset |
| `Actor_mLocalName` | `0xbe8` | field offset |
| `Actor_mSerializedSkin` | `0xad8` | field offset |
| `Actor_mSupplies` | `0x5e0` | field offset |
| `Actor_mSwinging` | `0x434` | field offset |
| `Actor_mSwingProgress` | `0x410` | field offset |
| `Actor_swing` | `109` | vtable index |
| `bgfx_context_m_renderCtx` | `0x1EBF2D0` | field offset |
| `bgfx_d3d12_RendererContextD3D12_m_commandQueue` | `0xCC9268` | field offset |
| `Block_mLegacy` | `0x68` | field offset |
| `Block_mRuntimeId` | `0xC0` | field offset |
| `BlockLegacy_BlockFlags` | `0x164` | field offset |
| `BlockLegacy_getCollisionShape` | `4` | vtable index |
| `BlockLegacy_mayPlaceOn` | `68` | vtable index |
| `BlockLegacy_mBlockId` | `0x17e` | field offset |
| `BlockLegacy_mMaterial` | `0x28` | field offset |
| `BlockLegacy_mName` | `0xE8` | field offset |
| `BlockLegacy_mTileName` | `0x8` | field offset |
| `BlockPalette_mLevel` | `0x80` | field offset |
| `BlockSource_clip` | `51` | vtable index |
| `BlockSource_getChunk` | `41` | vtable index |
| `BlockSource_mBuildHeight` | `(uint8_t)0x38` | cast constant |
| `BlockSource_setBlock` | `32` | vtable index |
| `ClientInputHandler_mMappingFactory` | `0x48` | field offset |
| `ClientInputMappingFactory_mKeyboardRemappingLayout` | `0x110` | field offset |
| `ClientInstance_getBlockSource` | `29` | vtable index |
| `ClientInstance_getInputHandler` | `299` | vtable index |
| `ClientInstance_getLevelRenderer` | `185` | vtable index |
| `ClientInstance_getLocalPlayer` | `30` | vtable index |
| `ClientInstance_getOptions` | `172` | vtable index |
| `ClientInstance_getScreenName` | `243` | vtable index |
| `ClientInstance_grabMouse` | `306` | vtable index |
| `ClientInstance_mGuiData` | `0x668` | field offset |
| `ClientInstance_mMinecraftSim` | `0x1D0` | field offset |
| `ClientInstance_mPacketSender` | `0x1F0` | field offset |
| `ClientInstance_mViewMatrix` | `0x438` | field offset |
| `ClientInstance_playUi` | `316` | vtable index |
| `ClientInstance_releaseMouse` | `307` | vtable index |
| `ClientInstance_setDisableInput` | `305` | vtable index |
| `ContainerManagerModel_getContainerType` | `(uint8_t)3` | cast constant |
| `ContainerManagerModel_getSlot` | `(uint8_t)9` | cast constant |
| `ContainerScreenController_tryExit` | `12` | vtable index |
| `GameMode_buildBlock` | `6` | vtable index |
| `GameSession_mEventCallback` | `(uint8_t)0x50` | cast constant |
| `ItemStack_reInit` | `3` | vtable index |
| `Level_getPlayerList` | `319` | vtable index |
| `Level_getPlayerMovementSettings` | `304` | vtable index |
| `Level_getRuntimeActorList` | `325` | vtable index |
| `Level_mHitResult` | `0x1e0` | field offset |
| `Level_mLevelData` | `0x80` | field offset |
| `LevelChunk_mSubChunks` | `0x1c8` | field offset |
| `LevelData_mTick` | `0x328` | field offset |
| `LevelRenderer_mRendererPlayer` | `0x480` | field offset |
| `LevelRendererPlayer_mCameraPos` | `0x9C4` | field offset |
| `LevelRendererPlayer_mFovX` | `0xF50` | field offset |
| `LevelRendererPlayer_mFovY` | `0xF64` | field offset |
| `MinecraftGame_mMouseGrabbed` | `0x1F8` | field offset |
| `MinecraftGame_mProfanityContext` | `0x1D8` | field offset |
| `MinecraftGame_mXuid` | `0x270` | field offset |
| `MinecraftSim_mGameSession` | `0xd0` | field offset |
| `MinecraftSim_mGameSim` | `0xe8` | field offset |
| `MinecraftSim_mRenderSim` | `0xf0` | field offset |
| `MinecraftUIRenderContext_drawImage` | `7` | vtable index |
| `PlayerInventory_mContainer` | `0xb8` | field offset |
| `UIProfanityContext_mEnabled` | `0x1A` | field offset |

## Signatures

Sorted by name.

| name | kind | rel. offset | signature |
|---|---|---|---|
| `Actor_canSee` | signature | 0 | `41 57 41 56 56 57 53 48 81 EC ? ? ? ? 44 89 C3 48 89 D6 48 89 CF 48 8B 89 ? ? ? ? 8B 41...` |
| `Actor_getNameTag` | signature | 0 | `56 48 83 EC ? 48 8B 81 ? ? ? ? 48 85 C0 74 ? 8B 50 ? ? ? ? 29 CA 81 E2 ? ? ? ? 48 8D 05` |
| `Actor_setNameTag` | signature | 0 | `56 57 48 83 EC ? 48 89 CE 48 8B 89 ? ? ? ? 48 85 C9 0F 84 ? ? ? ? 48 89 D7` |
| `ActorAnimationControllerPlayer_applyToPose` | signature | 0 | `55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC ? ? ? ? 48 8D AC 24 ? ? ? ? 44 0F 29 9D ? ...` |
| `ActorShaderManager_setupShaderParameters` | signature | 0 | `55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC ? ? ? ? 48 8D AC 24 ? ? ? ? 44 0F 29 BD ? ...` |
| `BlockReach` | signature | 0 | `F3 0F 10 05 ? ? ? ? EB ? 48 8B 79` |
| `BlockSource_fireBlockChanged` | signature | 0 | `41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC ? 48 8B 81 ? ? ? ? 48 39 81 ? ? ? ? 0F 84 ...` |
| `BobHurt` | signature | 0 | `56 57 55 53 48 81 EC ? ? ? ? 44 0F 29 8C 24 ? ? ? ? 44 0F 29 84 24 ? ? ? ? 0F 29 BC 24 ...` |
| `CameraComponent_applyRotation` | signature | 0 | `7E ? 0F 57 FF F3 0F 2A F8` |
| `CameraDirectLookSystemUtil_handleLookInput` | signature | 0 | `56 48 83 EC 30 0F 29 74 24 ? 4C 89 C6 F3 0F 10 05` |
| `checkBlocks` | signature | 0 | `48 8D 1D ? ? ? ? 48 89 5C 24 ? C6 44 24 ? 00 48 C7 44 24 ? 00 00 00 00` |
| `ClientInstance_isPreGame` | signature | 0 | `48 83 EC ? ? ? ? 48 8B 80 ? ? ? ? FF 15 ? ? ? ? 48 85 C0 0F 94 C0` |
| `ClientInstance_mBgfx` | signature | 3 | `4C 8B 35 ? ? ? ? 49 8D 8E` |
| `ComplexInventoryTransaction_vtable` | signature | 3 | `48 8D 05 ? ? ? ? ? ? ? 48 83 C1 ? E8 ? ? ? ? 40 F6 C7 ? 74 ? BA ? ? ? ? 48 89 F1 E8 ? ?...` |
| `ConcreteBlockLegacy_getCollisionShapeForCamera` | signature | 0 | `41 56 56 57 53 48 83 EC ? 0F 29 7C 24 ? 0F 29 74 24 ? 48 89 D6 48 8B BC 24` |
| `ConnectionRequest_create` | signature | 0 | `55 41 56 56 57 53 48 81 EC ? ? ? ? 48 8D AC 24 ? ? ? ? 48 C7 85 ? ? ? ? ? ? ? ? 4C 89 C...` |
| `ConnectionRequest_create_DefaultInputMode` | signature | 0 | `? ? ? 48 8B 80 ? ? ? ? FF 15 ? ? ? ? 31 C9 83 F8 ? 0F 94 C1 8D 0C 4D` |
| `ConnectionRequest_create_DeviceModel` | signature | 0 | `? ? ? 48 83 C2 ? 48 8D 8D ? ? ? ? E8 ? ? ? ? 90 48 8D 15` |
| `ConnectionRequest_create_DeviceOS` | signature | 0 | `FF 15 ? ? ? ? 90 89 C2 48 8D 8D ? ? ? ? E8 ? ? ? ? 90 48 8D 15 ? ? ? ? 48 8D 8D ? ? ? ?...` |
| `ContainerScreenController_handleAutoPlace` | signature | 0 | `55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC ? ? ? ? 48 8D AC 24 ? ? ? ? 48 C7 85 ? ? ?...` |
| `ContainerScreenController_tick` | signature | 0 | `55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC ? ? ? ? 48 8D AC 24 ? ? ? ? 0F 29 75 ? 48 ...` |
| `EnchantUtils_getEnchantLevel` | signature | 0 | `56 57 53 48 81 EC ? ? ? ? 89 CB 48 8B 4A ? 31 F6` |
| `FluxSwing` | signature | 0 | `41 0F 11 47 ? E9 ? ? ? ? 48 89 9E` |
| `GameMode_baseUseItem` | signature | 0 | `55 41 57 41 56 41 54 56 57 53 48 81 EC 50 01 00 00 48 8D AC 24 ? ? ? ? 48 C7 85 ? ? ? ?...` |
| `GameMode_getDestroyRate` | signature | 0 | `56 57 48 83 EC ? 0F 29 74 24 ? 48 89 CE 48 8B 49 ? E8 ? ? ? ? 0F 28 F0` |
| `GetCollisionShapeActorProxy_getFeetAttachPos` | signature | 0 | `41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC ? 0F 29 74 24 ? 48 89 D6 41 8D 40` |
| `GetSpeedInAirWithSprint` | signature | 0 | `41 C7 40 ? ? ? ? ? 31 C0` |
| `glm_rotateRef` | signature | 0 | `E8 ? ? ? ? 0F 28 ? ? ? ? ? 48 8B ? C6 40 38` |
| `glm_translateRef` | signature | 0 | `E8 ? ? ? ? E9 ? ? ? ? 40 84 ? 0F 84 ? ? ? ? 83 FF` |
| `glm_translateRef2` | signature | 0 | `E8 ? ? ? ? C6 46 ? ? F3 0F 11 74 24 ? F3 0F 10 1D` |
| `GuiData_displayClientMessage` | signature | 0 | `55 56 53 48 81 EC ? ? ? ? 48 8D AC 24 ? ? ? ? 48 C7 85 ? ? ? ? ? ? ? ? 44 88 CB` |
| `HoverTextRenderer_render` | signature | 0 | `55 56 57 53 48 81 EC ? ? ? ? 48 8D AC 24 ? ? ? ? 44 0F 29 8D ? ? ? ? 44 0F 29 85 ? ? ? ...` |
| `InventoryTransaction_addAction` | signature | 0 | `55 41 57 41 56 41 54 56 57 53 48 81 EC ? ? ? ? 48 8D AC 24 ? ? ? ? 48 C7 85 ? ? ? ? ? ?...` |
| `ItemInHandRenderer_render_bytepatch` | signature | 0 | `F3 0F 59 05 ? ? ? ? 0F 57 C9 ? ? ? ? 41 0F 10 5F` |
| `ItemInHandRenderer_renderItem_bytepatch2` | signature | 0 | `8B 40 ? 89 86 ? ? ? ? 48 8D BE` |
| `ItemReleaseInventoryTransaction_vtable` | signature | 3 | `4C 8D 3D ? ? ? ? 4C 8D A6` |
| `ItemRenderer_render` | signature | 0 | `55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC ? ? ? ? 48 8D AC 24 ? ? ? ? 44 0F 29 95 ? ...` |
| `ItemStack_getCustomName` | signature | 0 | `56 57 48 83 EC 28 48 89 D6 48 8B 41 ? 48 85 C0 74 ? 48 89 CF` |
| `ItemStack_vTable` | signature | 3 | `48 8D 05 ? ? ? ? ? ? ? 0F B6 81 ? ? ? ? FE C8 3C ? 77 ? 48 8D 91 ? ? ? ? 48 8B 81 ? ? ?...` |
| `ItemUseInventoryTransaction_vtable` | signature | 3 | `48 8D 05 ? ? ? ? 48 89 85 ? ? ? ? 8B 45 ? 89 85 ? ? ? ? C6 85` |
| `ItemUseOnActorInventoryTransaction_vtable` | signature | 3 | `48 8D 05 ? ? ? ? ? ? ? 0F 10 43 ? 0F 11 47` |
| `JSON_parse` | signature | 0 | `48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 48 89 7C 24 ? 41 56 48 83 EC ? 48 83 7A` |
| `LevelRenderer_renderLevel` | signature | 0 | `55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC ? ? ? ? 48 8D AC 24 ? ? ? ? 44 0F 29 9D ? ...` |
| `MinecraftGame_instance` | signature | 3 | `48 89 15 ? ? ? ? 49 8B 40` |
| `MinecraftPackets_createPacket` | signature | 0 | `56 48 83 EC ? 48 89 CE 81 FA` |
| `Mob_getCurrentSwingDuration` | signature | 0 | `56 57 53 48 83 EC 20 89 D3 48 89 CE BA 03 00 00 00 E8 ? ? ? ? 48 85 C0` |
| `Mob_JumpFromGroundRequestComponentPatch` | signature | 0 | `C7 46 ? ? ? ? ? 48 83 C4 ? 5E C3 ? ? ? ? ? ? ? ? ? ? ? ? ? ? 41 57` |
| `MouseDevice_feed` | signature | 0 | `41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC ? 44 89 CF 44 89 C3 89 D5 48 89 CE 44 0F B...` |
| `NetherNetConnector_runEvents` | signature | 0 | `55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC ? ? ? ? 48 8D AC 24 ? ? ? ? 0F 29 B5 ? ? ?...` |
| `NetworkStackItemDescriptor_ctor` | signature | 0 | `55 56 57 53 48 83 EC ? 48 8D 6C 24 ? 48 C7 45 ? ? ? ? ? 48 89 D6 48 89 CB 0F B6 7A ? 48...` |
| `PlayerMovement_clearInputStateInlined` | signature | 0 | `75 ? 4C 89 6C 24 ? 8B 4C 24` |
| `PlayerMovement_clearInputStateInlined2` | signature | 0 | `E9 ? ? ? ? 48 8D 0D ? ? ? ? 4C 89 CB 49 89 D6` |
| `PlayerMovement_clearInputStateInlined3` | signature | 0 | `0F 84 ? ? ? ? 48 89 7C 24 ? 0F 10 45` |
| `RakNet_RakPeer_runUpdateCycle` | signature | 0 | `55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC ? ? ? ? 48 8D AC 24 ? ? ? ? 66 0F 7F B5 ? ...` |
| `RakNet_RakPeer_sendImmediate` | signature | 0 | `41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC ? ? ? ? 44 89 CD 44 89 C6` |
| `Reach` | signature | 0 | `F3 0F 10 3D ? ? ? ? EB ? F3 0F 10 3D ? ? ? ? ? ? ? 48 8B 80` |
| `ResourcePackManager_composeFullStackBp` | signature | 0 | `0F 85 ? ? ? ? 48 83 BD ? ? ? ? ? 75 ? 48 83 BD` |
| `ScreenView_setupAndRender` | signature | 0 | `55 41 57 41 56 41 55 41 54 56 57 53 B8 ? ? ? ? E8 ? ? ? ? 48 29 C4 48 8D AC 24 ? ? ? ? ...` |
| `SimulatedPlayer_simulateJump` | signature | 0 | `56 57 48 83 EC ? 48 89 CE 48 8B 01 48 8B 80 ? ? ? ? FF 15 ? ? ? ? 84 C0 0F 84` |
| `SneakMovementSystem_tickSneakMovementSystem` | signature | 0 | `83 E1 ? 88 48` |
| `SneakMovementSystem_tickSneakMovementSystem2` | signature | 0 | `? ? ? 83 E1 ? 41 89 CA ? ? ? 44 88 50` |
| `TapSwingAnim` | signature | 5 | `F3 44 0F 59 05 ? ? ? ? F3 0F 10 05 ? ? ? ? 0F 13 85` |
| `tickEntity_ItemUseSlowdownModifierComponent` | signature | 0 | `56 57 53 48 83 EC 40 0F 29 74 24 ? 4C 89 C6 48 89 CF` |
| `Unknown_renderBlockOverlay` | signature | 0 | `0F 84 ? ? ? ? 48 8D 45 ? 48 89 44 24 ? 48 8D 4D ? 48 8B 55` |
| `Unknown_renderNametag` | signature | 0 | `55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC ? ? ? ? 48 8D AC 24 ? ? ? ? 44 0F 29 95 ? ...` |
| `Unknown_updatePlayerFromCamera` | signature | 0 | `41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC ? ? ? ? 44 0F 29 94 24 ? ? ? ? 44 0F 29 8C...` |
| `WaterBlockLegacy_getCollisionShapeForCamera` | signature | 0 | `48 89 D0 0F 57 C0 ? ? ? 48 C7 42 ? 00 00 00 00 C3` |

## Signature scanned fields

These resolve a signature and then read the offset out of the code, so they
work across game versions where the struct layout moved.

| name | type | reads | result | state |
|---|---|---|---|---|
| `Actor_baseTick` | `int` | index at +3 | vtable index (/8) | disabled |
| `Actor_mContainerManagerModel` | `int` | field offset at +3 | byte offset | disabled |
| `Actor_mDestroying` | `int` | field offset at +3 | byte offset | disabled |
| `Actor_mGameMode` | `int` | field offset at +3 | byte offset | disabled |
| `Actor_mHurtTimeComponent` | `int` | field offset at +3 | byte offset | disabled |
| `Actor_mLevel` | `int` | field offset at +3 | byte offset | disabled |
| `Actor_mSerializedSkin` | `int` | field offset at +3 | byte offset | disabled |
| `Actor_mSupplies` | `int` | field offset at +3 | byte offset | disabled |
| `Actor_mSwinging` | `int` | field offset at +2 | byte offset | disabled |
| `Actor_swing` | `int` | index at +3 | vtable index (/8) | disabled |
| `BedrockPlatformUWP_mcGame` | `uint8_t` | field offset at +3 | byte offset | disabled |
| `bgfx_context_m_renderCtx` | `int` | field offset at +3 | byte offset | disabled |
| `bgfx_d3d12_RendererContextD3D12_m_commandQueue` | `int` | field offset at +3 | byte offset | disabled |
| `BlockLegacy_getCollisionShape` | `uint8_t` | index at +3 | vtable index (/8) | disabled |
| `BlockLegacy_mayPlaceOn` | `int` | index at +3 | vtable index (/8) | disabled |
| `BlockLegacy_mBlockId` | `int` | field offset at +4 | byte offset | disabled |
| `BlockSource_clip` | `int` | index at +3 | vtable index (/8) | disabled |
| `BlockSource_getChunk` | `int` | index at +3 | vtable index (/8) | disabled |
| `BlockSource_mBuildHeight` | `uint8_t` | field offset at +3 | byte offset | disabled |
| `BlockSource_setBlock` | `int` | index at +3 | vtable index (/8) | disabled |
| `Bone_mPartModel` | `int` | field offset at +2 | byte offset | disabled |
| `ClientInputHandler_mMappingFactory` | `uint8_t` | field offset at +3 | byte offset | disabled |
| `ClientInputMappingFactory_mKeyboardMouseSettings` | `int` | field offset at +3 | byte offset | disabled |
| `ClientInstance_getBlockSource` | `int` | index at +3 | vtable index (/8) | disabled |
| `ClientInstance_getInputHandler` | `int` | index at +3 | vtable index (/8) | disabled |
| `ClientInstance_getLocalPlayer` | `int` | index at +3 | vtable index (/8) | disabled |
| `ClientInstance_getMouseGrabbed` | `int` | index at +3 | vtable index (/8) | disabled |
| `ClientInstance_getOptions` | `int` | index at +3 | vtable index (/8) | disabled |
| `ClientInstance_getScreenName` | `int` | index at +3 | vtable index (/8) | disabled |
| `ClientInstance_grabMouse` | `int` | index at +3 | vtable index (/8) | disabled |
| `ClientInstance_mGuiData` | `int` | field offset at +3 | byte offset | disabled |
| `ClientInstance_mLevelRenderer` | `int` | field offset at +3 | byte offset | disabled |
| `ClientInstance_mMinecraftSim` | `int` | field offset at +3 | byte offset | disabled |
| `ClientInstance_mPacketSender` | `int` | field offset at +3 | byte offset | disabled |
| `ClientInstance_releaseMouse` | `int` | index at +3 | vtable index (/8) | disabled |
| `ClientInstance_setDisableInput` | `int` | index at +3 | vtable index (/8) | disabled |
| `Container_getItem` | `uint8_t` | index at +3 | vtable index (/8) | disabled |
| `ContainerManagerModel_getContainerType` | `uint8_t` | index at +3 | vtable index (/8) | disabled |
| `ContainerManagerModel_getSlot` | `uint8_t` | index at +3 | vtable index (/8) | disabled |
| `GameSession_mEventCallback` | `uint8_t` | field offset at +3 | byte offset | disabled |
| `Level_getHitResult` | `int` | index at +3 | vtable index (/8) | disabled |
| `Level_getLevelData` | `int` | index at +3 | vtable index (/8) | disabled |
| `Level_getPlayerList` | `int` | index at +3 | vtable index (/8) | disabled |
| `Level_getPlayerMovementSettings` | `int` | index at +3 | vtable index (/8) | disabled |
| `LevelChunk_mSubChunks` | `int` | field offset at +3 | byte offset | disabled |
| `LevelData_mTick` | `int` | field offset at +3 | byte offset | disabled |
| `LevelRenderer_mRendererPlayer` | `int` | field offset at +3 | byte offset | disabled |
| `LevelRendererPlayer_mCameraPos` | `int` | field offset at +4 | byte offset | disabled |
| `LevelRendererPlayer_mFovX` | `int` | field offset at +3 | byte offset | disabled |
| `LevelRendererPlayer_mFovY` | `int` | field offset at +2 | byte offset | disabled |
| `MainView_bedrockPlatform` | `int` | field offset at +3 | byte offset | disabled |
| `MinecraftGame_mClientInstances` | `int` | field offset at +3 | byte offset | disabled |
| `MinecraftGame_mMouseGrabbed` | `int` | field offset at +2 | byte offset | disabled |
| `MinecraftGame_mProfanityContext` | `int` | field offset at +4 | byte offset | disabled |
| `MinecraftGame_playUi` | `int` | index at +3 | vtable index (/8) | disabled |
| `MinecraftSim_mGameSession` | `int` | field offset at +3 | byte offset | disabled |
| `MinecraftSim_mGameSim` | `int` | field offset at +3 | byte offset | disabled |
| `MinecraftSim_mRenderSim` | `int` | field offset at +3 | byte offset | disabled |
| `PlayerInventory_mContainer` | `int` | field offset at +3 | byte offset | disabled |
| `UIProfanityContext_mEnabled` | `uint8_t` | field offset at +2 | byte offset | disabled |

## Disabled signatures

Kept in `SigManager.hpp` but commented out — either an older pattern or one that
was replaced by a vtable index. Listed so a broken build can be traced back.

| name | kind | note |
|---|---|---|
| `Actor_getStatusFlag` | signature | disabled |
| `Actor_setPosition` | signature | disabled |
| `ActorRenderDispatcher_render` | signature | disabled |
| `BaseAttributeMap_getInstance` | signature | disabled |
| `ClientInstance_getScreenName` | signature | disabled |
| `ClientInstance_grabMouse` | signature | disabled |
| `ClientInstance_releaseMouse` | signature | disabled |
| `ConnectionRequest_create_CurrentInputMode` | signature | disabled |
| `ConnectionRequest_getdeviceos` | signature | disabled |
| `FastEat` | signature | disabled |
| `FovHk` | signature | disabled |
| `GammaSig` | signature | disabled |
| `InputModeBypass` | signature | disabled |
| `InputModeBypassFix` | signature | disabled |
| `ItemInHandRenderer_renderItem_bytepatch` | signature | disabled |
| `ItemPositionConst` | signature | disabled |
| `JSON_toStyledString` | signature | disabled |
| `Keyboard_feed` | signature | disabled |
| `Level_getRuntimeActorList` | signature | disabled |
| `MainView_instance` | signature | disabled |
| `mce_framebuilder_RenderItemInHandDescription_ctor` | signature | disabled |
| `Mob_getJumpControlComponent` | signature | disabled |
| `Try` | signature | disabled |
| `ZoomSig` | signature | disabled |

## Notes

- Offsets are per game build. A value that worked on `1.21.51` can be wrong on
  `1.26.x`; several entries carry the version they were checked against as a
  comment in the source.
- The `ClientInstance_*` and `Level_*` numbers are vtable indexes, not byte
  offsets — they are divided by 8 from the value in the code, so a change of 1
  here moves the slot by 8 bytes.
- `DEFINE_FIELD(BlockLegacy_mName, 0xE8)` and friends are plain struct reads, so
  a wrong value here reads garbage rather than crashing outright — that is why
  block name scans can silently return nothing.
