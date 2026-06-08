#pragma once

#include "CObj.h"

class CPlayer : public CObj
{
public:
    CPlayer();
    virtual ~CPlayer();

public:
    void Initialize()                       override;
    int  Update()                           override;
    void LateUpdate()                       override;
    void Render(Graphics* _pGraphics)       override;
    void Release()                          override;

private:
    void        KeyInput();
};

