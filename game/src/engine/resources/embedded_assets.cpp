// Isolate Windows headers from raylib's similarly named API declarations.
#if defined(RAGE_EMBEDDED_ASSETS)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace rage {
    namespace {
        struct EmbeddedAsset { int id; const char *path; };
#include "embedded_assets_manifest.h"

        // A private directory per process avoids stale assets and conflicts between
        // simultaneous game instances. Files stay available for streamed music.
        class ExtractedAssets {
        public:
            ExtractedAssets() {
                const auto base = std::filesystem::temp_directory_path();
                const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
                const auto prefix = "snooze-lose-repeat-" + std::to_string(GetCurrentProcessId()) + "-" + std::to_string(stamp);
                for (unsigned attempt = 0; attempt < 100; ++attempt) {
                    const auto candidate = base / (prefix + "-" + std::to_string(attempt));
                    if (std::filesystem::create_directory(candidate)) {
                        directory = candidate;
                        break;
                    }
                }
                if (directory.empty()) throw std::runtime_error("Could not create temporary asset directory");
                try {
                    const HMODULE module = GetModuleHandleW(nullptr);
                    for (const auto &asset : embeddedAssets) {
                        // RT_RCDATA is numeric resource type 10 (use the wide API explicitly).
                        const HRSRC resource = FindResourceW(module, MAKEINTRESOURCEW(asset.id), MAKEINTRESOURCEW(10));
                        if (!resource) throw std::runtime_error(std::string("Missing embedded asset: ") + asset.path);
                        const DWORD size = SizeofResource(module, resource);
                        const HGLOBAL loaded = LoadResource(module, resource);
                        const void *bytes = loaded ? LockResource(loaded) : nullptr;
                        if (!loaded || (!bytes && size != 0))
                            throw std::runtime_error(std::string("Cannot read embedded asset: ") + asset.path);
                        const auto destination = directory / asset.path;
                        std::filesystem::create_directories(destination.parent_path());
                        std::ofstream output(destination, std::ios::binary);
                        if (size != 0) output.write(static_cast<const char *>(bytes), size);
                        output.close();
                        if (!output) throw std::runtime_error(std::string("Cannot extract embedded asset: ") + asset.path);
                    }
                } catch (...) {
                    Cleanup();
                    throw;
                }
            }
            ~ExtractedAssets() { Cleanup(); }
            const std::filesystem::path &Directory() const { return directory; }
        private:
            void Cleanup() noexcept {
                std::error_code error;
                std::filesystem::remove_all(directory, error);
            }
            std::filesystem::path directory;
        };
    }

    std::filesystem::path EmbeddedResourceDirectory() {
        static const ExtractedAssets assets;
        return assets.Directory();
    }
}
#endif
