#pragma once

class IWorld
{
public:
    virtual ~IWorld() = default;

    virtual void Update(float deltaTime) = 0;
    virtual void OnMouseLook(int, int) {}
    virtual void OnKeyPressed(unsigned int) {}
    virtual void Render() = 0;
    // Called with the current framebuffer dimensions before the next update.
    virtual void OnResize(int width, int height) = 0;
};
