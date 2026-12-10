// HD texture packs (GitHub issue #1): replace a game texture with a DDS file
// named after a hash of its guest data, and dump textures so packs can be made.
//
//   PUNISHER_TEXTURE_PACK=<folder>  load <folder>/**/<anything>_<16 hex>.dds
//   PUNISHER_TEXTURE_DUMP=<folder>  write each new texture once as
//                                   <folder>/<w>x<h>_<16 hex>.dds (32-bit BGRA)
//
// The hash covers the texture's guest bytes as the game uploads them, its palette
// (paletted formats), its size and its format, so it identifies the same image in
// every run and on both platforms. A replacement may be any size with the same
// shape (the renderer samples with coordinates independent of the texture size)
// and may carry mipmaps. Accepted DDS: 32-bit BGRA/RGBA (legacy masks or DX10),
// BC1-BC5 and BC7 (DXT1/DXT3/DXT5/ATI1/ATI2 FourCC or DX10). sRGB variants load as
// their UNORM format: the game's colours are not gamma-converted. Cube textures are
// never replaced. Header-only and platform-neutral (formats are DXGI numbers).
#pragma once
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace texture_pack {

enum : uint32_t {
    FMT_R8G8B8A8 = 28, FMT_BC1 = 71, FMT_BC2 = 74, FMT_BC3 = 77, FMT_BC4 = 80, FMT_BC5 = 83,
    FMT_B8G8R8A8 = 87, FMT_BC7 = 98,
};

// 64-bit hash, stable across runs and platforms (little-endian hosts only, as the
// guest data itself). Words of 8 bytes, multiply-xorshift mixing; tail bytes last.
inline uint64_t hash_bytes(const uint8_t *p, size_t n, uint64_t h)
{
    const uint64_t k = 0x9E3779B97F4A7C15ull;
    size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        uint64_t w;
        std::memcpy(&w, p + i, 8);
        h = (h ^ w) * k;
        h ^= h >> 29;
    }
    for (; i < n; ++i) {
        h = (h ^ p[i]) * k;
        h ^= h >> 29;
    }
    return h;
}

inline uint64_t texture_hash(const uint8_t *raw, size_t size, const uint8_t *palette, size_t palette_size,
                             uint32_t width, uint32_t height, uint32_t format)
{
    uint32_t head[4] = {width, height, format, (uint32_t)size};
    uint64_t h = hash_bytes(reinterpret_cast<const uint8_t *>(head), sizeof head, 0xCBF29CE484222325ull);
    h = hash_bytes(raw, size, h);
    if (palette && palette_size)
        h = hash_bytes(palette, palette_size, h);
    h ^= h >> 32;
    return h ? h : 1;
}

inline std::string hex(uint64_t h)
{
    char s[17];
    std::snprintf(s, sizeof s, "%016llx", (unsigned long long)h);
    return s;
}

struct Image {
    uint32_t width = 0, height = 0, format = 0;
    std::vector<std::vector<uint8_t>> mips;   // level 0 first
    std::vector<uint32_t> row_pitch;          // bytes per row (per block row for BC)
};

inline uint32_t block_bytes(uint32_t format)
{
    switch (format) {
    case FMT_BC1: case FMT_BC4: return 8;
    case FMT_BC2: case FMT_BC3: case FMT_BC5: case FMT_BC7: return 16;
    default: return 0;
    }
}

inline uint32_t unorm_format(uint32_t dxgi)
{
    switch (dxgi) {
    case 28: case 29: return FMT_R8G8B8A8;
    case 87: case 91: return FMT_B8G8R8A8;
    case 71: case 72: return FMT_BC1;
    case 74: case 75: return FMT_BC2;
    case 77: case 78: return FMT_BC3;
    case 80: return FMT_BC4;
    case 83: return FMT_BC5;
    case 98: case 99: return FMT_BC7;
    default: return 0;
    }
}

// Parse a DDS file. Returns false (with a reason) for anything not accepted.
inline bool parse_dds(const std::vector<uint8_t> &f, Image &out, std::string &why)
{
    auto u32 = [&](size_t o) { uint32_t v; std::memcpy(&v, f.data() + o, 4); return v; };
    if (f.size() < 128 || std::memcmp(f.data(), "DDS ", 4) || u32(4) != 124) { why = "not a DDS file"; return false; }
    uint32_t h = u32(12), w = u32(16), mips = u32(28), pf_flags = u32(80), fourcc = u32(84);
    uint32_t bits = u32(88), rmask = u32(92), gmask = u32(96), bmask = u32(100), amask = u32(104);
    uint32_t caps2 = u32(112);
    size_t offset = 128;
    uint32_t format = 0;
    if (caps2 & 0x200) { why = "cube maps are not replaced"; return false; }
    if ((pf_flags & 4) && fourcc == 0x30315844u /* DX10 */) {
        if (f.size() < 148) { why = "truncated DX10 header"; return false; }
        format = unorm_format(u32(128));
        if (u32(132) != 3 /* TEXTURE2D */ || u32(140) > 1) { why = "not a single 2D texture"; return false; }
        offset = 148;
    } else if (pf_flags & 4) {
        switch (fourcc) {
        case 0x31545844u: format = FMT_BC1; break;   // DXT1
        case 0x32545844u: case 0x33545844u: format = FMT_BC2; break;   // DXT2/3
        case 0x34545844u: case 0x35545844u: format = FMT_BC3; break;   // DXT4/5
        case 0x31495441u: case 0x55344342u: format = FMT_BC4; break;   // ATI1/BC4U
        case 0x32495441u: case 0x55354342u: format = FMT_BC5; break;   // ATI2/BC5U
        default: break;
        }
    } else if ((pf_flags & 0x40) && bits == 32) {   // RGB(A)
        if (rmask == 0x00FF0000u && gmask == 0x0000FF00u && bmask == 0x000000FFu && (amask == 0xFF000000u || !amask))
            format = FMT_B8G8R8A8;
        else if (rmask == 0x000000FFu && gmask == 0x0000FF00u && bmask == 0x00FF0000u && (amask == 0xFF000000u || !amask))
            format = FMT_R8G8B8A8;
        if (format && !amask) { why = "32-bit DDS without alpha (save with alpha, e.g. A8R8G8B8)"; return false; }
    }
    if (!format) { why = "unsupported DDS format (use BGRA 32-bit, BC1-BC5 or BC7)"; return false; }
    if (!w || !h || w > 16384 || h > 16384) { why = "size out of range"; return false; }
    if (block_bytes(format) && (w % 4 || h % 4)) { why = "block-compressed size not a multiple of 4"; return false; }
    if (!mips) mips = 1;
    if (mips > 15) mips = 15;
    out = Image{};
    out.width = w; out.height = h; out.format = format;
    uint32_t block = block_bytes(format);
    for (uint32_t m = 0; m < mips; ++m) {
        uint32_t mw = w >> m ? w >> m : 1, mh = h >> m ? h >> m : 1;
        uint32_t pitch = block ? ((mw + 3) / 4) * block : mw * 4;
        uint32_t rows = block ? (mh + 3) / 4 : mh;
        size_t bytes = (size_t)pitch * rows;
        if (offset + bytes > f.size()) {
            if (m == 0) { why = "truncated image data"; return false; }
            break;   // keep the complete levels
        }
        out.mips.emplace_back(f.begin() + offset, f.begin() + offset + bytes);
        out.row_pitch.push_back(pitch);
        offset += bytes;
        if (mw == 1 && mh == 1) break;
    }
    return true;
}

// 32-bit BGRA DDS (legacy header, so every editor opens it).
inline std::vector<uint8_t> encode_dds_bgra(const uint32_t *pixels, uint32_t w, uint32_t h)
{
    std::vector<uint8_t> f(128 + (size_t)w * h * 4, 0);
    auto put = [&](size_t o, uint32_t v) { std::memcpy(f.data() + o, &v, 4); };
    std::memcpy(f.data(), "DDS ", 4);
    put(4, 124);
    put(8, 0x1 | 0x2 | 0x4 | 0x8 | 0x1000);   // CAPS HEIGHT WIDTH PITCH PIXELFORMAT
    put(12, h); put(16, w); put(20, w * 4);
    put(76, 32); put(80, 0x41);                // RGB | ALPHAPIXELS
    put(88, 32); put(92, 0x00FF0000u); put(96, 0x0000FF00u); put(100, 0x000000FFu); put(104, 0xFF000000u);
    put(108, 0x1000);                          // TEXTURE
    std::memcpy(f.data() + 128, pixels, (size_t)w * h * 4);
    return f;
}

// The hash in a pack file name: the last 16 hex digits before ".dds".
inline bool hash_from_name(const std::string &name, uint64_t &h)
{
    if (name.size() < 20) return false;
    std::string ext = name.substr(name.size() - 4);
    for (auto &c : ext) c = (char)std::tolower((unsigned char)c);
    if (ext != ".dds") return false;
    std::string digits = name.substr(name.size() - 20, 16);
    h = 0;
    for (char c : digits) {
        int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (v < 0) return false;
        h = h << 4 | (uint64_t)v;
    }
    return true;
}

class Pack {
public:
    // Reads PUNISHER_TEXTURE_PACK / PUNISHER_TEXTURE_DUMP once.
    void open_from_environment()
    {
        if (const char *dir = std::getenv("PUNISHER_TEXTURE_PACK"); dir && *dir) open_pack(dir);
        if (const char *dir = std::getenv("PUNISHER_TEXTURE_DUMP"); dir && *dir) open_dump(dir);
    }
    void open_pack(const std::filesystem::path &dir)
    {
        std::error_code ec;
        if (!std::filesystem::is_directory(dir, ec)) return;
        for (auto it = std::filesystem::recursive_directory_iterator(dir, ec);
             !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec)) {
            uint64_t h;
            if (it->is_regular_file(ec) && hash_from_name(it->path().filename().string(), h))
                files_.emplace(h, it->path());
        }
        if (!files_.empty())
            std::fprintf(stderr, "[TEXTURE PACK] %zu replacement(s) in %s\n", files_.size(), dir.string().c_str());
    }
    void open_dump(const std::filesystem::path &dir)
    {
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        if (std::filesystem::is_directory(dir, ec)) {
            dump_dir_ = dir;
            std::fprintf(stderr, "[TEXTURE PACK] dumping new textures to %s\n", dir.string().c_str());
        }
    }
    bool active() const { return !files_.empty() || !dump_dir_.empty(); }
    bool dumping() const { return !dump_dir_.empty(); }
    bool has(uint64_t h) const { return files_.count(h) != 0; }

    // The replacement for a hash, loaded once; null when none or unreadable.
    std::shared_ptr<const Image> find(uint64_t h)
    {
        auto file = files_.find(h);
        if (file == files_.end()) return nullptr;
        std::lock_guard<std::mutex> lock(mutex_);
        auto loaded = loaded_.find(h);
        if (loaded != loaded_.end()) return loaded->second;
        std::shared_ptr<Image> image;
        std::vector<uint8_t> bytes;
        if (FILE *fp = std::fopen(file->second.string().c_str(), "rb")) {
            std::fseek(fp, 0, SEEK_END);
            long n = std::ftell(fp);
            std::fseek(fp, 0, SEEK_SET);
            if (n > 0 && n < (512L << 20)) {
                bytes.resize((size_t)n);
                if (std::fread(bytes.data(), 1, bytes.size(), fp) != bytes.size()) bytes.clear();
            }
            std::fclose(fp);
        }
        std::string why = "unreadable";
        auto parsed = std::make_shared<Image>();
        if (!bytes.empty() && parse_dds(bytes, *parsed, why)) {
            image = parsed;
            std::fprintf(stderr, "[TEXTURE PACK] %s: %ux%u, %zu mip(s)\n", file->second.filename().string().c_str(),
                         image->width, image->height, image->mips.size());
        } else {
            std::fprintf(stderr, "[TEXTURE PACK] skipped %s: %s\n", file->second.string().c_str(), why.c_str());
        }
        loaded_[h] = image;
        return image;
    }

    // Write a decoded texture once per hash (BGRA, as the renderer decodes it).
    void dump(uint64_t h, const uint32_t *pixels, uint32_t w, uint32_t height)
    {
        if (dump_dir_.empty()) return;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!dumped_.insert(h).second) return;
        }
        auto path = dump_dir_ / (std::to_string(w) + "x" + std::to_string(height) + "_" + hex(h) + ".dds");
        std::error_code ec;
        if (std::filesystem::exists(path, ec)) return;
        auto bytes = encode_dds_bgra(pixels, w, height);
        if (FILE *fp = std::fopen(path.string().c_str(), "wb")) {
            std::fwrite(bytes.data(), 1, bytes.size(), fp);
            std::fclose(fp);
        }
    }

private:
    std::unordered_map<uint64_t, std::filesystem::path> files_;
    std::unordered_map<uint64_t, std::shared_ptr<const Image>> loaded_;
    std::unordered_set<uint64_t> dumped_;
    std::filesystem::path dump_dir_;
    std::mutex mutex_;
};

}  // namespace texture_pack
