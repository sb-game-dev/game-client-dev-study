#ifndef Engine_Enum_h__
#define Engine_Enum_h__

namespace Engine
{

	enum class WINMODE { FULL, WIN, END };	

	enum class STATE { RIGHT, UP, LOOK, POSITION, END };

	enum class RENDERGROUP { PRIORITY, NONBLEND, BLEND, UI, END };

	enum class D3DTS { VIEW, PROJ, END };

	enum class DIMK { LB, RB, WHEEL, END };

	enum class DIMM { X, Y, WHEEL, END };

	enum class LIGHT { DIRECTIONAL, POINT, END };

	enum class VSLOT { WORLD, CAMERA, END };
	enum class GSLOT { CAMERA, END };
	enum class PSLOT { LIGHT, CAMERA, END };

	enum class SAMPLER_SLOT { POINT, LINEAR, END };
	enum class MODEL { NONANIM, ANIM, END };
	enum class COLLIDER { AABB, OBB, SPHERE, END };

	enum class DEFERRED_PS { DEBUG, LIGHT, COMBINED, END };

	//enum ROTATION { ROT_X, ROT_Y, ROT_Z, ROT_END };

	//enum TEXTUREID { TEX_NORMAL, TEX_CUBE, TEX_END };

	

	

}
#endif // Engine_Enum_h__
