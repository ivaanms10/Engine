#pragma once

#include "Module.h"

class ModuleCamera : public Module
{
public:
    bool init() override;
    void update() override;
    void reset();
    void focus();

    const Matrix& getView() const { return view; }
    Matrix getProjection(float aspect) const;

private:
    enum class Mode { None, Look, Orbit };

    void setMode(Mode newMode);
    void lookAt(const Vector3& point);
    void updateView();
    Vector3 getForward() const;

    Vector3 position = Vector3::Zero;
    Vector3 target = Vector3::Zero;
    float yaw = 0.0f;
    float pitch = 0.0f;
    float orbitDistance = 1.0f;
    int lastScrollValue = 0;
    Mode mode = Mode::None;
    Matrix view = Matrix::Identity;
};