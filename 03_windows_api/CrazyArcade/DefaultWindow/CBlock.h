#pragma once
#include "CObj.h"
class CBlock :
    public CObj
{
public:
    CBlock();
    ~CBlock();

public:
    void Initialize() override;
    int Update() override;
    void LateUpdate() override;
    void Render(HDC hDC) override;
    void Release() override;

};

