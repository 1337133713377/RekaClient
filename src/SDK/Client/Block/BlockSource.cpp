#include "BlockSource.hpp"

Block *BlockSource::getBlock(const BlockPos & pos) {
    return Memory::CallVFuncI<Block *>(GET_OFFSET("BlockSource::getBlock"), this, pos);
}

LevelChunk *BlockSource::getChunk(int x, int z) {
    return Memory::CallVFuncI<LevelChunk *>(GET_OFFSET("BlockSource::getChunk"), this, x, z);
}

Dimension *BlockSource::getDimension() {
    return Memory::getPointer<Dimension>(this, GET_OFFSET("BlockSource::dimension"));
}

Biome *BlockSource::getBiome(const BlockPos &bp) {
    const uintptr_t sig = GET_SIG_ADDRESS("BlockSource::getBiome");
    if (sig == 0) return nullptr;

    using efunc = Biome *(__cdecl *)(BlockSource *, const BlockPos &);
    auto func = reinterpret_cast<efunc>(sig);
    return func(this, bp);
}