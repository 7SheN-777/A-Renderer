#include "Physics/Integrator/VelocityVerlet3D.h"
#include "Physics/Integrator/Leapfrog3D.h"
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

    std::filesystem::path ScenePath(const std::filesystem::path& sceneFile)
    {
        if (sceneFile.is_absolute()) return sceneFile;
        std::wstring path(32768, L'\0');
        const DWORD size = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (!size || size >= path.size()) throw std::runtime_error("Cannot locate executable");
        path.resize(size);
        return std::filesystem::path(path).parent_path() / sceneFile;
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

Scene3D::Scene3D(const std::filesystem::path& sceneFile)
{
    const auto path = ScenePath(sceneFile);
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open " + path.u8string());
    const std::string text{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    struct JsonApartment
    {
        JsonApartment() { winrt::init_apartment(winrt::apartment_type::single_threaded); }
        ~JsonApartment()
        {
            winrt::clear_factory_cache();
            winrt::uninit_apartment();
        }
    };
    thread_local JsonApartment apartment;

    std::string location = path.u8string();
    try
    {
        const auto scene = JsonObject::Parse(winrt::to_hstring(text));
        const auto integrator = scene.GetNamedString(L"integrator", L"semiImplicitEuler");
        if (integrator == L"leapfrog")
            m_physics.SetIntegrator(std::make_unique<Leapfrog3D>());
        else if (integrator == L"velocityVerlet")
            m_physics.SetIntegrator(std::make_unique<VelocityVerlet3D>());
        else if (integrator != L"semiImplicitEuler")
            throw std::runtime_error("Unknown integrator; expected semiImplicitEuler, velocityVerlet or leapfrog");
        if (scene.HasKey(L"gravity"))
        {
            location = path.u8string() + " gravity";
            const auto gravity = scene.GetNamedObject(L"gravity");
            const auto type = gravity.GetNamedString(L"type");
            if (type == L"uniform")
                m_physics.SetGravityModel(std::make_unique<UniformGravity3D>(Vector(gravity, L"field")));
            else if (type == L"newtonian")
            {
                double g = gravity.GetNamedNumber(L"G");
                if (gravity.HasKey(L"siUnits"))
                {
                    const auto units = gravity.GetNamedObject(L"siUnits");
                    auto scale = [&](const wchar_t* key) {
                        const double value = units.GetNamedNumber(key);
                        if (!(value > 0 && std::isfinite(value)))
                            throw std::runtime_error("SI unit scales must be finite and positive");
                        return value;
                    };
                    const double length = scale(L"metersPerLengthUnit");
                    const double mass = scale(L"kilogramsPerMassUnit");
                    const double time = scale(L"secondsPerTimeUnit");
                    // Convert SI G to scene units (length^3 / (mass * time^2)).
                    g *= mass * time * time / (length * length * length);
                }
                m_physics.SetGravityModel(std::make_unique<NewtonianGravity3D>(
                    g, gravity.GetNamedNumber(L"softeningLength")));
            }
            else
                throw std::runtime_error("Unknown gravity model; expected uniform or newtonian");
        }
        location = path.u8string();
        const bool legacyBoxes = !scene.HasKey(L"objects");
        const auto objects = scene.GetNamedArray(legacyBoxes ? L"boxes" : L"objects");
        for (uint32_t i = 0; i < objects.Size(); ++i)
        {
            location = path.u8string() + (legacyBoxes ? " boxes[" : " objects[") + std::to_string(i) + "]";
            const auto data = objects.GetObjectAt(i);
            const auto shape = legacyBoxes ? winrt::hstring(L"box") : data.GetNamedString(L"shape");
            std::unique_ptr<SceneObject3D> instance;
            if (shape == L"box")
                instance = std::make_unique<Box3D>(Vector(data, L"halfExtents"));
            else if (shape == L"sphere")
            {
                Color color{245,165,74,255};
                if (data.HasKey(L"color"))
                {
                    const auto rgb = Vector(data, L"color");
                    auto channel = [](float v) {
                        if (v < 0 || v > 255 || v != std::floor(v))
                            throw std::runtime_error("Expected integer color channels in [0,255]");
                        return static_cast<uint8_t>(v);
                    };
                    color = {channel(rgb.x), channel(rgb.y), channel(rgb.z), 255};
                }
                instance = std::make_unique<Sphere3D>(Number(data.GetNamedNumber(L"radius")), color);
            }
            else throw std::runtime_error("Unknown shape; expected box or sphere");
            auto& object = *m_objects.emplace_back(std::move(instance));
            object.position = Vector(data, L"position");
            if (data.HasKey(L"tiltZRadians"))
                object.orientation = RotationZ(Number(data.GetNamedNumber(L"tiltZRadians")));

            const auto type = data.GetNamedString(L"body");
            if (type != L"static" && type != L"dynamic")
                throw std::runtime_error("Expected a static or dynamic body");
            auto& body = type == L"static" ? m_physics.AttachStatic(object)
                : m_physics.AttachDynamic(object, Number(data.GetNamedNumber(L"mass")));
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
