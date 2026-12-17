// editor/Usd/UsdExport.hpp

#pragma once
#include <filesystem>
#include <string>
#include <pxr/usd/usd/stage.h>
#include <pxr/usd/usdGeom/xform.h>
#include "engine/World/Scene.hpp"
#include "renderer/RenderBatchSystem.hpp"
#include "Utils/Common.hpp"

namespace Editor::Usd
{
    class UsdExport
    {
     public:
        UsdExport() = default;
        ~UsdExport() = default;
        
        [[nodiscard]] bool exportSceneGeometry(
            const Engine::World::Scene& scene,
            const std::filesystem::path& scenePath);
        
     private:
        static std::string sanitizeUsdIdentifier(const std::string& name);
        static void applyTransform(pxr::UsdGeomXformable& xformable, const Engine::Core::Transform* transform);
        static void exportShape(
            const pxr::UsdStageRefPtr& stage,
            const pxr::SdfPath& xformPath,
            const std::string& baseName,
            const Renderer::RenderEntry& entry);
    };
}

