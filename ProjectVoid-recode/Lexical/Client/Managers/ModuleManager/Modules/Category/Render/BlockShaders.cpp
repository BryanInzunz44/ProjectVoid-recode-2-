#include "BlockShaders.h"

BlockShaders::BlockShaders() : Module("BlockShaders", "Shades blocks around you", Category::RENDER) {
    registerSetting(new SliderSetting<int>("Range", "Radius of blocks to shade", &range, 5, 1, 128));
    registerSetting(new ColorSetting("Color", "Color of the shading", &color, color));
}

BlockShaders::~BlockShaders() {
}

void BlockShaders::onLevelRender() {
    LocalPlayer* player = Game::getLocalPlayer();
    if (!player || !player->level) return;

    BlockSource* region = Game::clientInstance->getRegion();
    if (!region) return;

    Vec3<float> playerPos = player->getPos();
    const int px = (int)floor(playerPos.x);
    const int py = (int)floor(playerPos.y);
    const int pz = (int)floor(playerPos.z);

    const int r = range;

    struct Cache {
        std::vector<Vec3<float>> front; // last completed mesh
        std::vector<Vec3<float>> back;  // building mesh
        int cx = INT_MIN, cy = INT_MIN, cz = INT_MIN, cr = -1;
        int iy_i = 0, ix_i = 0, iz_i = 0; // indices into order vector
        std::vector<int> order;          // symmetric offsets: 0, 1, -1, 2, -2, ...
        bool building = false;
    };
    static Cache cache;

    auto isAir = [&](Block* b) -> bool {
        return (!b || !b->blockLegacy || b->blockLegacy->blockId == 0);
    };

    const bool needRecenter = (px != cache.cx) || (py != cache.cy) || (pz != cache.cz) || (r != cache.cr);
    if (needRecenter) {
        cache.cx = px; cache.cy = py; cache.cz = pz; cache.cr = r;
        cache.back.clear();
        cache.order.clear();
        for (int k = 0; k <= r; ++k) { cache.order.push_back(k); if (k != 0) cache.order.push_back(-k); }
        cache.iy_i = 0; cache.ix_i = 0; cache.iz_i = 0;
        cache.building = true;
    }

    // Incremental rebuild budget
    const int maxBlocksPerFrame = 6000; // tune for your target frame time
    int processed = 0;

    const float e = 0.002f; // small expansion
    auto emitQuadDouble = [&](const Vec3<float>& a, const Vec3<float>& b, const Vec3<float>& c, const Vec3<float>& d) {
        cache.back.push_back(a);
        cache.back.push_back(b);
        cache.back.push_back(c);
        cache.back.push_back(d);
        // back winding
        cache.back.push_back(d);
        cache.back.push_back(c);
        cache.back.push_back(b);
        cache.back.push_back(a);
    };

    // Continue building geometry across frames
    for (; cache.building && cache.iy_i < (int)cache.order.size(); ++cache.iy_i) {
        for (; cache.building && cache.ix_i < (int)cache.order.size(); ++cache.ix_i) {
            for (; cache.building && cache.iz_i < (int)cache.order.size(); ++cache.iz_i) {
                if (processed >= maxBlocksPerFrame) { goto BUILD_END; }
                const int dy = cache.order[cache.iy_i];
                const int dx = cache.order[cache.ix_i];
                const int dz = cache.order[cache.iz_i];
                // spherical mask
                if (dx * dx + dy * dy + dz * dz > r * r) continue;

                BlockPos pos(px + dx, py + dy, pz + dz);
                Block* blk = region->getBlock(pos);
                if (isAir(blk)) continue;

                const float bx = float(pos.x);
                const float by = float(pos.y);
                const float bz = float(pos.z);

                // +Y
                if (isAir(region->getBlock(BlockPos(pos.x, pos.y + 1, pos.z)))) {
                    emitQuadDouble(
                        Vec3<float>(bx - e, by + 1 + e, bz - e),
                        Vec3<float>(bx + 1 + e, by + 1 + e, bz - e),
                        Vec3<float>(bx + 1 + e, by + 1 + e, bz + 1 + e),
                        Vec3<float>(bx - e, by + 1 + e, bz + 1 + e)
                    );
                }
                // -Y
                if (isAir(region->getBlock(BlockPos(pos.x, pos.y - 1, pos.z)))) {
                    emitQuadDouble(
                        Vec3<float>(bx - e, by - e, bz + 1 + e),
                        Vec3<float>(bx + 1 + e, by - e, bz + 1 + e),
                        Vec3<float>(bx + 1 + e, by - e, bz - e),
                        Vec3<float>(bx - e, by - e, bz - e)
                    );
                }
                // +X
                if (isAir(region->getBlock(BlockPos(pos.x + 1, pos.y, pos.z)))) {
                    emitQuadDouble(
                        Vec3<float>(bx + 1 + e, by - e, bz - e),
                        Vec3<float>(bx + 1 + e, by + 1 + e, bz - e),
                        Vec3<float>(bx + 1 + e, by + 1 + e, bz + 1 + e),
                        Vec3<float>(bx + 1 + e, by - e, bz + 1 + e)
                    );
                }
                // -X
                if (isAir(region->getBlock(BlockPos(pos.x - 1, pos.y, pos.z)))) {
                    emitQuadDouble(
                        Vec3<float>(bx - e, by - e, bz + 1 + e),
                        Vec3<float>(bx - e, by + 1 + e, bz + 1 + e),
                        Vec3<float>(bx - e, by + 1 + e, bz - e),
                        Vec3<float>(bx - e, by - e, bz - e)
                    );
                }
                // +Z
                if (isAir(region->getBlock(BlockPos(pos.x, pos.y, pos.z + 1)))) {
                    emitQuadDouble(
                        Vec3<float>(bx - e, by - e, bz + 1 + e),
                        Vec3<float>(bx + 1 + e, by - e, bz + 1 + e),
                        Vec3<float>(bx + 1 + e, by + 1 + e, bz + 1 + e),
                        Vec3<float>(bx - e, by + 1 + e, bz + 1 + e)
                    );
                }
                // -Z
                if (isAir(region->getBlock(BlockPos(pos.x, pos.y, pos.z - 1)))) {
                    emitQuadDouble(
                        Vec3<float>(bx - e, by + 1 + e, bz - e),
                        Vec3<float>(bx + 1 + e, by + 1 + e, bz - e),
                        Vec3<float>(bx + 1 + e, by - e, bz - e),
                        Vec3<float>(bx - e, by - e, bz - e)
                    );
                }

                ++processed;
            }
            cache.iz_i = 0;
        }
        cache.ix_i = 0;
    }
    if (cache.building && cache.iy_i >= (int)cache.order.size()) {
        // Build complete: swap back into front
        cache.front.swap(cache.back);
        cache.back.clear();
        cache.building = false;
    }
BUILD_END:

    // Draw last completed mesh (front buffer) to avoid flashing
    if (!cache.front.empty()) {
        MCR::setColor(color);
        mce::Color mcColor = color.toMCColor();
        MCR::tessellator->begin(VertextFormat::QUAD, cache.front.size());
        MCR::tessellator->color(mcColor.r, mcColor.g, mcColor.b, mcColor.a);
        for (const auto& v : cache.front) {
            Vec3<float> rpos = v.sub(MCR::origin);
            MCR::tessellator->vertex(rpos.x, rpos.y, rpos.z);
        }
        static mce::MaterialPtr* mat = mce::MaterialPtr::createMaterial(HashedString("selection_overlay"));
        MeshHelpers::renderMeshImmediately(MCR::screenCtx, MCR::tessellator, mat);
    }

    // Immediate local update to shade newly placed/broken blocks instantly around the player
    {
        MCR::setColor(color);
        mce::Color mcColor2 = color.toMCColor();
        MCR::tessellator->begin(VertextFormat::QUAD);
        MCR::tessellator->color(mcColor2.r, mcColor2.g, mcColor2.b, mcColor2.a);

        const float e2 = 0.002f;
        auto emitLocal = [&](const Vec3<float>& a, const Vec3<float>& b, const Vec3<float>& c, const Vec3<float>& d) {
            Vec3<float> ra = a.sub(MCR::origin);
            Vec3<float> rb = b.sub(MCR::origin);
            Vec3<float> rc = c.sub(MCR::origin);
            Vec3<float> rd = d.sub(MCR::origin);
            // front
            MCR::tessellator->vertex(ra.x, ra.y, ra.z);
            MCR::tessellator->vertex(rb.x, rb.y, rb.z);
            MCR::tessellator->vertex(rc.x, rc.y, rc.z);
            MCR::tessellator->vertex(rd.x, rd.y, rd.z);
            // back
            MCR::tessellator->vertex(rd.x, rd.y, rd.z);
            MCR::tessellator->vertex(rc.x, rc.y, rc.z);
            MCR::tessellator->vertex(rb.x, rb.y, rb.z);
            MCR::tessellator->vertex(ra.x, ra.y, ra.z);
        };

        const int localR = std::min(6, r); // cover typical reach distance for instant update
        const int localR2 = localR * localR;
        for (int dy = -localR; dy <= localR; ++dy) {
            for (int dx = -localR; dx <= localR; ++dx) {
                for (int dz = -localR; dz <= localR; ++dz) {
                    /* no spherical cull in immediate pass */
                    BlockPos pos(px + dx, py + dy, pz + dz);
                    Block* blk = region->getBlock(pos);
                    if (isAir(blk)) continue;

                    const float bx = float(pos.x);
                    const float by = float(pos.y);
                    const float bz = float(pos.z);

                    if (isAir(region->getBlock(BlockPos(pos.x, pos.y + 1, pos.z)))) {
                        emitLocal(
                            Vec3<float>(bx - e2, by + 1 + e2, bz - e2),
                            Vec3<float>(bx + 1 + e2, by + 1 + e2, bz - e2),
                            Vec3<float>(bx + 1 + e2, by + 1 + e2, bz + 1 + e2),
                            Vec3<float>(bx - e2, by + 1 + e2, bz + 1 + e2)
                        );
                    }
                    if (isAir(region->getBlock(BlockPos(pos.x, pos.y - 1, pos.z)))) {
                        emitLocal(
                            Vec3<float>(bx - e2, by - e2, bz + 1 + e2),
                            Vec3<float>(bx + 1 + e2, by - e2, bz + 1 + e2),
                            Vec3<float>(bx + 1 + e2, by - e2, bz - e2),
                            Vec3<float>(bx - e2, by - e2, bz - e2)
                        );
                    }
                    if (isAir(region->getBlock(BlockPos(pos.x + 1, pos.y, pos.z)))) {
                        emitLocal(
                            Vec3<float>(bx + 1 + e2, by - e2, bz - e2),
                            Vec3<float>(bx + 1 + e2, by + 1 + e2, bz - e2),
                            Vec3<float>(bx + 1 + e2, by + 1 + e2, bz + 1 + e2),
                            Vec3<float>(bx + 1 + e2, by - e2, bz + 1 + e2)
                        );
                    }
                    if (isAir(region->getBlock(BlockPos(pos.x - 1, pos.y, pos.z)))) {
                        emitLocal(
                            Vec3<float>(bx - e2, by - e2, bz + 1 + e2),
                            Vec3<float>(bx - e2, by + 1 + e2, bz + 1 + e2),
                            Vec3<float>(bx - e2, by + 1 + e2, bz - e2),
                            Vec3<float>(bx - e2, by - e2, bz - e2)
                        );
                    }
                    if (isAir(region->getBlock(BlockPos(pos.x, pos.y, pos.z + 1)))) {
                        emitLocal(
                            Vec3<float>(bx - e2, by - e2, bz + 1 + e2),
                            Vec3<float>(bx + 1 + e2, by - e2, bz + 1 + e2),
                            Vec3<float>(bx + 1 + e2, by + 1 + e2, bz + 1 + e2),
                            Vec3<float>(bx - e2, by + 1 + e2, bz + 1 + e2)
                        );
                    }
                    if (isAir(region->getBlock(BlockPos(pos.x, pos.y, pos.z - 1)))) {
                        emitLocal(
                            Vec3<float>(bx - e2, by + 1 + e2, bz - e2),
                            Vec3<float>(bx + 1 + e2, by + 1 + e2, bz - e2),
                            Vec3<float>(bx + 1 + e2, by - e2, bz - e2),
                            Vec3<float>(bx - e2, by - e2, bz - e2)
                        );
                    }
                }
            }
        }

        static mce::MaterialPtr* mat2 = mce::MaterialPtr::createMaterial(HashedString("selection_overlay"));
        MeshHelpers::renderMeshImmediately(MCR::screenCtx, MCR::tessellator, mat2);
    }
}