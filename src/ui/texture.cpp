#include "ui/texture.hpp"

#ifdef __ANDROID__
#include <SDL.h>
#include <SDL_opengles2.h>
#else
#include <SDL_opengl.h>
#endif

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace aos {

Texture2D::~Texture2D() {
    Destroy();
}

void Texture2D::Destroy() {
    if (textureId_ != 0) {
        glDeleteTextures(1, &textureId_);
        textureId_ = 0;
        width_ = 0;
        height_ = 0;
    }
}

bool Texture2D::UploadRGBA(const unsigned char* pixels, int width, int height, bool linearFilter) {
    if (width <= 0 || height <= 0) return false;

    Destroy();

    glGenTextures(1, &textureId_);
    glBindTexture(GL_TEXTURE_2D, textureId_);
    GLint filter = linearFilter ? GL_LINEAR : GL_NEAREST;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glBindTexture(GL_TEXTURE_2D, 0);

    width_ = width;
    height_ = height;
    return true;
}

bool Texture2D::CreateDynamic(int width, int height, bool linearFilter) {
    std::vector<unsigned char> blank(static_cast<size_t>(width) * static_cast<size_t>(height) * 4u, 0);
    return UploadRGBA(blank.data(), width, height, linearFilter);
}

void Texture2D::UpdateRGBA(const unsigned char* pixels, int width, int height) {
    if (!pixels || textureId_ == 0 || width != width_ || height != height_) return;
    glBindTexture(GL_TEXTURE_2D, textureId_);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture2D::SetLinearFilter(bool linearFilter) {
    if (textureId_ == 0) return;
    GLint filter = linearFilter ? GL_LINEAR : GL_NEAREST;
    glBindTexture(GL_TEXTURE_2D, textureId_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glBindTexture(GL_TEXTURE_2D, 0);
}

bool Texture2D::LoadFromFile(const std::string& path) {
    int w = 0, h = 0, channels = 0;
#ifdef __ANDROID__
    // On Android, APK assets are stripped of the leading "assets/" prefix
    std::string assetPath = path;
    if (assetPath.rfind("assets/", 0) == 0) {
        assetPath = assetPath.substr(7);
    }
    SDL_RWops* rw = SDL_RWFromFile(assetPath.c_str(), "rb");
    if (!rw) return false;
    Sint64 sz = SDL_RWsize(rw);
    if (sz <= 0) { SDL_RWclose(rw); return false; }
    std::vector<unsigned char> buf(static_cast<size_t>(sz));
    SDL_RWread(rw, buf.data(), 1, static_cast<size_t>(sz));
    SDL_RWclose(rw);
    unsigned char* data = stbi_load_from_memory(buf.data(), static_cast<int>(buf.size()), &w, &h, &channels, 4);
#else
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &channels, 4);
#endif
    if (!data) return false;
    bool ok = UploadRGBA(data, w, h, true);
    stbi_image_free(data);
    return ok;
}

void Texture2D::CreateProceduralFallback(int width, int height) {
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * static_cast<size_t>(height) * 4u);

    for (int y = 0; y < height; ++y) {
        float ny = static_cast<float>(y) / static_cast<float>(height);
        for (int x = 0; x < width; ++x) {
            float nx = static_cast<float>(x) / static_cast<float>(width);

            // Lunar eclipse ice-blue radial glow
            float dx = (nx - 0.5f) * 1.4f;
            float dy = (ny - 0.42f);
            float dist = std::sqrt(dx * dx + dy * dy);
            float glow = std::clamp(1.0f - dist * 1.05f, 0.0f, 1.0f);
            glow = glow * glow;

            float wave = 0.5f + 0.5f * std::sin(nx * 14.0f + std::sin(ny * 7.0f) * 1.5f) * std::cos(ny * 9.0f);
            float mist = wave * 0.08f * (0.4f + glow);

            float r = std::clamp(0.030f + glow * 0.09f + mist * 0.35f, 0.0f, 1.0f);
            float g = std::clamp(0.045f + glow * 0.16f + mist * 0.55f, 0.0f, 1.0f);
            float b = std::clamp(0.085f + glow * 0.28f + mist * 0.85f, 0.0f, 1.0f);

            size_t idx = (static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)) * 4u;
            pixels[idx + 0] = static_cast<unsigned char>(r * 255.0f);
            pixels[idx + 1] = static_cast<unsigned char>(g * 255.0f);
            pixels[idx + 2] = static_cast<unsigned char>(b * 255.0f);
            pixels[idx + 3] = 255;
        }
    }

    UploadRGBA(pixels.data(), width, height, true);
}

} // namespace aos
