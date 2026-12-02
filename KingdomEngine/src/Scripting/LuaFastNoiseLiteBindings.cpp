#include "LuaBindings.h"

#include <FastNoiseLite/FastNoiseLite.h>

#include <cmath>
#include <limits>
#include <new>
#include <string_view>

namespace KE
{
	namespace LuaBindings
	{
		namespace
		{
			const char* FastNoiseLiteMetatable = "KingdomEngine.FastNoiseLite";

			template<typename T>
			struct EnumEntry
			{
				const char* name;
				T value;
			};

			const EnumEntry<FastNoiseLite::NoiseType> NoiseTypes[] = {
				{ "OpenSimplex2", FastNoiseLite::NoiseType_OpenSimplex2 },
				{ "OpenSimplex2S", FastNoiseLite::NoiseType_OpenSimplex2S },
				{ "Cellular", FastNoiseLite::NoiseType_Cellular },
				{ "Perlin", FastNoiseLite::NoiseType_Perlin },
				{ "ValueCubic", FastNoiseLite::NoiseType_ValueCubic },
				{ "Value", FastNoiseLite::NoiseType_Value }
			};

			const EnumEntry<FastNoiseLite::FractalType> FractalTypes[] = {
				{ "None", FastNoiseLite::FractalType_None },
				{ "FBm", FastNoiseLite::FractalType_FBm },
				{ "Ridged", FastNoiseLite::FractalType_Ridged },
				{ "PingPong", FastNoiseLite::FractalType_PingPong },
				{ "DomainWarpProgressive", FastNoiseLite::FractalType_DomainWarpProgressive },
				{ "DomainWarpIndependent", FastNoiseLite::FractalType_DomainWarpIndependent }
			};

			const EnumEntry<FastNoiseLite::RotationType3D> RotationTypes3D[] = {
				{ "None", FastNoiseLite::RotationType3D_None },
				{ "ImproveXYPlanes", FastNoiseLite::RotationType3D_ImproveXYPlanes },
				{ "ImproveXZPlanes", FastNoiseLite::RotationType3D_ImproveXZPlanes }
			};

			const EnumEntry<FastNoiseLite::CellularDistanceFunction> CellularDistanceFunctions[] = {
				{ "Euclidean", FastNoiseLite::CellularDistanceFunction_Euclidean },
				{ "EuclideanSq", FastNoiseLite::CellularDistanceFunction_EuclideanSq },
				{ "Manhattan", FastNoiseLite::CellularDistanceFunction_Manhattan },
				{ "Hybrid", FastNoiseLite::CellularDistanceFunction_Hybrid }
			};

			const EnumEntry<FastNoiseLite::CellularReturnType> CellularReturnTypes[] = {
				{ "CellValue", FastNoiseLite::CellularReturnType_CellValue },
				{ "Distance", FastNoiseLite::CellularReturnType_Distance },
				{ "Distance2", FastNoiseLite::CellularReturnType_Distance2 },
				{ "Distance2Add", FastNoiseLite::CellularReturnType_Distance2Add },
				{ "Distance2Sub", FastNoiseLite::CellularReturnType_Distance2Sub },
				{ "Distance2Mul", FastNoiseLite::CellularReturnType_Distance2Mul },
				{ "Distance2Div", FastNoiseLite::CellularReturnType_Distance2Div }
			};

			const EnumEntry<FastNoiseLite::DomainWarpType> DomainWarpTypes[] = {
				{ "OpenSimplex2", FastNoiseLite::DomainWarpType_OpenSimplex2 },
				{ "OpenSimplex2Reduced", FastNoiseLite::DomainWarpType_OpenSimplex2Reduced },
				{ "BasicGrid", FastNoiseLite::DomainWarpType_BasicGrid }
			};

			FastNoiseLite* CheckNoise(lua_State* state)
			{
				return static_cast<FastNoiseLite*>(
					luaL_checkudata(state, 1, FastNoiseLiteMetatable));
			}

			float CheckFiniteFloat(lua_State* state, int argument)
			{
				const lua_Number value = luaL_checknumber(state, argument);
				if (!std::isfinite(value) ||
					value < std::numeric_limits<float>::lowest() ||
					value > std::numeric_limits<float>::max())
				{
					luaL_argerror(state, argument, "expected a finite number in float range");
					return 0.0f;
				}
				return static_cast<float>(value);
			}

			template<typename T, std::size_t N>
			T CheckEnum(
				lua_State* state, int argument, const EnumEntry<T>(&entries)[N])
			{
				std::size_t length = 0;
				const char* name = luaL_checklstring(state, argument, &length);
				const std::string_view requested(name, length);
				for (const EnumEntry<T>& entry : entries)
				{
					if (requested == entry.name)
						return entry.value;
				}

				luaL_argerror(state, argument, "unknown FastNoiseLite enum value");
				return entries[0].value;
			}

			template<typename T, std::size_t N>
			void PushEnumTable(
				lua_State* state, int tableIndex, const char* field,
				const EnumEntry<T>(&entries)[N])
			{
				lua_newtable(state);
				for (const EnumEntry<T>& entry : entries)
				{
					lua_pushstring(state, entry.name);
					lua_setfield(state, -2, entry.name);
				}
				lua_setfield(state, tableIndex, field);
			}

			int LuaFastNoiseLiteNew(lua_State* state)
			{
				const int seed = lua_isnoneornil(state, 1)
					? 1337 : CheckInteger(state, 1);
				void* storage = lua_newuserdatauv(state, sizeof(FastNoiseLite), 0);
				new (storage) FastNoiseLite(seed);
				luaL_setmetatable(state, FastNoiseLiteMetatable);
				return 1;
			}

			int LuaFastNoiseLiteDestroy(lua_State* state)
			{
				CheckNoise(state)->~FastNoiseLite();
				return 0;
			}

			int LuaFastNoiseLiteSetSeed(lua_State* state)
			{
				CheckNoise(state)->SetSeed(CheckInteger(state, 2));
				return 0;
			}

			int LuaFastNoiseLiteSetFrequency(lua_State* state)
			{
				CheckNoise(state)->SetFrequency(CheckFiniteFloat(state, 2));
				return 0;
			}

			int LuaFastNoiseLiteSetNoiseType(lua_State* state)
			{
				CheckNoise(state)->SetNoiseType(CheckEnum(state, 2, NoiseTypes));
				return 0;
			}

			int LuaFastNoiseLiteSetRotationType3D(lua_State* state)
			{
				CheckNoise(state)->SetRotationType3D(
					CheckEnum(state, 2, RotationTypes3D));
				return 0;
			}

			int LuaFastNoiseLiteSetFractalType(lua_State* state)
			{
				CheckNoise(state)->SetFractalType(CheckEnum(state, 2, FractalTypes));
				return 0;
			}

			int LuaFastNoiseLiteSetFractalOctaves(lua_State* state)
			{
				const int octaves = CheckInteger(state, 2);
				if (octaves < 1 || octaves > 64)
				{
					luaL_argerror(state, 2, "octaves must be between 1 and 64");
					return 0;
				}
				CheckNoise(state)->SetFractalOctaves(octaves);
				return 0;
			}

			int LuaFastNoiseLiteSetFractalLacunarity(lua_State* state)
			{
				CheckNoise(state)->SetFractalLacunarity(CheckFiniteFloat(state, 2));
				return 0;
			}

			int LuaFastNoiseLiteSetFractalGain(lua_State* state)
			{
				CheckNoise(state)->SetFractalGain(CheckFiniteFloat(state, 2));
				return 0;
			}

			int LuaFastNoiseLiteSetFractalWeightedStrength(lua_State* state)
			{
				CheckNoise(state)->SetFractalWeightedStrength(CheckFiniteFloat(state, 2));
				return 0;
			}

			int LuaFastNoiseLiteSetFractalPingPongStrength(lua_State* state)
			{
				CheckNoise(state)->SetFractalPingPongStrength(CheckFiniteFloat(state, 2));
				return 0;
			}

			int LuaFastNoiseLiteSetCellularDistanceFunction(lua_State* state)
			{
				CheckNoise(state)->SetCellularDistanceFunction(
					CheckEnum(state, 2, CellularDistanceFunctions));
				return 0;
			}

			int LuaFastNoiseLiteSetCellularReturnType(lua_State* state)
			{
				CheckNoise(state)->SetCellularReturnType(
					CheckEnum(state, 2, CellularReturnTypes));
				return 0;
			}

			int LuaFastNoiseLiteSetCellularJitter(lua_State* state)
			{
				CheckNoise(state)->SetCellularJitter(CheckFiniteFloat(state, 2));
				return 0;
			}

			int LuaFastNoiseLiteSetDomainWarpType(lua_State* state)
			{
				CheckNoise(state)->SetDomainWarpType(CheckEnum(state, 2, DomainWarpTypes));
				return 0;
			}

			int LuaFastNoiseLiteSetDomainWarpAmp(lua_State* state)
			{
				CheckNoise(state)->SetDomainWarpAmp(CheckFiniteFloat(state, 2));
				return 0;
			}

			int LuaFastNoiseLiteGetNoise2D(lua_State* state)
			{
				const float x = CheckFiniteFloat(state, 2);
				const float y = CheckFiniteFloat(state, 3);
				lua_pushnumber(state, CheckNoise(state)->GetNoise(x, y));
				return 1;
			}

			int LuaFastNoiseLiteGetNoise3D(lua_State* state)
			{
				const float x = CheckFiniteFloat(state, 2);
				const float y = CheckFiniteFloat(state, 3);
				const float z = CheckFiniteFloat(state, 4);
				lua_pushnumber(state, CheckNoise(state)->GetNoise(x, y, z));
				return 1;
			}

			int LuaFastNoiseLiteDomainWarp2D(lua_State* state)
			{
				float x = CheckFiniteFloat(state, 2);
				float y = CheckFiniteFloat(state, 3);
				CheckNoise(state)->DomainWarp(x, y);
				lua_pushnumber(state, x);
				lua_pushnumber(state, y);
				return 2;
			}

			int LuaFastNoiseLiteDomainWarp3D(lua_State* state)
			{
				float x = CheckFiniteFloat(state, 2);
				float y = CheckFiniteFloat(state, 3);
				float z = CheckFiniteFloat(state, 4);
				CheckNoise(state)->DomainWarp(x, y, z);
				lua_pushnumber(state, x);
				lua_pushnumber(state, y);
				lua_pushnumber(state, z);
				return 3;
			}
		}

		void RegisterFastNoiseLiteBindings(lua_State* state)
		{
			if (luaL_newmetatable(state, FastNoiseLiteMetatable))
			{
				lua_pushvalue(state, -1);
				lua_setfield(state, -2, "__index");
				lua_pushcfunction(state, LuaFastNoiseLiteDestroy);
				lua_setfield(state, -2, "__gc");
				lua_pushliteral(state, "FastNoiseLite");
				lua_setfield(state, -2, "__metatable");
				const luaL_Reg methods[] = {
					{ "set_seed", LuaFastNoiseLiteSetSeed },
					{ "set_frequency", LuaFastNoiseLiteSetFrequency },
					{ "set_noise_type", LuaFastNoiseLiteSetNoiseType },
					{ "set_rotation_type_3d", LuaFastNoiseLiteSetRotationType3D },
					{ "set_fractal_type", LuaFastNoiseLiteSetFractalType },
					{ "set_fractal_octaves", LuaFastNoiseLiteSetFractalOctaves },
					{ "set_fractal_lacunarity", LuaFastNoiseLiteSetFractalLacunarity },
					{ "set_fractal_gain", LuaFastNoiseLiteSetFractalGain },
					{ "set_fractal_weighted_strength",
						LuaFastNoiseLiteSetFractalWeightedStrength },
					{ "set_fractal_ping_pong_strength",
						LuaFastNoiseLiteSetFractalPingPongStrength },
					{ "set_cellular_distance_function",
						LuaFastNoiseLiteSetCellularDistanceFunction },
					{ "set_cellular_return_type", LuaFastNoiseLiteSetCellularReturnType },
					{ "set_cellular_jitter", LuaFastNoiseLiteSetCellularJitter },
					{ "set_domain_warp_type", LuaFastNoiseLiteSetDomainWarpType },
					{ "set_domain_warp_amp", LuaFastNoiseLiteSetDomainWarpAmp },
					{ "get_noise_2d", LuaFastNoiseLiteGetNoise2D },
					{ "get_noise_3d", LuaFastNoiseLiteGetNoise3D },
					{ "domain_warp_2d", LuaFastNoiseLiteDomainWarp2D },
					{ "domain_warp_3d", LuaFastNoiseLiteDomainWarp3D },
					{ nullptr, nullptr }
				};
				luaL_setfuncs(state, methods, 0);
			}
			lua_pop(state, 1);

			lua_newtable(state);
			lua_pushcfunction(state, LuaFastNoiseLiteNew);
			lua_setfield(state, -2, "new");
			PushEnumTable(state, -2, "NoiseType", NoiseTypes);
			PushEnumTable(state, -2, "FractalType", FractalTypes);
			PushEnumTable(state, -2, "RotationType3D", RotationTypes3D);
			PushEnumTable(state, -2, "CellularDistanceFunction", CellularDistanceFunctions);
			PushEnumTable(state, -2, "CellularReturnType", CellularReturnTypes);
			PushEnumTable(state, -2, "DomainWarpType", DomainWarpTypes);
			lua_setglobal(state, "FastNoiseLite");
		}
	}
}
