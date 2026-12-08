#include "Globals.h"
#include "ModuleCamera.h"

#include "Keyboard.h"
#include "Mouse.h"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr float FOV_Y = XM_PIDIV4;
    constexpr float NEAR_PLANE = 0.1f;
    constexpr float FAR_PLANE = 1000.0f;

    constexpr float MOVE_SPEED = 3.0f;
    constexpr float FAST_MULTIPLIER = 2.0f;
    constexpr float MOUSE_SENSITIVITY = 0.003f;
    constexpr float ZOOM_STEP = 0.5f;
    constexpr float WHEEL_NOTCH = 120.0f;
    constexpr float FOCUS_DISTANCE = 4.0f;
    constexpr float MIN_ORBIT_DISTANCE = 0.1f;
    constexpr float PITCH_LIMIT = 89.0f * XM_PI / 180.0f;

    Vector3 getMoveDirection(const Keyboard::State& keys, const Vector3& forward)
    {
        Vector3 right = forward.Cross(Vector3::Up);
        right.Normalize();

        Vector3 direction = Vector3::Zero;
        if (keys.IsKeyDown(Keyboard::Keys::W)) { direction += forward; }
        if (keys.IsKeyDown(Keyboard::Keys::S)) { direction -= forward; }
        if (keys.IsKeyDown(Keyboard::Keys::D)) { direction += right; }
        if (keys.IsKeyDown(Keyboard::Keys::A)) { direction -= right; }
        if (keys.IsKeyDown(Keyboard::Keys::E)) { direction += Vector3::Up; }
        if (keys.IsKeyDown(Keyboard::Keys::Q)) { direction -= Vector3::Up; }

        if (direction.LengthSquared() > 0.0f) {
            direction.Normalize();
        }

        return direction;
    }
}

// Initializes the camera module and resets its position and orientation
bool ModuleCamera::init()
{
    reset();
    return true;
}

// Resets the camera's position and orientation to default values
void ModuleCamera::reset()
{
    position = Vector3(0.0f, 3.0f, 6.0f);
    lookAt(target);
    updateView();
}

// Returns the projection matrix based on the camera's field of view, aspect ratio, and near/far planes
Matrix ModuleCamera::getProjection(float aspect) const
{
    return Matrix::CreatePerspectiveFieldOfView(FOV_Y, aspect, NEAR_PLANE, FAR_PLANE);
}

// Sets the camera's position to focus on the target point at a fixed distance
void ModuleCamera::focus()
{
    position = target - getForward() * FOCUS_DISTANCE;
}

// Updates the camera's position and orientation based on user input and time delta
void ModuleCamera::update()
{
    const ImGuiIO& io = ImGui::GetIO();
    const Mouse::State mouse = Mouse::Get().GetState();
    const Keyboard::State keys = Keyboard::Get().GetState();

    const int scrollDelta = mouse.scrollWheelValue - lastScrollValue;
    lastScrollValue = mouse.scrollWheelValue;

    const bool altDown = keys.LeftAlt || keys.RightAlt;
    const bool mouseFree = !io.WantCaptureMouse;

    Mode wantedMode = Mode::None;
    if (mouse.rightButton && (mode == Mode::Look || mouseFree)) {
        wantedMode = Mode::Look;
    }
    else if (altDown && mouse.leftButton && (mode == Mode::Orbit || mouseFree)) {
        wantedMode = Mode::Orbit;
    }

    if (wantedMode != mode)
    {
        setMode(wantedMode);
    }
    else if (mode != Mode::None){
        yaw -= mouse.x * MOUSE_SENSITIVITY;
        pitch = std::clamp(pitch - mouse.y * MOUSE_SENSITIVITY, -PITCH_LIMIT, PITCH_LIMIT);

        const Vector3 forward = getForward();

        if (mode == Mode::Look){
            const float speed = MOVE_SPEED * (keys.IsKeyDown(Keyboard::Keys::LeftShift) ? FAST_MULTIPLIER : 1.0f);
            position += getMoveDirection(keys, forward) * speed * io.DeltaTime;
        }
        else{
            position = target - forward * orbitDistance;
        }
    }

    if (scrollDelta != 0 && mouseFree) {
        position += getForward() * (float(scrollDelta) / WHEEL_NOTCH * ZOOM_STEP);
    }

    if (!io.WantTextInput && keys.IsKeyDown(Keyboard::Keys::F)) {
        focus();
    }

    updateView();
}

// Sets the camera mode and updates the mouse mode accordingly
void ModuleCamera::setMode(Mode newMode)
{
    mode = newMode;
    Mouse::Get().SetMode(mode == Mode::None ? Mouse::MODE_ABSOLUTE : Mouse::MODE_RELATIVE);

    if (mode == Mode::Orbit){
        orbitDistance = std::max((target - position).Length(), MIN_ORBIT_DISTANCE);
        lookAt(target);
    }
}

// Sets the camera to look at a specific point in world space
void ModuleCamera::lookAt(const Vector3& point)
{
    Vector3 direction = point - position;
    if (direction.LengthSquared() < 1e-6f) {
        return;
    }

    direction.Normalize();
    yaw = atan2f(-direction.x, -direction.z);
    pitch = asinf(direction.y);
}

// Returns the forward direction vector based on the current yaw and pitch angles
Vector3 ModuleCamera::getForward() const
{
    const Quaternion rotation = Quaternion::CreateFromYawPitchRoll(yaw, pitch, 0.0f);
    return Vector3::Transform(Vector3::Forward, rotation);
}

// Updates the view matrix based on the current position and orientation of the camera
void ModuleCamera::updateView()
{
    view = Matrix::CreateLookAt(position, position + getForward(), Vector3::Up);
}