#include "Globals.h"
#include "ModuleCamera.h"
#include "Keyboard.h"
#include "Mouse.h"

#include <algorithm>
#include <cmath>

static const float FOV_Y = XM_PIDIV4;
static const float NEAR_PLANE = 0.1f;
static const float FAR_PLANE = 1000.0f;

bool ModuleCamera::init()
{
    reset();
    return true;
}

void ModuleCamera::reset()
{
    position = Vector3(0.0f, 3.0f, 6.0f);
    yaw = 0.0f;
    pitch = -atan2f(3.0f, 6.0f);
    updateView();
}

Matrix ModuleCamera::getProjection(float aspect) const
{
    return Matrix::CreatePerspectiveFieldOfView(FOV_Y, aspect, NEAR_PLANE, FAR_PLANE);
}

void ModuleCamera::update()
{
    ImGuiIO& io = ImGui::GetIO();
    Mouse& mouse = Mouse::Get();
    Mouse::State ms = mouse.GetState();
    Keyboard::State ks = Keyboard::Get().GetState();

    bool wantLook = ms.rightButton && (looking || !io.WantCaptureMouse);

    if (wantLook != looking)
    {
        looking = wantLook;
        mouse.SetMode(looking ? Mouse::MODE_RELATIVE : Mouse::MODE_ABSOLUTE);
    }
    else if (looking)
    {
        yaw -= ms.x * mouseSensitivity;
        pitch -= ms.y * mouseSensitivity;

        const float limit = XMConvertToRadians(89.0f);
        pitch = std::clamp(pitch, -limit, limit);

        Quaternion rotation = Quaternion::CreateFromYawPitchRoll(yaw, pitch, 0.0f);
        Vector3 forward = Vector3::Transform(Vector3::Forward, rotation);
        Vector3 right = Vector3::Transform(Vector3::Right, rotation);

        Vector3 direction = Vector3::Zero;
        if (ks.IsKeyDown(Keyboard::Keys::W)) { direction += forward; }
        if (ks.IsKeyDown(Keyboard::Keys::S)) { direction -= forward; }
        if (ks.IsKeyDown(Keyboard::Keys::D)) { direction += right; }
        if (ks.IsKeyDown(Keyboard::Keys::A)) { direction -= right; }
        if (ks.IsKeyDown(Keyboard::Keys::E)) { direction += Vector3::Up; }
        if (ks.IsKeyDown(Keyboard::Keys::Q)) { direction -= Vector3::Up; }

        if (direction.LengthSquared() > 0.0f){
            direction.Normalize();
            float speed = moveSpeed * (ks.IsKeyDown(Keyboard::Keys::LeftShift) ? fastMultiplier : 1.0f);
            position += direction * speed * io.DeltaTime;
        }
    }

    if (!io.WantTextInput && ks.IsKeyDown(Keyboard::Keys::F)){
        reset();
    }

    updateView();
}

void ModuleCamera::updateView()
{
    Quaternion rotation = Quaternion::CreateFromYawPitchRoll(yaw, pitch, 0.0f);
    Vector3 forward = Vector3::Transform(Vector3::Forward, rotation);
    view = Matrix::CreateLookAt(position, position + forward, Vector3::Up);
}