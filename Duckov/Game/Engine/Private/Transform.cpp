#include "Transform.h"
#include "ConstantBuffer.h"
#include "GameInstance.h"
CTransform::CTransform(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	:CComponent{pDevice, pContext}
{
}

HRESULT CTransform::Initialize_Prototype()
{
	XMStoreFloat4x4(&m_WorldMatrix, XMMatrixIdentity());
	return S_OK;
}

HRESULT CTransform::Initialize(void* pArg)
{
	auto pDesc = static_cast<TRANSFORM_DESC*>(pArg);
	if (pDesc == nullptr)
		return S_OK;

	m_fSpeedPerSec = pDesc->fSpeedPerSec;
	m_fRotationPerSec = XMConvertToRadians(pDesc->fDegreeRotPerSec);

	vector_t	vPos = { pDesc->fPosX,pDesc->fPosY,pDesc->fPosZ,1.f };
	Set_State(STATE::POSITION, vPos);

	return S_OK;
}

void CTransform::Set_WorldMatrix(matrix_t WorldMatrix)
{
	XMStoreFloat4x4(&m_WorldMatrix, WorldMatrix);
}

void CTransform::Move_Position(fvector_t vDir, f32_t fDeltaTime, shared_ptr<CNavigation> pNavigation)
{
	vector_t	vPosition = Get_State(STATE::POSITION);

	vPosition += vDir * m_fSpeedPerSec * fDeltaTime;

	if (nullptr == pNavigation || pNavigation->Can_Move(vPosition))
		Set_State(STATE::POSITION, vPosition);
	else
	{
		vector_t vSlidePos = Get_State(STATE::POSITION);
		vSlidePos += pNavigation->Get_CurCell()->Get_SlideDir(vPosition, vDir) * m_fSpeedPerSec * fDeltaTime;
		if(pNavigation->Can_Move(vSlidePos))
			Set_State(STATE::POSITION, vSlidePos);
	}
}

void CTransform::Move_To(fvector_t vGoal, f32_t fDeltaTime, f32_t fLimitDistance, shared_ptr<CNavigation> pNavigation)
{
	vector_t	vPos = Get_State(STATE::POSITION);
	vector_t	vDir = vGoal - vPos;

	f32_t	fMoveDistance = min(XMVectorGetX(XMVector3Length(vDir)), m_fSpeedPerSec * fDeltaTime);
	vPos += XMVector3Normalize(vDir) * fMoveDistance;

	//if (XMVectorGetX(XMVector3Length(vDir)) >= fLimitDistance)
	//	vPos += XMVector3Normalize(vDir) * m_fSpeedPerSec * fDeltaTime;

	if (nullptr == pNavigation || pNavigation->Can_Move(vPos))
		Set_State(STATE::POSITION, vPos);
	else
	{
		vector_t vSlidePos = Get_State(STATE::POSITION);
		vSlidePos += pNavigation->Get_CurCell()->Get_SlideDir(vPos, vDir) * m_fSpeedPerSec * fDeltaTime;
		if (pNavigation->Can_Move(vSlidePos))
			Set_State(STATE::POSITION, vSlidePos);
	}
}

void CTransform::Follow_Route(int32_t iGoalIndex, fvector_t vTargetPos, f32_t fDeltaTime, shared_ptr<CNavigation> pNavigation, f32_t fArriveDistance)
{
	if (nullptr == pNavigation)
		return ;

	m_fRoutTimer -= fDeltaTime;

	bool_t bGoalChanged = iGoalIndex != pNavigation->Get_RoutGoalIndex();
	bool_t bTargetMoved = XMVectorGetX(XMVector3LengthSq(vTargetPos - XMLoadFloat3(&m_vLastRouteTarget))) > 1.f * 1.f;
	bool_t bNoRoute = pNavigation->Get_Route().empty();


	// 0.3�ʿ� �ѹ��� + ��ǥ������ �ٲ���� �� + �÷��̾ 1.f �̵����� �� Route �ٽ� �����
	if (m_fRoutTimer <0.f && (bGoalChanged || bTargetMoved))
	{
		pNavigation->Make_Route(iGoalIndex, Get_State(STATE::POSITION), vTargetPos);
		XMStoreFloat3(&m_vLastRouteTarget, vTargetPos);
		m_fRoutTimer = 0.3f;
	}

	list<float3_t>& Route = pNavigation->Get_Route();
	// Route�� ����ִٸ� �����߰ų� �� �� ���� ����̰� �� ��쿡�� ��Ʈ�� �̵����� �ʰ� -> ���� �÷��̾ ���󰣴�.
	if (true == Route.empty())
	{
		vector_t vGoal = XMVectorSetY(vTargetPos, XMVectorGetY(Get_State(STATE::POSITION)));
		LookAtSmooth(vGoal, fDeltaTime);
		Move_To(vGoal, fDeltaTime, fArriveDistance, pNavigation);
		Set_State(STATE::POSITION, pNavigation->On_Navigation(Get_State(STATE::POSITION)));
		return;
	}

	// ���� �������� ������ Y���� �����Ѵ�.
	vector_t vGoal = XMLoadFloat3(&Route.front());
	vector_t vPos = Get_State(STATE::POSITION);
	vGoal = XMVectorSetY(XMVectorSetW(vGoal, 1.f), XMVectorGetY(vPos));

	// ������ ��ó(�⺻�� 0.3f)�� �Դٸ� Route���� ���� ���� �Ѿ��.
	if (XMVectorGetX(XMVector3Length(vGoal - vPos)) <= fArriveDistance)
	{
		Route.pop_front();
		return;
	}

	// �������� �ٶ󺸸鼭 �̵��Ѵ�
	LookAtSmooth(vGoal, fDeltaTime);
	Move_To(vGoal, fDeltaTime, fArriveDistance, pNavigation);

	Set_State(STATE::POSITION, pNavigation->On_Navigation(Get_State(STATE::POSITION)));

	return;
}

void CTransform::Go_Straight(f32_t fDeltaTime, shared_ptr<CNavigation> pNavigation)
{
	vector_t	vPosition	= Get_State(STATE::POSITION);
	vector_t	vLook		= Get_State(STATE::LOOK);
	vPosition += XMVector3Normalize(vLook) * m_fSpeedPerSec * fDeltaTime;

	if (nullptr == pNavigation || pNavigation->Can_Move(vPosition))
		Set_State(STATE::POSITION, vPosition);
	else
	{
		vector_t vSlidePos = Get_State(STATE::POSITION);
		vSlidePos += pNavigation->Get_CurCell()->Get_SlideDir(vPosition, vLook) * m_fSpeedPerSec * fDeltaTime;
		if (pNavigation->Can_Move(vSlidePos))
			Set_State(STATE::POSITION, vSlidePos);
	}
}

void CTransform::Go_Backward(f32_t fDeltaTime, shared_ptr<CNavigation> pNavigation)
{
	vector_t	vPosition = Get_State(STATE::POSITION);
	vector_t	vLook = Get_State(STATE::LOOK);
	vPosition -= XMVector3Normalize(vLook) * m_fSpeedPerSec * fDeltaTime;

	if (nullptr == pNavigation || pNavigation->Can_Move(vPosition))
		Set_State(STATE::POSITION, vPosition);
	else
	{
		vector_t vSlidePos = Get_State(STATE::POSITION);
		vSlidePos += pNavigation->Get_CurCell()->Get_SlideDir(vPosition, -vLook) * m_fSpeedPerSec * fDeltaTime;
		if (pNavigation->Can_Move(vSlidePos))
			Set_State(STATE::POSITION, vSlidePos);
	}
}

void CTransform::Go_Left(f32_t fDeltaTime, shared_ptr<CNavigation> pNavigation)
{
	vector_t	vPosition = Get_State(STATE::POSITION);
	vector_t	vRight = Get_State(STATE::RIGHT);
	vPosition -= XMVector3Normalize(vRight) * m_fSpeedPerSec * fDeltaTime;

	if (nullptr == pNavigation || pNavigation->Can_Move(vPosition))
		Set_State(STATE::POSITION, vPosition);
	else
	{
		vector_t vSlidePos = Get_State(STATE::POSITION);
		vSlidePos += pNavigation->Get_CurCell()->Get_SlideDir(vPosition, -vRight) * m_fSpeedPerSec * fDeltaTime;
		if (pNavigation->Can_Move(vSlidePos))
			Set_State(STATE::POSITION, vSlidePos);
	}
}

void CTransform::Go_Right(f32_t fDeltaTime, shared_ptr<CNavigation> pNavigation)
{
	vector_t	vPosition = Get_State(STATE::POSITION);
	vector_t	vRight = Get_State(STATE::RIGHT);
	vPosition += XMVector3Normalize(vRight) * m_fSpeedPerSec * fDeltaTime;

	if (nullptr == pNavigation || pNavigation->Can_Move(vPosition))
		Set_State(STATE::POSITION, vPosition);
	else
	{
		vector_t vSlidePos = Get_State(STATE::POSITION);
		vSlidePos += pNavigation->Get_CurCell()->Get_SlideDir(vPosition, vRight) * m_fSpeedPerSec * fDeltaTime;
		if (pNavigation->Can_Move(vSlidePos))
			Set_State(STATE::POSITION, vSlidePos);
	}
}

void CTransform::Turn(fvector_t vAxis, f32_t fDeltaTime)
{
	vector_t	vRight		= Get_State(STATE::RIGHT);
	vector_t	vUp			= Get_State(STATE::UP);
	vector_t	vLook		= Get_State(STATE::LOOK);

	matrix_t	RotationMatrix = XMMatrixRotationAxis(vAxis, m_fRotationPerSec * fDeltaTime);

	Set_State(STATE::RIGHT, XMVector3TransformNormal(vRight, RotationMatrix));
	Set_State(STATE::UP,	XMVector3TransformNormal(vUp, RotationMatrix));
	Set_State(STATE::LOOK,	XMVector3TransformNormal(vLook, RotationMatrix));
}

void CTransform::Rotation(fvector_t vAxis, f32_t fAngle)
{
	float3_t	vScaled = Get_Scaled();

	vector_t	vRight	= vector_t{1.f,0.f,0.f,0.f} * vScaled.x;
	vector_t	vUp		= vector_t{0.f,1.f,0.f,0.f} * vScaled.y;
	vector_t	vLook	= vector_t{0.f,0.f,1.f,0.f} * vScaled.z;

	matrix_t	RotationMatrix = XMMatrixRotationAxis(vAxis, fAngle);

	Set_State(STATE::RIGHT, XMVector3TransformNormal(vRight, RotationMatrix));
	Set_State(STATE::UP,	XMVector3TransformNormal(vUp, RotationMatrix));
	Set_State(STATE::LOOK,	XMVector3TransformNormal(vLook, RotationMatrix));
}

void CTransform::Rotation(f32_t fDegreeX, f32_t fDegreeY, f32_t fDegreeZ)
{
	float3_t	vScaled = Get_Scaled();

	vector_t	vRight = vector_t{ 1.f,0.f,0.f,0.f } *vScaled.x;
	vector_t	vUp = vector_t{ 0.f,1.f,0.f,0.f } *vScaled.y;
	vector_t	vLook = vector_t{ 0.f,0.f,1.f,0.f } *vScaled.z;

	vector_t	vQuaternion = XMQuaternionRotationRollPitchYaw(XMConvertToRadians(fDegreeX), XMConvertToRadians(fDegreeY), XMConvertToRadians(fDegreeZ));
	matrix_t	RotationMatrix = XMMatrixRotationQuaternion(vQuaternion);

	Set_State(STATE::RIGHT, XMVector3TransformNormal(vRight, RotationMatrix));
	Set_State(STATE::UP, XMVector3TransformNormal(vUp, RotationMatrix));
	Set_State(STATE::LOOK, XMVector3TransformNormal(vLook, RotationMatrix));
}

void CTransform::Set_Scale(f32_t ScaleX, f32_t ScaleY, f32_t ScaleZ)
{
	vector_t	vRight	= XMVector3Normalize(Get_State(STATE::RIGHT));
	vector_t	vUp		= XMVector3Normalize(Get_State(STATE::UP));
	vector_t	vLook	= XMVector3Normalize(Get_State(STATE::LOOK));

	Set_State(STATE::RIGHT, vRight * ScaleX);
	Set_State(STATE::UP,	vUp * ScaleY);
	Set_State(STATE::LOOK,	vLook * ScaleZ);
}

void CTransform::Scaling(f32_t ScaleX, f32_t ScaleY, f32_t ScaleZ)
{
	vector_t	vRight = Get_State(STATE::RIGHT);
	vector_t	vUp = Get_State(STATE::UP);
	vector_t	vLook = Get_State(STATE::LOOK);

	Set_State(STATE::RIGHT, vRight * ScaleX);
	Set_State(STATE::UP, vUp * ScaleY);
	Set_State(STATE::LOOK, vLook * ScaleZ);
}

void CTransform::LookAt(fvector_t vAt)
{
	float3_t	vScaled = Get_Scaled();

	vector_t	vLook	= vAt - Get_State(STATE::POSITION);
	vector_t	vRight	= XMVector3Cross(vector_t{ 0.f,1.f,0.f,0.f }, vLook);
	vector_t	vUp		= XMVector3Cross(vLook, vRight);

	if (XMVectorGetX(XMVector3LengthSq(vLook)) < 0.001f) return;
	if (XMVectorGetX(XMVector3LengthSq(vRight)) < 0.001f) return;

	Set_State(STATE::RIGHT, XMVector3Normalize(vRight) * vScaled.x);
	Set_State(STATE::UP,	XMVector3Normalize(vUp) * vScaled.y);
	Set_State(STATE::LOOK,	XMVector3Normalize(vLook) * vScaled.z);
}

void CTransform::LookAtSmooth(fvector_t vAt, f32_t fDeltaTime)
{
	vector_t	vRight = Get_State(STATE::RIGHT);
	vector_t	vUp = Get_State(STATE::UP);
	vector_t	vLook = Get_State(STATE::LOOK);

	vector_t	vTargetLook = vAt - Get_State(STATE::POSITION);
	if (XMVectorGetX(XMVector3LengthSq(vTargetLook)) < 0.00001f)
		return;
	
	f32_t		vAngle = acosf(XMVectorGetX(XMVector3Dot(vLook, XMVector3Normalize(vTargetLook))));
	if (XMConvertToDegrees(vAngle) < 0.0001f)
		return;

	vector_t	vAxis = XMVector3Cross(vLook, vTargetLook);
	if (XMVectorGetX(XMVector3LengthSq(vAxis)) < 1e-8f)
		vAxis = vUp;

	f32_t 		fStep = min(vAngle, m_fRotationPerSec * fDeltaTime);
	matrix_t	RotationMatrix = XMMatrixRotationAxis(vAxis, fStep);

	Set_State(STATE::RIGHT, XMVector3TransformNormal(vRight, RotationMatrix));
	Set_State(STATE::UP, XMVector3TransformNormal(vUp, RotationMatrix));
	Set_State(STATE::LOOK, XMVector3TransformNormal(vLook, RotationMatrix));
}

bool_t CTransform::Rotate_Around(fvector_t vCenter, f32_t fDir, f32_t fDeltaTime, shared_ptr<CNavigation> pNavigation)
{
	vector_t vPos = Get_State(STATE::POSITION);

	vector_t vOffset = vPos - vCenter;
	vOffset = XMVectorSetY(vOffset, 0.f);
	f32_t fRadius = XMVectorGetX(XMVector3Length(vOffset));
	if (fRadius < 0.001f)
		return false;

	f32_t	 fAngle = fDir * m_fSpeedPerSec * fDeltaTime / fRadius * 0.5f;
	vOffset = XMVector3TransformNormal(vOffset, XMMatrixRotationY(fAngle));

	vector_t vNewPos = vCenter + vOffset;
	vNewPos = XMVectorSetY(vNewPos, XMVectorGetY(vPos));
	if (nullptr != pNavigation && false == pNavigation->Can_Move(vNewPos))
		return false;

	Set_State(STATE::POSITION, vNewPos);
	return true;
}



shared_ptr<CTransform> CTransform::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
	auto pInstance = shared_ptr<CTransform>(new CTransform(pDevice, pContext));

	if (FAILED(pInstance->Initialize_Prototype()))
	{
		MSG_BOX("Clone Failed : CTransform");
		pInstance.reset();
	}
	return pInstance;
}


shared_ptr<CPrototype> CTransform::Clone(void* pArg)
{
	auto pInstance = shared_ptr<CPrototype>(new CTransform(*this));

	if (FAILED(pInstance->Initialize(pArg)))
	{
		MSG_BOX("Clone Failed : CTransform");
		pInstance.reset();
	}
	return pInstance;
}
