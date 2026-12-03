#ifndef Engine_Struct_h__
#define Engine_Struct_h__

#include "Engine_Typedef.h"

namespace Engine
{
	typedef struct tagEngineDesc
	{
		HINSTANCE       hInstance;
		HWND			hWnd;
		WINMODE			eWinMode;
		uint32_t		iWinSizeX, iWinSizeY;
		uint32_t		iNumLevels;
	}ENGINE_DESC;

	// GPU가 사용하는 정점 정보
	typedef struct tagVtxColor
	{
		float3_t	vPosition;
		float4_t	vColor;

		static constexpr uint32_t iNumElements = 2;
		static constexpr D3D11_INPUT_ELEMENT_DESC Elements[iNumElements] =
		{
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		};

	}VTXCOL;

	//typedef struct tagVtxPOS
	//{
	//	float3_t	vPosition;
	//	static constexpr uint32_t iNumElements = 1;
	//	static constexpr D3D11_INPUT_ELEMENT_DESC Elements[iNumElements] =
	//	{
	//		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
	//	};
	//}VTXPOS;

	typedef struct tagVtxNorm
	{
		float3_t	vPosition;
		float3_t	vNormal;
		float2_t	Tex;
		static constexpr uint32_t iNumElements = 3;
		static constexpr D3D11_INPUT_ELEMENT_DESC Elements[iNumElements] =
		{
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT,0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,   0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		};
	}VTXNORM;

	typedef struct tagVtxCube
	{
		float3_t	vPosition;
		float3_t	vNormal;
		float3_t	Tex;
		static constexpr uint32_t iNumElements = 3;
		static constexpr D3D11_INPUT_ELEMENT_DESC Elements[iNumElements] =
		{
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT,0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32B32_FLOAT,0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		};
	}VTXCUBE;

	typedef struct tagVtxNormInstance
	{
		static constexpr uint32_t	iNumElements = 7;
		static constexpr D3D11_INPUT_ELEMENT_DESC Elements[iNumElements] =
		{
			// 슬롯0: 정점(기존 VTXNORM과 동일)
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT,0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,   0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			// 슬롯1: 인스턴스
			{ "WORLD" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT,1,0, D3D11_INPUT_PER_INSTANCE_DATA,1},
			{ "WORLD" , 1, DXGI_FORMAT_R32G32B32A32_FLOAT,1,16,D3D11_INPUT_PER_INSTANCE_DATA,1},
			{ "WORLD" , 2, DXGI_FORMAT_R32G32B32A32_FLOAT,1,32,D3D11_INPUT_PER_INSTANCE_DATA,1},
			{ "WORLD" , 3, DXGI_FORMAT_R32G32B32A32_FLOAT,1,48,D3D11_INPUT_PER_INSTANCE_DATA,1},
		};
	}VTXNORM_INSTANCE;

	typedef struct tagVertexMesh
	{
		XMFLOAT3			vPosition;
		XMFLOAT3			vNormal;
		XMFLOAT3			vTangent;
		XMFLOAT3			vBinormal;
		XMFLOAT2			vTexcoord;

		static constexpr uint32_t		iNumElements = { 5 };
		static constexpr D3D11_INPUT_ELEMENT_DESC		Elements[] = {
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "BINORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 36, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 48, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		};
	}VTXMESH;

	typedef struct tagVertexAnimationMesh
	{
		XMFLOAT3			vPosition;
		XMFLOAT3			vNormal;
		XMFLOAT3			vTangent;
		XMFLOAT3			vBinormal;
		XMFLOAT2			vTexcoord;
		XMUINT4				vBlendIndex;   
		XMFLOAT4			vBlendWeight;  

		static constexpr uint32_t		iNumElements = { 7 };
		static constexpr D3D11_INPUT_ELEMENT_DESC		Elements[] = {
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "BINORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 36, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 48, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{"BLENDINDEX",  0, DXGI_FORMAT_R32G32B32A32_UINT,  0, 56, D3D11_INPUT_PER_VERTEX_DATA, 0},
			{"BLENDWEIGHT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 72, D3D11_INPUT_PER_VERTEX_DATA, 0},
		};
	}VTXANIMMESH;

	struct DirectionalLight
	{
		float4_t	Ambient;
		float4_t	Diffuse;
		float4_t	Specular;
		float3_t	Direction;
		f32_t		Pad;
	};

	struct PointLight
	{
		float4_t	Ambient;
		float4_t	Diffuse;
		float4_t	Specular;

		float3_t	Position;
		f32_t		Range;

		float3_t	Att;
		f32_t		Pad;
	};

	struct SpotLight
	{
		float4_t	Ambient;
		float4_t	Diffuse;
		float4_t	Specular;

		float3_t	Position;		// 빛의 시작점
		f32_t		Range;			// 빛의 적용 범위

		float3_t	Direction;		// 방향
		f32_t		Spot;			// 각도 조절

		float3_t	Att;			// 감쇠
		f32_t		Pad;
	};

	typedef struct tagCBPerObject
	{
		float4x4_t	mat_World;
		float4x4_t	mat_WorldInvTranspose;
	}CB_PER_OBJECT;

	typedef struct tagCBFog
	{
		float4_t	FogColor;
		f32_t		FogStart;	// 카메라에서 이만큼 떨어진 곳부터 안개가 끼기 시작한다 -> 카메라가 이동하면 안개도 같이 이동한다.
		f32_t		FogRange;	
		float2_t	Pad;
	}CB_FOG;


	typedef struct tagVtxUIInstance
	{
		float4_t    vRect;      // left, top, width, height (화면 픽셀, 좌상단 원점)
		float4_t    vColor;     // RGBA
		float4_t    vShape;     // x: 모서리 반지름, y: 테두리 두께(0=채움), z: 0 도형 / 1 아이콘, w: 아이콘 번호
		float4_t    vUV;        // 아이콘 UV (0,0,1,1)

		static constexpr uint32_t iNumElements = 7;
		static constexpr D3D11_INPUT_ELEMENT_DESC Elements[iNumElements] =
		{
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0,  0, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 12, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, 24, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "UIRECT",   0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1,  0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "UICOLOR",  0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "UISHAPE",  0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "UIUV",     0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		};
	}VTXUI_INSTANCE;

	typedef struct tagVtxUIInstanceCircle
	{
		float4_t    vCircleInfo;	// CenterX, CenterY, R, r (큰 반지름, 작은 반지름)
		float4_t    vColor;			// RGBA
		f32_t		fDegree;		// 각도
		float2_t    vShape;			// z: 0 도형 / 1 아이콘, w: 아이콘 번호
		f32_t		fCirclePad;		// Padding

		static constexpr uint32_t iNumElements = 8;
		static constexpr D3D11_INPUT_ELEMENT_DESC Elements[iNumElements] =
		{
			{ "POSITION",	0, DXGI_FORMAT_R32G32B32_FLOAT,    0,  0, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "NORMAL",		0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 12, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "TEXCOORD",	0, DXGI_FORMAT_R32G32_FLOAT,       0, 24, D3D11_INPUT_PER_VERTEX_DATA,   0 },

			{ "CIRCLEINFO", 0, DXGI_FORMAT_R32G32B32A32_FLOAT,	1,  0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "UICOLOR",	0, DXGI_FORMAT_R32G32B32A32_FLOAT,	1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "DEGREE",		0, DXGI_FORMAT_R32_FLOAT,			1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "SHAPE",		0, DXGI_FORMAT_R32G32_FLOAT,		1, 36, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "CIRCLEPAD",  0, DXGI_FORMAT_R32_FLOAT,	1, 44, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		};
	}VTXUI_INSTANCE_CIRCLE;

	typedef struct tagVtxMeshInstance
	{
		static constexpr uint32_t iNumElements = 9;
		static constexpr D3D11_INPUT_ELEMENT_DESC Elements[iNumElements] =
		{
			// 슬롯0: VTXMESH
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "TANGENT",  0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "BINORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 36, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, 48, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			// 슬롯1: 인스턴스 월드 행렬
			{ "WORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1,  0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "WORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "WORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "WORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		};
	}VTXMESH_INSTANCE;

	typedef struct tagCbMouseInfo
	{
		float2_t	vMousePos;
		f32_t		fRange;
		f32_t		Pad;
	}CB_MOUSEINFO;

	typedef struct tagPipeLineDesc
	{
		XMFLOAT4X4						PerspectiveTransformMatrices[ETOI(D3DTS::END)];
		XMFLOAT4X4						OrthoTransformMatrices[ETOI(D3DTS::END)];
		XMFLOAT4X4						PerspectiveTransformInverseMatrices[ETOI(D3DTS::END)];
		XMFLOAT4X4						OrthoTransformInverseMatrices[ETOI(D3DTS::END)];
		XMFLOAT4						vCamPosition;
	}PIPELINE_DESC;

	typedef struct tagKeyFrame
	{
		XMFLOAT3		vScale;
		XMFLOAT4		vRotation;
		XMFLOAT3		vPosition;
		float			fTrackPosition;
	}KEYFRAME;

	typedef struct tagBoneSRT
	{
		float3_t vScale;
		float4_t vRotation;
		float3_t vPosition;
	}BONE_SRT;

	typedef struct tagDamageDesc
	{
		f32_t		fDamage = { 0.f };
		float3_t	vHitPos = {};
		float3_t	vHitDir = {};
		uint32_t	iDamageType = {};
		weak_ptr<class CGameObject> pAttackObject;
		weak_ptr<class CGameObject> pWeapon;
	}DAMAGE_DESC;
}

#endif // Engine_Struct_h__
