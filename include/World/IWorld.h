// IWorld 定义应用驱动一个世界所需的更新、绘制、尺寸变化和输入接口。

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
