#include "ogpch.h"
#include "MaterialManager.h"

namespace OpenGraphics
{
    Ref<MaterialInstance> MaterialManager::Get(const std::string& name)
    {
        if (const auto& it = s_TypesByKey.find(name); it != s_TypesByKey.end())
            return CreateRef<MaterialInstance>(it->second);

        return nullptr;
    }

    Ref<MaterialInstance> MaterialManager::GetOrCreate(const std::string& name, const Material& material)
    {
        if (!s_TypesByKey.contains(name))
        {
            s_MaterialRefArray.EmplaceNew(material);
            s_TypesByKey[name] = s_MaterialRefArray.CreateRefLast();
        }

        return Get(name);
    }
}
