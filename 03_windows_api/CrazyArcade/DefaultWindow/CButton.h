#pragma once
#include "CObj.h"
class CButton :
    public CObj
{
public:
    CButton();
    virtual ~CButton();
public:
    void        Initialize()                   override;
    int         Update()                        override;
    void        LateUpdate()                   override;
    void        Render(Graphics* _pGraphics)   override;
    void        Release()                      override;

private:
    int         m_iDrawID;
};

