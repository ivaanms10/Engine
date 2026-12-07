#pragma once

#include "Module.h"

class ModuleCamera : public Module
{
public:
    bool init() override;
    void update() override;

    const Matrix& getView() const { return view; }
    Matrix getProjection(float aspect) const;

    void reset();

private:
    void updateView();

    Vector3 position = Vector3::Zero;
    float yaw = 0.0f;                    
    float pitch = 0.0f;                  
    float moveSpeed = 3.0f;              
    float fastMultiplier = 3.0f;         
    float mouseSensitivity = 0.003f;     
    bool looking = false;                
    Matrix view = Matrix::Identity;
};
