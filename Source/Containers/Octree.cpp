#include "Octree.hpp"

#include <Freya/Asset/SceneInstanceUpload.hpp>

#include <algorithm>
#include <array>
#include <atomic>

void Octree::Clear()
{
    mItems.clear();
    mNodes.clear();
    mIndexByEntity.clear();
    mVisible.clear();
}

void Octree::Add(const Particle& particle)
{
    mItems.push_back(particle);
}

void Octree::Build()
{
    mNodes.clear();
    mIndexByEntity.clear();
    mVisible.assign(mItems.size(), 1);

    if (mItems.empty())
        return;

    mNodes.push_back(Node { .count = static_cast<std::uint32_t>(mItems.size()) });
    BuildNode(0, 0);

    // Items are only reordered while building, so indices are stable from here on.
    for (std::uint32_t i = 0; i < mItems.size(); ++i)
    {
        const auto entity = static_cast<std::size_t>(mItems[i].entity);

        if (entity >= mIndexByEntity.size())
            mIndexByEntity.resize(entity + 1, 0);

        mIndexByEntity[entity] = i + 1;
    }
}

void Octree::BuildNode(const std::uint32_t nodeIndex, const std::uint32_t depth)
{
    const auto first = mItems.begin() + mNodes[nodeIndex].first;
    const auto last  = first + mNodes[nodeIndex].count;

    auto min       = first->transform.position - fra::Vec3(first->sphereCollider.radius);
    auto max       = first->transform.position + fra::Vec3(first->sphereCollider.radius);
    auto centerMin = first->transform.position;
    auto centerMax = first->transform.position;

    for (auto it = first + 1; it != last; ++it)
    {
        const auto radius = fra::Vec3(it->sphereCollider.radius);

        min       = Min(min, it->transform.position - radius);
        max       = Max(max, it->transform.position + radius);
        centerMin = Min(centerMin, it->transform.position);
        centerMax = Max(centerMax, it->transform.position);
    }

    mNodes[nodeIndex].min = min;
    mNodes[nodeIndex].max = max;

    if (mNodes[nodeIndex].count <= LeafCapacity || depth >= MaxDepth)
        return;

    const auto center = (centerMin + centerMax) * 0.5f;

    // Split the range into octants: by x, then each half by y, then each quarter by z.
    std::array<decltype(mItems)::iterator, 9> bounds;
    bounds[0] = first;
    bounds[8] = last;
    bounds[4] = std::partition(first, last, [&](const Particle& p) { return p.transform.position.x < center.x; });

    for (const auto i : { 0, 4 })
        bounds[i + 2] = std::partition(bounds[i], bounds[i + 4],
                                       [&](const Particle& p) { return p.transform.position.y < center.y; });

    for (const auto i : { 0, 2, 4, 6 })
        bounds[i + 1] = std::partition(bounds[i], bounds[i + 2],
                                       [&](const Particle& p) { return p.transform.position.z < center.z; });

    const auto firstChild = static_cast<std::uint32_t>(mNodes.size());

    for (auto octant = 0; octant < 8; ++octant)
    {
        if (bounds[octant] == bounds[octant + 1])
            continue;

        mNodes.push_back(Node { .first = static_cast<std::uint32_t>(bounds[octant] - mItems.begin()),
                                .count = static_cast<std::uint32_t>(bounds[octant + 1] - bounds[octant]) });
    }

    const auto childCount = static_cast<std::uint32_t>(mNodes.size()) - firstChild;

    // Every particle landed in the same octant: splitting cannot separate them.
    if (childCount == 1)
    {
        mNodes.pop_back();
        return;
    }

    mNodes[nodeIndex].firstChild = firstChild;
    mNodes[nodeIndex].childCount = childCount;

    for (std::uint32_t child = 0; child < childCount; ++child)
        BuildNode(firstChild + child, depth + 1);
}

bool Octree::IsVisible(const std::uint32_t item) const
{
    return std::atomic_ref(mVisible[item]).load(std::memory_order_relaxed) != 0;
}

void Octree::Remove(const fr::Entity entity)
{
    const auto id = static_cast<std::size_t>(entity);

    if (id >= mIndexByEntity.size() || mIndexByEntity[id] == 0)
        return;

    std::atomic_ref(mVisible[mIndexByEntity[id] - 1]).store(0, std::memory_order_relaxed);
}

void Octree::Compact()
{
    std::size_t kept = 0;

    for (std::uint32_t i = 0; i < mItems.size(); ++i)
    {
        if (IsVisible(i))
            mItems[kept++] = mItems[i];
    }

    mItems.erase(mItems.begin() + kept, mItems.end());

    // Indices changed: the tree is empty until the next Build.
    mNodes.clear();
    mIndexByEntity.clear();
}

template <typename TOverlaps, typename TAccepts>
void Octree::Traverse(TOverlaps&& overlaps, TAccepts&& accepts, std::vector<Particle>& found) const
{
    if (mNodes.empty())
        return;

    std::array<std::uint32_t, StackSize> stack;
    std::uint32_t                        size = 0;
    stack[size++]                             = 0;

    while (size > 0)
    {
        const auto& node = mNodes[stack[--size]];

        if (!overlaps(node))
            continue;

        if (node.childCount == 0)
        {
            for (auto i = node.first; i < node.first + node.count; ++i)
            {
                if (accepts(mItems[i]) && IsVisible(i))
                    found.push_back(mItems[i]);
            }
            continue;
        }

        for (std::uint32_t child = 0; child < node.childCount; ++child)
            stack[size++] = node.firstChild + child;
    }
}

void Octree::Query(const Particle& particle, std::vector<Particle>& found) const
{
    const auto& position = particle.transform.position;
    const auto  radiusSq = particle.sphereCollider.radius * particle.sphereCollider.radius;

    Traverse(
        [&](const Node& node) {
            const auto offset = position - Max(node.min, Min(position, node.max));
            return fra::Dot(offset, offset) <= radiusSq;
        },
        [&](const Particle& other) { return other.entity != particle.entity && particle.Intersect(other); }, found);
}

void Octree::Query(const Frustum& frustum, std::vector<Particle>& found) const
{
    Traverse(
        [&](const Node& node) {
            for (const auto& [normal, distance] : frustum.planes)
            {
                // Corner of the box furthest along the plane normal.
                const auto corner = fra::Vec3(normal.x > 0 ? node.max.x : node.min.x,
                                              normal.y > 0 ? node.max.y : node.min.y,
                                              normal.z > 0 ? node.max.z : node.min.z);

                if (fra::Dot(normal, corner) + distance < 0)
                    return false;
            }
            return true;
        },
        [&](const Particle& other) {
            return frustum.SphereIntersect(other.transform.position, other.sphereCollider.radius);
        },
        found);
}

void Octree::PushInstanceData(std::vector<fra::Mat4>& instanceData) const
{
    for (const auto& node : mNodes)
    {
        auto modelMatrix = fra::Mat4(1);

        modelMatrix = fra::Translate(modelMatrix, (node.min + node.max) * 0.5f);
        modelMatrix = fra::Scale(modelMatrix, (node.max - node.min) * 0.5f);

        instanceData.push_back(modelMatrix);
    }
}

void Octree::Draw(const skr::Arc<fra::Renderer> &renderer,
                  const std::vector<fra::MeshHandle> &meshIds) const {
    auto instanceData = std::vector<fra::Mat4>();
    PushInstanceData(instanceData);

    if (instanceData.empty() || meshIds.empty())
        return;

    auto uploads = std::vector<fra::SceneInstanceUpload>();
    uploads.reserve(instanceData.size() * meshIds.size());

    for (std::size_t i = 0; i < instanceData.size(); ++i) {
        const auto transform = fra::SceneTransform::FromMatrix(instanceData[i]);
        for (const auto mesh : meshIds) {
            uploads.push_back(fra::SceneInstanceUpload {
                .transform   = transform,
                .mesh        = mesh,
                .material    = fra::MaterialHandle {},
                .entityId    = static_cast<std::uint32_t>(i),
                .flags = fra::SceneInstanceFlags::CastShadows,
            });
        }
    }

    renderer->BeginSceneInstances();
    renderer->ReserveSceneInstances(static_cast<std::uint32_t>(uploads.size()));
    renderer->UploadSceneInstances(uploads);
    renderer->EndSceneInstances();
}
