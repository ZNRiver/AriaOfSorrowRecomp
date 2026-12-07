#pragma once

#include <imgui.h>
#include <cstdint>
#include <string>

namespace aos {

class Texture2D {
public:
    Texture2D() = default;
    ~Texture2D();

    Texture2D(const Texture2D&) = delete;
    Texture2D& operator=(const Texture2D&) = delete;

    bool LoadFromFile(const std::string& path);
    void CreateProceduralFallback(int width = 1280, int height = 720);

    // Dynamic texture support for the 240x160 GBA PPU framebuffer
    bool CreateDynamic(int width, int height, bool linearFilter = false);
    void UpdateRGBA(const unsigned char* pixels, int width, int height);
    void SetLinearFilter(bool linearFilter);

    void Destroy();

    bool IsValid() const { return textureId_ != 0; }
    int Width() const { return width_; }
    int Height() const { return height_; }
    ImTextureID ImGuiId() const { return static_cast<ImTextureID>(static_cast<uintptr_t>(textureId_)); }

private:
    bool UploadRGBA(const unsigned char* pixels, int width, int height, bool linearFilter);

    unsigned int textureId_ = 0;
    int width_  = 0;
    int height_ = 0;
};

} // namespace aos
