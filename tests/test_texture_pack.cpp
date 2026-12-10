// Texture packs (src/renderer/texture_pack.h): stable hashes, pack file names,
// dump/load round trip, compressed files, rejected files, pack folder lookup.
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include "renderer/texture_pack.h"

static int failures;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL %d: %s\n", __LINE__, #x); ++failures; } } while (0)

static std::vector<uint8_t> bc1_dds(uint32_t w, uint32_t h, uint32_t mips)
{
    std::vector<uint8_t> f(128, 0);
    auto put = [&](size_t o, uint32_t v) { std::memcpy(f.data() + o, &v, 4); };
    std::memcpy(f.data(), "DDS ", 4);
    put(4, 124); put(12, h); put(16, w); put(28, mips); put(76, 32); put(80, 4);
    std::memcpy(f.data() + 84, "DXT1", 4);
    for (uint32_t m = 0; m < mips; ++m) {
        uint32_t mw = std::max(1u, w >> m), mh = std::max(1u, h >> m);
        f.resize(f.size() + size_t((mw + 3) / 4) * ((mh + 3) / 4) * 8, uint8_t(m + 1));
    }
    return f;
}

int main()
{
    using namespace texture_pack;
    std::vector<uint8_t> raw(64 * 32 * 4);
    for (size_t i = 0; i < raw.size(); ++i) raw[i] = uint8_t(i * 7 + 3);
    std::vector<uint8_t> pal(1024, 9);

    /* Stable: these values are what pack file names on disk refer to. */
    uint64_t h = texture_hash(raw.data(), raw.size(), nullptr, 0, 64, 32, 6);
    CHECK(h == texture_hash(raw.data(), raw.size(), nullptr, 0, 64, 32, 6));
    CHECK(h != texture_hash(raw.data(), raw.size(), nullptr, 0, 32, 64, 6));
    CHECK(h != texture_hash(raw.data(), raw.size(), nullptr, 0, 64, 32, 0x12));
    CHECK(h != texture_hash(raw.data(), raw.size(), pal.data(), pal.size(), 64, 32, 6));
    raw[100] ^= 1;
    CHECK(h != texture_hash(raw.data(), raw.size(), nullptr, 0, 64, 32, 6));
    raw[100] ^= 1;
    {
        uint8_t zero[16] = {};
        /* Pinned (Windows value): Linux must name the same files. */
        CHECK(hex(texture_hash(zero, sizeof zero, nullptr, 0, 2, 2, 6)) == "f451e44665697211");
    }

    /* File names: the last 16 hex digits before .dds, any prefix, any case. */
    uint64_t parsed = 0;
    CHECK(hash_from_name("64x32_" + hex(h) + ".dds", parsed) && parsed == h);
    CHECK(hash_from_name("hud ammo " + hex(h) + ".DDS", parsed) && parsed == h);
    CHECK(!hash_from_name(hex(h) + ".png", parsed));
    CHECK(!hash_from_name("64x32_xyz" + hex(h).substr(3) + ".dds", parsed));

    /* Dump format loads back unchanged. */
    std::vector<uint32_t> px(64 * 32);
    for (size_t i = 0; i < px.size(); ++i) px[i] = 0x80000000u | uint32_t(i);
    Image img;
    std::string why;
    CHECK(parse_dds(encode_dds_bgra(px.data(), 64, 32), img, why));
    CHECK(img.width == 64 && img.height == 32 && img.format == FMT_B8G8R8A8 && img.mips.size() == 1);
    CHECK(img.row_pitch[0] == 256 && !std::memcmp(img.mips[0].data(), px.data(), px.size() * 4));

    /* BC1 with a full chain; truncated chains keep complete levels. */
    auto bc1 = bc1_dds(256, 128, 9);
    CHECK(parse_dds(bc1, img, why) && img.format == FMT_BC1 && img.mips.size() == 9);
    CHECK(img.row_pitch[0] == 64 * 8 && img.mips[0].size() == 64 * 32 * 8 && img.mips[8].size() == 8);
    bc1.resize(bc1.size() - 8);
    CHECK(parse_dds(bc1, img, why) && img.mips.size() == 8);

    /* Rejected: not DDS, odd BC size, cube map, 32-bit without alpha. */
    CHECK(!parse_dds(std::vector<uint8_t>(200, 0), img, why));
    CHECK(!parse_dds(bc1_dds(250, 128, 1), img, why));
    auto cube = bc1_dds(64, 64, 1);
    cube[112] = 0; cube[113] = 0x02;   /* caps2 CUBEMAP */
    CHECK(!parse_dds(cube, img, why));
    auto noalpha = encode_dds_bgra(px.data(), 64, 32);
    std::memset(noalpha.data() + 104, 0, 4);
    CHECK(!parse_dds(noalpha, img, why) && why.find("alpha") != std::string::npos);

    /* A pack folder: found in a subfolder, loaded once; dumps written once. */
    auto dir = std::filesystem::temp_directory_path() / ("punisher_texture_pack_test_" + hex(h));
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir / "pack" / "hud");
    {
        auto bytes = encode_dds_bgra(px.data(), 64, 32);
        std::ofstream(dir / "pack" / "hud" / ("ammo_" + hex(h) + ".dds"), std::ios::binary)
            .write(reinterpret_cast<const char *>(bytes.data()), std::streamsize(bytes.size()));
    }
    Pack pack;
    CHECK(!pack.active());
    pack.open_pack(dir / "pack");
    pack.open_dump(dir / "dump");
    CHECK(pack.active() && pack.dumping() && pack.has(h) && !pack.has(h + 1));
    auto a = pack.find(h);
    CHECK(a && a->width == 64 && a == pack.find(h));
    CHECK(!pack.find(h + 1));
    pack.dump(h, px.data(), 64, 32);
    pack.dump(h, px.data(), 64, 32);
    size_t dumped = 0;
    for (auto &e : std::filesystem::directory_iterator(dir / "dump")) {
        (void)e;
        ++dumped;
    }
    CHECK(dumped == 1 && std::filesystem::exists(dir / "dump" / ("64x32_" + hex(h) + ".dds")));
    std::filesystem::remove_all(dir);

    std::printf("texture pack: %d failures\n", failures);
    return failures != 0;
}
