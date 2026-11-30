#include "LevelTrigger.h"

HRESULT CLevelTrigger::Initialize_Prototype()
{
	if (FAILED(__super::Initialize_Prototype()))
		return E_FAIL;
	return S_OK;
}

HRESULT CLevelTrigger::Initialize(void* pArg)
{
	if (FAILED(__super::Initialize(pArg)))
		return E_FAIL;

	return S_OK;
}

void CLevelTrigger::Priority_Update(f32_t fDeltaTime)
{
	__super::Priority_Update(fDeltaTime);
}

void CLevelTrigger::Update(f32_t fDeltaTime)
{
	__super::Update(fDeltaTime);
}

void CLevelTrigger::Late_Update(f32_t fDeltaTime)
{
	__super::Late_Update(fDeltaTime);
}

HRESULT CLevelTrigger::Render()
{
	return S_OK;
}
