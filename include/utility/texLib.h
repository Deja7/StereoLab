#pragma once

#include <SFML/Graphics/Texture.hpp>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <string>
#include <unordered_map>

class TexLib {
public:
    static TexLib& Get() {
        static TexLib instance;
        return instance;
    }

    std::unordered_map<std::string, sf::Texture> textures;

    bool has(const std::string& name) const {
        return findTexture(name) != nullptr;
    }

    const sf::Texture* get(const std::string& name) const {
        return findTexture(name);
    }

    sf::Texture* get(const std::string& name) {
        return const_cast<sf::Texture*>(findTexture(name));
    }

private:
    TexLib() {
        loadAllFromAssets();
    }

    TexLib(const TexLib&) = delete;
    TexLib& operator=(const TexLib&) = delete;

    static std::string toLower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    const sf::Texture* findTexture(const std::string& name) const {
        auto it = textures.find(name);
        if (it != textures.end()) return &it->second;

        // Jesli podano nazwe z rozszerzeniem ".png", sprobuj bez rozszerzenia
        if (name.size() > 4 && toLower(name.substr(name.size() - 4)) == ".png") {
            auto itNoExt = textures.find(name.substr(0, name.size() - 4));
            if (itNoExt != textures.end()) return &itNoExt->second;
        }
        return nullptr;
    }

    static std::filesystem::path resolveAssetsDir() {
        namespace fs = std::filesystem;
        std::error_code ec;

        // Szukaj folderu "assets" w biezacym katalogu roboczym i katalogach nadrzednych
        // (dziala zarowno z katalogu glownego repo, jak i z out/build/x64-Debug)
        fs::path dir = fs::current_path(ec);
        for (int depth = 0; !ec && depth <= 5 && !dir.empty(); ++depth) {
            fs::path candidate = dir / "assets";
            if (fs::exists(candidate, ec) && fs::is_directory(candidate, ec)) {
                return candidate;
            }
            fs::path parent = dir.parent_path();
            if (parent == dir) break;
            dir = parent;
        }

#ifdef ASSETS_DIR
        fs::path fallback(ASSETS_DIR);
        if (fs::exists(fallback, ec) && fs::is_directory(fallback, ec)) {
            return fallback;
        }
#endif

        return {};
    }

    void loadAllFromAssets() {
        namespace fs = std::filesystem;
        std::error_code ec;

        const fs::path assetsDir = resolveAssetsDir();
        if (assetsDir.empty()) {
            std::cerr << "[TexLib] Nie znaleziono folderu assets!\n";
            return;
        }

        for (const auto& entry : fs::recursive_directory_iterator(assetsDir, ec)) {
            if (ec) break;
            if (!entry.is_regular_file(ec)) continue;

            const fs::path& filePath = entry.path();
            if (toLower(filePath.extension().string()) != ".png") continue;

            fs::path relPath = fs::relative(filePath, assetsDir, ec);
            if (ec) continue;
            relPath.replace_extension();
            const std::string key = relPath.generic_string();

            sf::Texture& tex = textures[key];
            if (!tex.loadFromFile(filePath.string())) {
                std::cerr << "[TexLib] Nie udalo sie wczytac tekstury: " << filePath.string() << "\n";
                textures.erase(key);
                continue;
            }
            tex.setSmooth(true);
        }
    }
};
