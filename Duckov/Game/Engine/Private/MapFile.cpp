#include "MapFile.h"
#include "GameInstance.h"
#include "Model.h"
namespace
{
	// 맵 파일 헤더 (v1). 모델 파일("DKMD")과 한 글자 다르게 해서 잘못 넣으면 바로 걸러진다.
	constexpr char_t   s_szMapMagic[4] = { 'D', 'K', 'M', 'P' };
	constexpr uint32_t s_iMapVersion   = 1;
	constexpr uint32_t s_iMaxStringLen = 1024;	// 깨진 파일에서 길이를 거대하게 읽어 resize가 터지는 것을 막는다

	bool_t Read_String(FILE* pFile, wstring_t& strOut)
	{
		uint32_t iLength = {};
		if (1 != fread(&iLength, sizeof(uint32_t), 1, pFile) || iLength > s_iMaxStringLen)
			return false;
		strOut.resize(iLength);
		return iLength == fread(strOut.data(), sizeof(wchar_t), iLength, pFile);
	}

	void Write_String(FILE* pFile, const wstring_t& str)
	{
		uint32_t iLength = static_cast<uint32_t>(str.length());
		fwrite(&iLength, sizeof(uint32_t), 1, pFile);
		fwrite(str.data(), sizeof(wchar_t), iLength, pFile);
	}

	bool_t Read_Transform(FILE* pFile, MAPFILE_ENTRY& Entry)
	{
		return 1 == fread(&Entry.vPosition, sizeof(float3_t), 1, pFile)
			&& 1 == fread(&Entry.vQuaternion, sizeof(float4_t), 1, pFile)
			&& 1 == fread(&Entry.vScale, sizeof(float3_t), 1, pFile);
	}
}
HRESULT CMapFile::Load_Entries(const wstring_t& strMapFilePath, vector<MAPFILE_ENTRY>& OutEntries)
{
	OutEntries.clear();

	FILE* pFile = { nullptr };
	if (0 != _wfopen_s(&pFile, strMapFilePath.c_str(), L"rb") || nullptr == pFile)
	{
#ifdef _DEBUG
		OutputDebugString((L"[CMapFile] 맵 파일 없음 : " + strMapFilePath + L"\n").c_str());
#endif
		return E_FAIL;
	}

	HRESULT hr = Parse_File(pFile, OutEntries);

	fclose(pFile);

	if (FAILED(hr))
		OutEntries.clear();

	return hr;
}

HRESULT CMapFile::Save_Entries(const wstring_t& strMapFilePath, const vector<MAPFILE_ENTRY>& Entries)
{
	FILE* pFile = { nullptr };
	if (0 != _wfopen_s(&pFile, strMapFilePath.c_str(), L"wb") || nullptr == pFile)
		return E_FAIL;

	fwrite(s_szMapMagic, sizeof(s_szMapMagic), 1, pFile);
	fwrite(&s_iMapVersion, sizeof(uint32_t), 1, pFile);

	uint32_t iNumObject = static_cast<uint32_t>(Entries.size());
	fwrite(&iNumObject, sizeof(uint32_t), 1, pFile);

	for (const auto& Entry : Entries)
	{
		fwrite(&Entry.vPosition, sizeof(float3_t), 1, pFile);
		fwrite(&Entry.vQuaternion, sizeof(float4_t), 1, pFile);
		fwrite(&Entry.vScale, sizeof(float3_t), 1, pFile);
		Write_String(pFile, Entry.strModelPath);
	}
	fclose(pFile);
	return S_OK;
}

vector<wstring_t> CMapFile::Collect_UniqueModelPaths(const vector<MAPFILE_ENTRY>& Entries)
{
	vector<wstring_t> ModelPaths;
	ModelPaths.reserve(Entries.size());
	for (const auto& Entry : Entries)
	{
		if (false == Entry.strModelPath.empty())
			ModelPaths.push_back(Normalize_AssetPath(Entry.strModelPath));
	}
	sort(ModelPaths.begin(), ModelPaths.end());
	ModelPaths.erase(unique(ModelPaths.begin(), ModelPaths.end()), ModelPaths.end());

	return ModelPaths;
}

HRESULT CMapFile::Register_ModelPrototypes(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, uint32_t iPrototypeLevelIndex, const vector<wstring_t>& ModelPaths)
{
	uint32_t iNumLoaded = {}, iNumSkipped = {};
	for (const auto& strModelPath : ModelPaths)
	{
		const wstring_t strTag = Normalize_AssetPath(strModelPath);
		if (CGameInstance::Get().Has_Prototype(iPrototypeLevelIndex, strTag))
			continue;
		const wstring_t strModelFilePath = L"../../../Resource/" + strTag;
		if (false == Is_NonAnimModelFile(strModelFilePath))
		{
			++iNumSkipped;
			continue;
		}
		char_t szPath[MAX_PATH] = {};
		WideCharToMultiByte(CP_ACP, 0, strModelFilePath.c_str(), -1, szPath, MAX_PATH, nullptr, nullptr);

		auto pModel = CModel::Create(pDevice, pContext, MODEL::NONANIM, szPath);
		if (nullptr == pModel)
		{
			++iNumSkipped;
			continue;
		}
		if (FAILED(CGameInstance::Get().Add_Prototype(iPrototypeLevelIndex, strTag, pModel)))
			return E_FAIL;
		++iNumLoaded;
	}
#ifdef _DEBUG
	wchar_t szLog[128] = {};
	wsprintf(szLog, L"[CMapFile] 모델 등록 %u개, 건너뜀 %u개\n", iNumLoaded, iNumSkipped);
	OutputDebugString(szLog);
#endif
	return S_OK;
}

matrix_t CMapFile::Compute_WorldMatrix(const MAPFILE_ENTRY& Entry)
{
	// CMapObject::Set_Transform과 같은 결과가 나오도록 쿼터니언을 정규화한다
	return XMMatrixScaling(Entry.vScale.x, Entry.vScale.y, Entry.vScale.z)
		* XMMatrixRotationQuaternion(XMQuaternionNormalize(XMLoadFloat4(&Entry.vQuaternion)))
		* XMMatrixTranslation(Entry.vPosition.x, Entry.vPosition.y, Entry.vPosition.z);
}

HRESULT CMapFile::Parse_File(FILE* pFile, vector<MAPFILE_ENTRY>& OutEntries)
{
	// 헤더 검사 : "DKMP" + 버전. 맵 파일이 아니거나 더 새 버전이면 읽지 않는다
	char_t   szMagic[4] = {};
	uint32_t iVersion = {};
	if (1 != fread(szMagic, sizeof(szMagic), 1, pFile) ||
		1 != fread(&iVersion, sizeof(uint32_t), 1, pFile))
		return E_FAIL;

	if (0 != memcmp(szMagic, s_szMapMagic, sizeof(szMagic)) || iVersion > s_iMapVersion)
		return E_FAIL;

	uint32_t iNumObject = {};
	if (1 != fread(&iNumObject, sizeof(uint32_t), 1, pFile))
		return E_FAIL;

	OutEntries.reserve(iNumObject);

	for (uint32_t i = 0; i < iNumObject; ++i)
	{
		MAPFILE_ENTRY Entry = {};

		if (false == Read_Transform(pFile, Entry) || false == Read_String(pFile, Entry.strModelPath))
			return E_FAIL;

		OutEntries.push_back(move(Entry));
	}

	return S_OK;
}

bool_t CMapFile::Is_NonAnimModelFile(const wstring_t& strModelFilePath)
{
	FILE* pFile = { nullptr };
	if (0 != _wfopen_s(&pFile, strModelFilePath.c_str(), L"rb") || nullptr == pFile)
		return false;

	char_t   szMagic[4] = {};
	uint32_t iVersion = {};
	uint32_t iType = {};

	const bool_t bRead = 1 == fread(szMagic, sizeof(szMagic), 1, pFile)
		&& 1 == fread(&iVersion, sizeof(uint32_t), 1, pFile)
		&& 1 == fread(&iType, sizeof(uint32_t), 1, pFile);

	fclose(pFile);

	return bRead && iType == ETOUI(MODEL::NONANIM); // 애니메이션 없는 모델인지 확인
}
