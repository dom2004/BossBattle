#pragma once
#include <vector>
#include <cstdint>
#include <random>
#include "EngineCore/Math/Vec2.h"
#include "EngineCore/Shapes/AABB.h"

namespace EngineCore {
	enum class TileType : uint8_t {
		Wall = 0,
		Floor = 1,
		Generator = 2,
		PlayerSpawn = 3,
		HunterSpawn = 4
	};

	struct GridCoord {
		int col = 0;
		int row = 0;

		bool operator==(const GridCoord& other) const {
			return col == other.col && row == other.row;
		}
	};

	class GridMap {
	public:
		GridMap(int cols = 25, int rows = 25, float tileSize = 48.0f);

		void GenerateMaze(unsigned int seed, int extraLoopCount = 12, int generatorCount = 4);
		bool IsInBounds(int col, int row) const;
		bool IsWalkable(int col, int row) const;
		TileType GetTileType(int col, int row) const;
		void SetTileType(int col, int row, TileType type);

		GridCoord WorldToGrid(const Vec2& worldPos) const;
		Vec2 GridToWorldCenter(int col, int row) const;
		AABB GetTileAABB(int col, int row) const;

		int GetCols() const { return _cols; }
		int GetRows() const { return _rows; }
		float GetTileSize() const { return _tileSize; }
		Vec2 GetPlayerSpawnWorldPos() const { return _playerSpawnWorld; }
		const std::vector<Vec2>& GetHunterSpawnsWorldPos() const { return _hunterSpawnsWorld; }
		const std::vector<GridCoord>& GetGeneratorCoords() const { return _generatorCoords; }

	private:
		void CarveRecursiveBacktracker(int col, int row, std::mt19937& rng);
		void CarveEscapeLoops(int loopCount, std::mt19937& rng);
		void PlaceEntitiesAndGenerators(int generatorCount, std::mt19937& rng);

		int _cols;
		int _rows;
		float _tileSize;
		std::vector<TileType> _tiles;
		Vec2 _playerSpawnWorld{};
		std::vector<Vec2> _hunterSpawnsWorld;
		std::vector<GridCoord> _generatorCoords;
	};
}

