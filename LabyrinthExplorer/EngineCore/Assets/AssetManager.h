#pragma once
#include "raylib.h"
#include "EngineCore/Math/Vec2.h"
#include <string>
#include <unordered_map>
#include <cmath>

struct AssetManager {
public:
	~AssetManager() {
		UnloadAll();
	}

	Texture2D LoadTex(const std::string& name, const std::string& filePath) {
		auto it = m_Textures.find(name);
		if (it != m_Textures.end()) {
			return it->second;
		}

		Texture2D texture = LoadTexture(filePath.c_str());
		if (texture.id != 0) {
			SetTextureFilter(texture, TEXTURE_FILTER_POINT);
			m_Textures[name] = texture;
		}
		return texture;
	}

	Texture2D GetTexture(const std::string& name) const {
		auto it = m_Textures.find(name);
		return (it != m_Textures.end()) ? it->second : Texture2D{};
	}

	bool HasTex(const std::string& name) const {
		auto it = m_Textures.find(name);
		return it != m_Textures.end() && it->second.id != 0;
	}

	void DrawCentered(const std::string& name, EngineCore::Vec2 center, float size, float rotation = 0.0f, Color tint = WHITE) const {
		Texture2D texture = GetTexture(name);
		if (texture.id == 0) return;

		Rectangle source = { 0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height) };
		Rectangle destination = { center.x, center.y, size, size };
		Vector2 origin = { size * 0.5f, size * 0.5f };
		DrawTexturePro(texture, source, destination, origin, rotation, tint);
	}

	void DrawTile(const std::string& name, int tileCol, int tileRow, float sourceTileSize, EngineCore::Vec2 center, float destinationSize, float rotation = 0.0f, Color tint = WHITE) const {
		Texture2D texture = GetTexture(name);
		if (texture.id == 0) return;

		Rectangle source{ tileCol * sourceTileSize + 0.05f, tileRow * sourceTileSize + 0.05f, sourceTileSize - 0.10f, sourceTileSize - 0.10f };
		Rectangle destination = { center.x, center.y, destinationSize, destinationSize };
		Vector2 origin = { destinationSize * 0.5f, destinationSize * 0.5f };
		DrawTexturePro(texture, source, destination, origin, rotation, tint);
	}

	void UnloadAll() {
		for (auto& [name, texture] : m_Textures) {
			if (texture.id != 0) {
				UnloadTexture(texture);
			}
		}
		m_Textures.clear();
	}

private:
	std::unordered_map<std::string, Texture2D> m_Textures;
};
