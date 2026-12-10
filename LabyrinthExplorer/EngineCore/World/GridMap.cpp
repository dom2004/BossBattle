#include "EngineCore/World/GridMap.h"
#include <random>
#include <algorithm>
#include <cmath>

namespace EngineCore {
	GridMap::GridMap(int cols, int rows, float tileSize)
		: _cols(cols | 1),
		_rows(rows | 1),
		_tileSize(tileSize),
		_tiles(static_cast<size_t>((cols | 1)* (rows | 1)), TileType::Wall) {
	}

	bool GridMap::IsInBounds(int col, int row) const {
		return col >= 0 && col < _cols && row >= 0 && row < _rows;
	}

	bool GridMap::IsWalkable(int col, int row) const {
		if (!IsInBounds(col, row)) return false;
		return _tiles[row * _cols + col] != TileType::Wall;
	}

	TileType GridMap::GetTileType(int col, int row) const {
		if (!IsInBounds(col, row)) return TileType::Wall;
		return _tiles[row * _cols + col];
	}

	void GridMap::SetTileType(int col, int row, TileType type) {
		if (!IsInBounds(col, row)) return;
		_tiles[row * _cols + col] = type;
	}

	GridCoord GridMap::WorldToGrid(const Vec2& worldPos) const {
		int col = static_cast<int>(std::floor(worldPos.x / _tileSize));
		int row = static_cast<int>(std::floor(worldPos.y / _tileSize));
		return { col, row };
	}

	Vec2 GridMap::GridToWorldCenter(int col, int row) const {
		return {
			(static_cast<float>(col) + 0.5f) * _tileSize,
			(static_cast<float>(row) + 0.5f) * _tileSize
		};
	}

	AABB GridMap::GetTileAABB(int col, int row) const {
		Vec2 center = GridToWorldCenter(col, row);
		float halfSize = _tileSize * 0.5f;
		return AABB(center, halfSize, halfSize);
	}

	void GridMap::GenerateMaze(unsigned int seed, int extraLoopCount, int generatorCount) {
		std::mt19937 rng(seed);
		std::fill(_tiles.begin(), _tiles.end(), TileType::Wall);
		_hunterSpawnsWorld.clear();
		_generatorCoords.clear();

		CarveRecursiveBacktracker(1, 1, rng);
		CarveEscapeLoops(extraLoopCount, rng);
		PlaceEntitiesAndGenerators(generatorCount, rng);
	}

	void GridMap::CarveRecursiveBacktracker(int startCol, int startRow, std::mt19937& rng) {
		std::vector<GridCoord> stack;
		SetTileType(startCol, startRow, TileType::Floor);
		stack.push_back({ startCol, startRow });

		const GridCoord directions[4] = { { 0, -2 },{ 0, 2 },{ -2, 0 },{ 2, 0 } };

		while (!stack.empty()) {
			GridCoord current = stack.back();
			std::vector<GridCoord> neighbors;
			for (const auto& dir : directions) {
				int neighborCol = current.col + dir.col;
				int neighborRow = current.row + dir.row;
				if (IsInBounds(neighborCol, neighborRow) && GetTileType(neighborCol, neighborRow) == TileType::Wall) {
					neighbors.push_back({ neighborCol, neighborRow });
				}
			}
			if (!neighbors.empty()) {
				std::uniform_int_distribution<int> dist(0, static_cast<int>(neighbors.size() - 1));
				GridCoord chosenNeighbor = neighbors[dist(rng)];
				SetTileType(chosenNeighbor.col, chosenNeighbor.row, TileType::Floor);
				SetTileType((current.col + chosenNeighbor.col) / 2, (current.row + chosenNeighbor.row) / 2, TileType::Floor);
				stack.push_back(chosenNeighbor);
			}
			else {
				stack.pop_back();
			}

		}
	}

	void GridMap::CarveEscapeLoops(int loopCount, std::mt19937& rng) {
		std::vector<GridCoord> potentialWalls;

		for (int r = 2; r < _rows - 2; ++r) {
			for (int c = 2; c < _cols - 2; ++c) {
				if (GetTileType(c, r) != TileType::Wall) continue;

				bool horizontalBridge = IsWalkable(c - 1, r) && IsWalkable(c + 1, r) && !IsWalkable(c, r - 1) && !IsWalkable(c, r + 1);
				bool verticalBridge = IsWalkable(c, r - 1) && IsWalkable(c, r + 1) && !IsWalkable(c - 1, r) && !IsWalkable(c + 1, r);

				if (horizontalBridge || verticalBridge) {
					potentialWalls.push_back({ c, r });
				}
			}
		}

		std::shuffle(potentialWalls.begin(), potentialWalls.end(), rng);
		int carved = std::min(loopCount, static_cast<int>(potentialWalls.size()));
		for (int i = 0; i < carved; ++i) {
			SetTileType(potentialWalls[i].col, potentialWalls[i].row, TileType::Floor);

		}
	}

	void GridMap::PlaceEntitiesAndGenerators(int generatorCount, std::mt19937& rng) {
		SetTileType(1, 1, TileType::PlayerSpawn);
		_playerSpawnWorld = GridToWorldCenter(1, 1);

		std::random_device rd;
		std::mt19937 genRNG(rd());

		int midCol = _cols / 2;
		int midRow = _rows / 2;

		struct Bounds { int cMin, cMax, rMin, rMax; };
		Bounds quadrants[4] = {
			{ 2, midCol, 2, midRow },
			{ midCol + 1, _cols - 2, 2, midRow },
			{ 2, midCol, midRow + 1, _rows - 2 },
			{ midCol + 1, _cols - 2, midRow + 1, _rows - 2 }
		};

		for (int q = 0; q < std::min(generatorCount, 4); ++q) {
			std::vector<GridCoord> floorTiles;
			for (int r = quadrants[q].rMin; r <= quadrants[q].rMax; ++r) {
				for (int c = quadrants[q].cMin; c <= quadrants[q].cMax; ++c) {
					if (GetTileType(c, r) == TileType::Floor) {
						floorTiles.push_back({ c, r });
					}
				}
			}

			if (!floorTiles.empty()) {
				std::uniform_int_distribution<int> dist(0, static_cast<int>(floorTiles.size() - 1));
				GridCoord chosenTile = floorTiles[dist(genRNG)];
				SetTileType(chosenTile.col, chosenTile.row, TileType::Generator);
				_generatorCoords.push_back(chosenTile);
			}
		}

		GridCoord hunterCorners[3] = {
			{ _cols - 2, 1 },
			{ 1, _rows - 2 },
			{ _cols - 2, _rows - 2 }
		};

		for (const auto& corner : hunterCorners) {
			if (IsWalkable(corner.col, corner.row)) {
				SetTileType(corner.col, corner.row, TileType::HunterSpawn);
				_hunterSpawnsWorld.push_back(GridToWorldCenter(corner.col, corner.row));
			}
		}
	}
}