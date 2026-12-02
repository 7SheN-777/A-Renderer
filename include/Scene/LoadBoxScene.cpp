#include "Scene3D.h"
#include "Physics/Dynamics/GravityModel3D.h"
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

#pragma comment(lib, "windowsapp.lib")

namespace
{
    using namespace winrt::Windows::Data::Json;

    std::filesystem::path BoxesPath()
    {
        std::wstring path(32768, L'\0');
        const DWORD size = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (!size || size >= path.size()) throw std::runtime_error("Cannot locate executable");
        path.resize(size);
        return std::filesystem::path(path).parent_path() / L"scenes" / L"boxes.json";
    }

    float Number(double value)
    {
        const float result = static_cast<float>(value);
        if (!std::isfinite(result)) throw std::runtime_error("Expected a finite number");
        return result;
    }

    Vec3f Vector(const JsonObject& object, const wchar_t* key)
    {
        const auto values = object.GetNamedArray(key);
        if (values.Size() != 3) throw std::runtime_error("Expected a three-component vector");
        return {Number(values.GetNumberAt(0)), Number(values.GetNumberAt(1)), Number(values.GetNumberAt(2))};
    }
}

Scene3D::Scene3D()
{
    const auto path = BoxesPath();
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open " + path.u8string());
    const std::string text{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    struct ApartmentScope { ~ApartmentScope() { winrt::uninit_apartment(); } } apartment;

    std::string location = path.u8string();
    try
    {
        const auto scene = JsonObject::Parse(winrt::to_hstring(text));
        if (scene.HasKey(L"gravity"))
        {
            location = path.u8string() + " gravity";
            const auto gravity = scene.GetNamedObject(L"gravity");
            if (gravity.GetNamedString(L"type") != L"uniform")
                throw std::runtime_error("Unknown gravity model; expected uniform");
            m_physics.SetGravityModel(std::make_unique<UniformGravity3D>(Vector(gravity, L"field")));
        }
        location = path.u8string();
        const auto boxes = scene.GetNamedArray(L"boxes");
        for (uint32_t i = 0; i < boxes.Size(); ++i)
        {
            location = path.u8string() + " boxes[" + std::to_string(i) + "]";
            const auto data = boxes.GetObjectAt(i);
            auto& box = m_boxes.emplace_back(Vector(data, L"halfExtents"));
            box.position = Vector(data, L"position");
            if (data.HasKey(L"tiltZRadians"))
                box.orientation = RotationZ(Number(data.GetNamedNumber(L"tiltZRadians")));

            const auto type = data.GetNamedString(L"body");
            if (type != L"static" && type != L"dynamic")
                throw std::runtime_error("Expected a static or dynamic body");
            auto& body = type == L"static" ? m_physics.AttachStatic(box)
                : m_physics.AttachDynamic(box, Number(data.GetNamedNumber(L"mass")));
            body.SetFriction(Number(data.GetNamedNumber(L"friction")));
            if (data.HasKey(L"restitution"))
                body.SetRestitution(Number(data.GetNamedNumber(L"restitution")));
            if (data.HasKey(L"velocity")) body.SetVelocity(Vector(data, L"velocity"));
            if (data.HasKey(L"angularVelocity")) body.SetAngularVelocity(Vector(data, L"angularVelocity"));
        }
    }
    catch (const winrt::hresult_error& error)
    {
        throw std::runtime_error(location + ": " + winrt::to_string(error.message()));
    }
    catch (const std::exception& error)
    {
        throw std::runtime_error(location + ": " + error.what());
    }
}
