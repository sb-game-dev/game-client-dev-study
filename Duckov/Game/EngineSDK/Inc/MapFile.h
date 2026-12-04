#pragma once
#include "Engine_Defines.h"

NS_BEGIN(Engine)
typedef struct tagMapFileEntry
{
	float3_t vPosition = {};
	float4_t vQuaternion = { 0.f,0.f,0.f,1.f };
	float3_t vScale = { 1.f,1.f,1.f };
	wstring_t strModelPath = {};
}MAPFILE_ENTRY;

class ENGINE_DLL CMapFile
{
public:
	static HRESULT	Load_Entries(const wstring_t& strMapFilePath, vector<MAPFILE_ENTRY>& OutEntries);
	static HRESULT	Save_Entries(const wstring_t& strMapFilePath, const vector<MAPFILE_ENTRY>& Entries);

	static vector<wstring_t> Collect_UniqueModelPaths(const vector<MAPFILE_ENTRY>& Entries);

	static HRESULT Register_ModelPrototypes(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, uint32_t iPrototypeLevelIndex, const vector<wstring_t>& ModelPaths);

	static matrix_t Compute_WorldMatrix(const MAPFILE_ENTRY& Entry);

private:
	static bool_t Is_NonAnimModelFile(const wstring_t& strModelFilePath);
	static bool_t Read_ModelType(const wstring_t& strModelFilePath, MODEL& eOutType);

};

NS_END
