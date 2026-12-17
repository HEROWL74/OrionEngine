// editor/Usd/UsdExport.cpp
#include "UsdExport.hpp"
#include <cctype>
#include <pxr/base/gf/vec3d.h>
#include <pxr/base/gf/vec3f.h>
#include <pxr/usd/sdf/path.h>
#include <pxr/usd/usdGeom/cube.h>
#include <pxr/usd/usdGeom/sphere.h>
#include <pxr/usd/usdGeom/cylinder.h>
#include <pxr/usd/usdGeom/mesh.h>

namespace Editor::Usd
{
    std::string UsdExport::sanitizeUsdIdentifier(const std::string& name)
    {
        if (name.empty())
            return "GameObject";
        
        std::string result;
        result.reserve(name.size());
        
        for (char c : name)
        {
            unsigned char uc = static_cast<unsigned char>(c);
            if (std::isalnum(uc) || uc == '_')
                result.push_back(c);
            else
                result.push_back('_');
        }
         
        if (result.empty())
            result = "GameObject";
            
        unsigned char first = static_cast<unsigned char>(result.front());
        if (std::isdigit(first))
            result.insert(result.begin(), '_');
        
        return result;
    }

    void UsdExport::applyTransform(pxr::UsdGeomXformable& xformable, const Engine::Core::Transform* transform)
    {
        if (!transform)
            return;
        
        const auto pos = transform->getPosition();
        const auto rot = transform->getRotation();
        const auto scale = transform->getScale();
        
        xformable.AddTranslateOp().Set(pxr::GfVec3d(pos.x, pos.y, pos.z));
        xformable.AddRotateXYZOp().Set(pxr::GfVec3f(rot.x, rot.y, rot.z));
        xformable.AddScaleOp().Set(pxr::GfVec3f(scale.x, scale.y, scale.z));
    }

    void UsdExport::exportShape(const pxr::UsdStageRefPtr& stage, const pxr::SdfPath& xformPath, const std::string& baseName, const Renderer::RenderEntry& entry)
    {
        using RenderableType = Renderer::RenderableType;
        
        const pxr::SdfPath geomPath = xformPath.AppendChild(pxr::TfToken(sanitizeUsdIdentifier(baseName + "_Geom")));

        switch (entry.type)
        {
        case RenderableType::Cube:
            {
                pxr::UsdGeomCube cube = pxr::UsdGeomCube::Define(stage, geomPath);
                if (cube)
                {
                    cube.CreateSizeAttr().Set(1.0);
                    if (!entry.visible)
                        cube.MakeInvisible();
                }
                break;
            }
        default:
            pxr::UsdGeomCube fallbackCube = pxr::UsdGeomCube::Define(stage, geomPath);
            if (fallbackCube)
            {
                fallbackCube.CreateSizeAttr().Set(1.0);
                if (!entry.visible)
                    fallbackCube.MakeInvisible();
            }
            break;
            
        }
    }

    bool UsdExport::exportSceneGeometry(const Engine::World::Scene& scene, const std::filesystem::path& scenePath)
    {
        std::filesystem::path outPath = scenePath;
        if (outPath.empty())
            outPath = std::filesystem::current_path() / "exported_scene.usda";
        else
           outPath.replace_extension(".usda");
        if (outPath.has_parent_path() && !std::filesystem::exists(outPath.parent_path()))
        {
            std::filesystem::create_directories(outPath.parent_path());
        }
        
        pxr::UsdStageRefPtr stage = pxr::UsdStage::CreateNew(outPath.string());
        if (!stage)
        {
            Engine::Utils::log_error(
                Engine::Utils::make_error(Engine::Utils::ErrorType::FileIO,
                    "Failed to create USD Stage: " + outPath.string()));
            return false;
        }
        
        for (const auto& goPtr : scene.getGameObjects())
        {
            const auto* go = goPtr.get();
            if (!go || go->isDestroyed())
                continue;

            const std::string primName =
                sanitizeUsdIdentifier(go->getName());
            const pxr::SdfPath xformPath = pxr::SdfPath("/" + primName);

            pxr::UsdGeomXform xform = pxr::UsdGeomXform::Define(stage, xformPath);
            if (!xform)
                continue;

            applyTransform(xform, go->getTransform());

            // 形状（RenderEntry）があるオブジェクトだけ子に UsdGeom を定義
            if (const auto* entry = scene.getRenderBatch().findEntry(go->getId()))
            {
                exportShape(stage, xformPath, primName, *entry);
            }
        }

        stage->GetRootLayer()->Save();
        Engine::Utils::log_info("Exported USD geometry to: " + outPath.string());
        return true;
    }
}
