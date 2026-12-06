#pragma once
//
// Created by vastrakai on 7/3/2024.
//

#include <Utils/Structs.hpp>

#include "Chunk/ChunkSource.hpp"
/*
enum class ShapeType {
    All       = 0, // need to check
    SolidOnly = 1, // need to check
};*/
class Block;
class BlockSource {
public:
    CLASS_FIELD(uintptr_t**, mVfTable, 0x0);
    CLASS_FIELD(ChunkSource*, mChunkSource, 0x28);
    CLASS_FIELD(Dimension*, mDimension, 0x30);

    int16_t getBuildHeight() {
        return hat::member_at<int16_t>(this, OffsetProvider::BlockSource_mBuildHeight);
    }

    int16_t getBuildDepth() {
        return hat::member_at<int16_t>(this, OffsetProvider::BlockSource_mBuildHeight + 2);
    }
    Block* getBlock(glm::ivec3 Pos)
    {
        auto Func = (Block & (__fastcall*)(BlockSource*, glm::ivec3))((*(void***)this)[2]);
        return const_cast<Block*>(&Func(this, Pos));
    }
    virtual ~BlockSource();
    virtual class Block* reretard(int, int, int);
    virtual Block* reretard2(glm::ivec3 const&);
    virtual Block* reretard3(glm::ivec3 const&, int);
    LevelChunk* getChunk(ChunkPos const&);

    // True when the chunk at this position is actually loaded. Reading blocks
    // out of an unloaded chunk returns garbage, so every large scan checks this
    // first. The storage map is the loaded set: the game fills it on chunk load
    // and clears the entries on unload.
    bool isChunkLoaded(ChunkPos const& pos)
    {
        auto* source = hat::member_at<ChunkSource*>(this, OffsetProvider::BlockSource_mChunkSource);
        if (!source) return false;
        const auto& storage = source->chunkStorage;
        const auto it = storage.find(pos);
        if (it == storage.end()) return false;
        const auto chunk = it->second.lock();
        return chunk != nullptr;
    }
    void setBlock(BlockPos const&, Block*);
    class HitResult clip(glm::vec3 start, glm::vec3 end, bool checkAgainstLiquid, ShapeType shapeType, int range, bool ignoreBorderBlocks, bool fullOnly, void* player, bool stopOnFirstLiquidHit);
    class HitResult checkRayTrace(glm::vec3 start, glm::vec3 end, void *player = nullptr);
};
